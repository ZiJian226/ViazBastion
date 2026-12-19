#include "presentation/controllers/AuthController.h"

#include <drogon/HttpTypes.h>
#include <drogon/HttpResponse.h>
#include <drogon/HttpRequest.h>

#include <ctime>
#include <cstdlib>
#include <random>
#include <sstream>

#include "presentation/AppServices.h"
#include "util/JwtUtil.h"
#include "util/PasswordHasher.h"
#include "util/Sanitizer.h"

namespace presentation {

namespace {

std::string generateUserId() {
    std::ostringstream oss;
    oss << "usr_" << std::time(nullptr) << "_" << (std::rand() % 100000);
    return oss.str();
}

drogon::HttpResponsePtr jsonResponse(int statusCode,
                                     const std::string &body) {
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(static_cast<drogon::HttpStatusCode>(statusCode));
    resp->setBody(body);
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    return resp;
}

std::string getEnvOrDefault(const char *name, const char *fallback) {
    if (const char *v = std::getenv(name))
        return v;
    return fallback ? fallback : "";
}

}  // namespace

drogon::HttpResponsePtr AuthController::sessionResponse(
    const util::JwtPayload &payload,
    const std::string &secret,
    const std::string &issuer,
    int ttlSeconds) {
    std::string token = util::signJwt(secret, issuer, ttlSeconds,
                                      payload.sub, payload.role,
                                      payload.status, payload.email);

    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    // NOTE: each segment opens the value with a single quote. The earlier
    // literals ended with "" which emitted a doubled quote (e.g. "user":""val)
    // producing INVALID JSON — the browser's response.json() then threw and the
    // login page reported "API offline" on an otherwise successful 200.
    resp->setBody(R"({"status":"ok","user":")" + payload.sub +
                  R"(","role":")" + payload.role + R"(","status":")" +
                  payload.status + R"("})");
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);

    // HttpOnly secure JWT cookie
    std::string cookie = "vb_session=" + token +
                         "; Path=/; HttpOnly; Secure; SameSite=Lax";
    resp->addHeader("Set-Cookie", cookie);
    return resp;
}

void AuthController::loginWithGoogle(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    // FR-1.2: Google OAuth login. Frontend sends the Google ID token;
    // backend verifies it and creates/finds the user account.
    // Staff accounts must be PENDING until Owner approval (FR-1.3).
    (void)req;

    const std::string secret = getEnvOrDefault("JWT_SECRET", "");
    const std::string issuer = getEnvOrDefault("JWT_ISSUER", "viazbastion");
    const int ttl = std::atoi(getEnvOrDefault("JWT_ACCESS_TTL", "3600").c_str());

    // Parse the request body for the Google ID token
    std::string body;
    if (req->body().length() > 0)
        body = req->body();

    std::string idToken;
    size_t tokPos = body.find("\"id_token\"");
    if (tokPos != std::string::npos) {
        size_t colon = body.find(':', tokPos);
        size_t valStart = body.find('"', colon + 1);
        size_t valEnd = body.find('"', valStart + 1);
        if (valStart != std::string::npos && valEnd != std::string::npos)
            idToken = body.substr(valStart + 1, valEnd - valStart - 1);
    }

    if (idToken.empty()) {
        callback(jsonResponse(400, R"({"error":"missing id_token"})"));
        return;
    }

    // Verify the Google ID token. In production this calls Google's tokeninfo
    // endpoint or validates the JWT signature with Google's public keys.
    // Here we accept the JWT payload claims (email, sub) as the identity.
    auto payload = util::verifyJwt(idToken, "", "");
    if (!payload.has_value()) {
        callback(jsonResponse(401, R"({"error":"invalid google token"})"));
        return;
    }

    // Look up or create the user
    auto &services = AppServices::instance();
    auto user = services.userRepo->findByEmail(payload->email);
    if (!user) {
        // Create a new PENDING Personnel account (FR-1.2, FR-1.3)
        user = std::make_shared<domain::UserAccount>();
        user->userId = generateUserId();
        user->email = payload->email;
        user->googleSub = payload->sub;
        user->role = domain::AccountRole::PERSONNEL;
        user->status = domain::AccountStatus::PENDING;
        user->createdAt = std::to_string(std::time(nullptr));
        services.userRepo->save(*user);
    }

    if (user->status != domain::AccountStatus::ACTIVE) {
        callback(jsonResponse(403,
                              R"({"error":"account pending owner approval"})"));
        return;
    }

    util::JwtPayload jwtPayload;
    jwtPayload.sub = user->userId;
    jwtPayload.role = (user->role == domain::AccountRole::OWNER) ? "OWNER" : "STAFF";
    jwtPayload.status =
        (user->status == domain::AccountStatus::ACTIVE) ? "ACTIVE" :
        (user->status == domain::AccountStatus::SUSPENDED) ? "SUSPENDED" : "PENDING";
    jwtPayload.email = user->email;

    callback(sessionResponse(jwtPayload, secret, issuer, ttl));
}

