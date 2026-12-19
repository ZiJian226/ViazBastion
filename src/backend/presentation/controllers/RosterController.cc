#include "presentation/controllers/RosterController.h"

#include <drogon/HttpTypes.h>
#include <drogon/HttpResponse.h>

#include "presentation/AppServices.h"
#include "util/JwtUtil.h"
#include "util/Sanitizer.h"

#include <cstdlib>
#include <sstream>

namespace presentation {

namespace {

std::optional<util::JwtPayload> verifySession(const drogon::HttpRequestPtr &req) {
    const std::string *secret = nullptr;
    if (const char *env = std::getenv("JWT_SECRET")) {
        static std::string s_secret;
        s_secret = env;
        secret = &s_secret;
    }
    if (!secret || secret->empty())
        return std::nullopt;
    const std::string *issuer = nullptr;
    if (const char *env = std::getenv("JWT_ISSUER")) {
        static std::string s_issuer;
        s_issuer = env;
        issuer = &s_issuer;
    }
    if (!issuer || issuer->empty())
        return std::nullopt;

    // Drogon exposes cookies via getCookie(); getHeader("cookie") may be empty.
    std::string cookieHeader = req->getHeader("cookie");
    const std::string sessionCookie = req->getCookie("vb_session");
    if (cookieHeader.empty() && !sessionCookie.empty())
        cookieHeader = "vb_session=" + sessionCookie;
    const std::string authHeader = req->getHeader("authorization");

    auto token = util::extractToken(cookieHeader, authHeader);
    if (!token.has_value())
        return std::nullopt;
    return util::verifyJwt(*token, *secret, *issuer);
}

drogon::HttpResponsePtr jsonResponse(int statusCode,
                                     const std::string &body) {
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(static_cast<drogon::HttpStatusCode>(statusCode));
    resp->setBody(body);
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    return resp;
}

std::string buildUrlSafe(const std::shared_ptr<domain::IObjectStorageGateway> &gateway,
                         const std::string &key) {
    if (key.empty()) return "";
    try {
        return gateway->buildPublicUrl(key);
    } catch (...) {
        return "";
    }
}

}  // namespace

void RosterController::getPublicRoster(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    (void)req;
    auto &services = AppServices::instance();
    auto members = services.memberRepo->findAll();
    auto gateway = services.storage;

    std::ostringstream oss;
    oss << "[";
    bool first = true;
    for (const auto &m : members) {
        if (!first) oss << ",";
        first = false;
        oss << "{";
        oss << "\"slug\":\"" << m->slug << "\",";
        oss << "\"displayName\":\"" << m->displayName << "\",";
        oss << "\"specialty\":\"";
        switch (m->specialty) {
            case domain::Specialty::VTUBER: oss << "VTUBER"; break;
            case domain::Specialty::VOICE_ACTOR: oss << "VOICE_ACTOR"; break;
            case domain::Specialty::ARTIST: oss << "ARTIST"; break;
            case domain::Specialty::COOP: oss << "COOP"; break;
        }
        oss << "\",";
        oss << "\"organizationRole\":\"";
        // Output stored DB string "STAFF" for API compatibility, not C++ enum name "PERSONNEL"
        oss << (m->organizationRole == domain::OrganizationRole::OWNER ? "OWNER" : "STAFF");
        oss << "\",";
        oss << "\"avatarUrl\":\"" << buildUrlSafe(gateway, m->avatarKey) << "\"";
        oss << "}";
    }
    oss << "]";

    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    resp->setBody(oss.str());
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    callback(resp);
}

void RosterController::getMemberProfile(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback,
    std::string slug) {
    (void)req;
    auto &services = AppServices::instance();
    auto member = services.memberRepo->findBySlug(slug);
    if (!member) {
        callback(jsonResponse(404, R"({"error":"member not found"})"));
        return;
    }
    auto gateway = services.storage;

    std::ostringstream oss;
    oss << "{";
    oss << "\"slug\":\"" << member->slug << "\",";
    oss << "\"displayName\":\"" << member->displayName << "\",";
    oss << "\"specialty\":\"";
    switch (member->specialty) {
        case domain::Specialty::VTUBER: oss << "VTUBER"; break;
        case domain::Specialty::VOICE_ACTOR: oss << "VOICE_ACTOR"; break;
        case domain::Specialty::ARTIST: oss << "ARTIST"; break;
        case domain::Specialty::COOP: oss << "COOP"; break;
    }
    oss << "\",";
    oss << "\"organizationRole\":\"";
    // Output stored DB string "STAFF" for API compatibility, not C++ enum name "PERSONNEL"
    oss << (member->organizationRole == domain::OrganizationRole::OWNER ? "OWNER" : "STAFF");
    oss << "\",";
    oss << "\"bio\":\"" << member->bio << "\",";
    oss << "\"tiktokUrl\":\"" << member->tiktokUrl << "\",";
    oss << "\"avatarUrl\":\"" << buildUrlSafe(gateway, member->avatarKey) << "\",";
    oss << "\"cutInEyesUrl\":\"" << buildUrlSafe(gateway, member->cutInEyesKey) << "\",";
    oss << "\"themeAccentHex\":\"" << member->themeAccentHex << "\"";
    oss << "}";

    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    resp->setBody(oss.str());
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    callback(resp);
}

void RosterController::updateOwnProfile(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    auto payload = verifySession(req);
    if (!payload.has_value()) {
        callback(jsonResponse(401, R"({"error":"unauthorized"})"));
        return;
    }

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

    auto &services = AppServices::instance();
    // payload->sub is the USER id, not the member slug. Resolve the user's
    // linked memberSlug first, then load that member. (Previously this did
    // findBySlug(payload->sub) which never matched — the owner session got 404,
    // so the frontend's checkSession treated the user as logged-out.)
    auto account = services.userRepo->findById(payload->sub);
    if (!account) {
        callback(jsonResponse(404, R"({"error":"account not found"})"));
        return;
    }
    if (account->memberSlug.empty()) {
        callback(jsonResponse(404, R"({"error":"no member profile linked"})"));
        return;
    }
    auto member = services.memberRepo->findBySlug(account->memberSlug);
    if (!member) {
        callback(jsonResponse(404, R"({"error":"member profile not found"})"));
        return;
    }

    if (auto bio = extractField("bio"); !bio.empty())
        member->bio = util::sanitizeText(bio);
    if (auto tiktok = extractField("tiktokUrl"); !tiktok.empty())
        member->tiktokUrl = tiktok;
    if (auto accent = extractField("themeAccentHex"); !accent.empty())
        member->themeAccentHex = accent;

    services.memberRepo->save(*member);

    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    resp->setBody(R"({"status":"ok"})");
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    callback(resp);
}

void RosterController::ownerManageProfile(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback,
    std::string slug) {
    (void)req;
    (void)slug;
    auto &services = AppServices::instance();
    auto member = services.memberRepo->findBySlug(slug);
    if (!member) {
        callback(jsonResponse(404, R"({"error":"member not found"})"));
        return;
    }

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

    if (auto name = extractField("displayName"); !name.empty())
        member->displayName = util::sanitizeText(name);
    if (auto bio = extractField("bio"); !bio.empty())
        member->bio = util::sanitizeText(bio);
    if (auto accent = extractField("themeAccentHex"); !accent.empty())
        member->themeAccentHex = accent;

    services.memberRepo->save(*member);

    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    resp->setBody(R"({"status":"ok"})");
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    callback(resp);
}

}  // namespace presentation