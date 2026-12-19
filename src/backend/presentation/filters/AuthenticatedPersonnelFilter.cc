#include "presentation/filters/AuthenticatedPersonnelFilter.h"

#include <drogon/HttpTypes.h>
#include <drogon/HttpResponse.h>

#include "util/JwtUtil.h"

#include <cstdlib>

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

    // Drogon parses the Cookie header into its own cookie map, so
    // getHeader("cookie") can come back empty — read the parsed cookie first
    // and only fall back to the raw header. Without this, cookie-based sessions
    // always failed auth (every authenticated call 401'd) even though the same
    // token worked via Authorization: Bearer.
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

}  // namespace

void AuthenticatedPersonnelFilter::doFilter(const drogon::HttpRequestPtr &req,
                                            drogon::FilterCallback &&fc,
                                            drogon::FilterChainCallback &&fcc) {
    auto payload = verifySession(req);
    if (!payload.has_value()) {
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k401Unauthorized);
        resp->setBody(R"({"error":"unauthorized"})");
        resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
        fc(resp);
        return;
    }

    // Only ACTIVE Personnel or Owner may proceed
    if (payload->status != "ACTIVE") {
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k403Forbidden);
        resp->setBody(R"({"error":"forbidden: account not active"})");
        resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
        fc(resp);
        return;
    }

    if (payload->role != "STAFF" && payload->role != "OWNER") {
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k403Forbidden);
        resp->setBody(R"({"error":"forbidden: personnel or owner required"})");
        resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
        fc(resp);
        return;
    }

    fcc();
}

bool AuthenticatedPersonnelFilter::isAuthenticatedPersonnel(
    const drogon::HttpRequestPtr &req) {
    auto payload = verifySession(req);
    return payload.has_value() && payload->status == "ACTIVE" &&
           (payload->role == "STAFF" || payload->role == "OWNER");
}

}  // namespace presentation