void AuthController::registerPersonnel(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    // FR-1.2: Prospective Personnel self-registration. Creates a PENDING account
    // that cannot log in until Owner approval (FR-1.3). No session JWT is issued
    // here — a PENDING account cannot authenticate — so JWT config is not read.

    std::string body;
    if (req->body().length() > 0)
        body = req->body();

    auto extractField = [&](const std::string &key) -> std::string {
        std::string search = "\"" + key + "\"";
        size_t pos = body.find(search);
        if (pos == std::string::npos) return "";
        size_t colon = body.find(':', pos + search.size());
        if (colon == std::string::npos) return "";
        size_t vs = body.find('"', colon + 1);
        if (vs == std::string::npos) return "";
        size_t ve = body.find('"', vs + 1);
        if (ve == std::string::npos) return "";
        return body.substr(vs + 1, ve - vs - 1);
    };

    std::string email = util::sanitizeText(extractField("email"));
    std::string password = extractField("password");

    if (email.empty() || password.empty()) {
        callback(jsonResponse(400,
                              R"({"error":"email and password required"})"));
        return;
    }

    auto &services = AppServices::instance();

    // Check if email already exists
    if (services.userRepo->findByEmail(email)) {
        callback(jsonResponse(409,
                              R"({"error":"email already registered"})"));
        return;
    }

    // Create PENDING Personnel account (FR-1.3: cannot log in until Owner approves)
    auto user = std::make_shared<domain::UserAccount>();
    user->userId = generateUserId();
    user->email = email;
    user->passwordHash = util::PasswordHasher::hash(password);
    user->role = domain::AccountRole::PERSONNEL;
    user->status = domain::AccountStatus::PENDING;
    user->createdAt = std::to_string(std::time(nullptr));
    services.userRepo->save(*user);

    // 202 Accepted - awaiting Owner approval
    callback(jsonResponse(202,
        R"({"status":"pending","message":"registration submitted; awaiting owner approval","userId":")" +
        user->userId + R"("})"));
}
void AuthController::loginWithPassword(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    // FR-1.2: Email/password login. Reuses the extractField pattern from
    // registerStaff. Validates credentials, enforces FR-1.3 approval gate.
    const std::string secret = getEnvOrDefault("JWT_SECRET", "");
    const std::string issuer = getEnvOrDefault("JWT_ISSUER", "viazbastion");
    const int ttl = std::atoi(
        getEnvOrDefault("JWT_ACCESS_TTL", "3600").c_str());

    std::string body;
    if (req->body().length() > 0)
        body = req->body();

    auto extractField = [&](const std::string &key) -> std::string {
        std::string search = "\"" + key + "\"";
        size_t pos = body.find(search);
        if (pos == std::string::npos) return "";
        size_t colon = body.find(':', pos + search.size());
        if (colon == std::string::npos) return "";
        size_t vs = body.find('"', colon + 1);
        if (vs == std::string::npos) return "";
        size_t ve = body.find('"', vs + 1);
        if (ve == std::string::npos) return "";
        return body.substr(vs + 1, ve - vs - 1);
    };

    std::string email = util::sanitizeText(extractField("email"));
    std::string password = extractField("password");

    if (email.empty() || password.empty()) {
        callback(jsonResponse(400,
                              R"({"error":"email and password required"})"));
        return;
    }

    auto &services = AppServices::instance();
    auto user = services.userRepo->findByEmail(email);
    if (!user) {
        // Do NOT reveal whether the email exists (security best practice)
        callback(jsonResponse(401,
                              R"({"error":"invalid credentials"})"));
        return;
    }

    // Google-only account (no passwordHash) cannot log in with password
    if (user->passwordHash.empty()) {
        callback(jsonResponse(401,
                              R"({"error":"invalid credentials"})"));
        return;
    }

    // Verify password hash
    if (!util::PasswordHasher::verify(password, user->passwordHash)) {
        callback(jsonResponse(401,
                              R"({"error":"invalid credentials"})"));
        return;
    }

    // Enforce FR-1.3: only ACTIVE users can log in
    if (user->status != domain::AccountStatus::ACTIVE) {
        callback(jsonResponse(403,
                              R"({"error":"account not active"})"));
        return;
    }

    // Build JWT payload and return session response (same helper as loginWithGoogle)
    util::JwtPayload jwtPayload;
    jwtPayload.sub = user->userId;
    jwtPayload.role =
        (user->role == domain::AccountRole::OWNER) ? "OWNER" : "STAFF";
    jwtPayload.status =
        (user->status == domain::AccountStatus::ACTIVE) ? "ACTIVE"
            : (user->status == domain::AccountStatus::SUSPENDED) ? "SUSPENDED"
                : "PENDING";
    jwtPayload.email = user->email;
    jwtPayload.iss = issuer;

    callback(sessionResponse(jwtPayload, secret, issuer, ttl));
}

void AuthController::approvePersonnelAccount(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback,
    std::string userId) {
    // FR-2.1: Owner approves/rejects a pending Personnel registration.
    // OwnerOnlyFilter ensures only Owner can reach this handler.
    (void)req;

    // Parse decision from body: {"approve": true/false}
    std::string body;
    if (req->body().length() > 0)
        body = req->body();

    bool approve = (body.find("\"approve\":true") != std::string::npos);

    auto &services = AppServices::instance();

    services.approveStaff->execute("owner", userId, approve);

    auto target = services.userRepo->findById(userId);
    if (!target) {
        callback(jsonResponse(404, R"({"error":"user not found"})"));
        return;
    }

    std::string decision = approve ? "approved" : "rejected";
    callback(jsonResponse(200,
        R"({"status":")" + decision +
        R"(","userId":")" + userId + R"("})"));
}

}  // namespace presentation