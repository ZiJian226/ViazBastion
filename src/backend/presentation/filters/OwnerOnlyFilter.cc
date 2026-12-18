#include "presentation/filters/OwnerOnlyFilter.h"

#include <drogon/HttpTypes.h>
#include <drogon/HttpResponse.h>

#include "util/JwtUtil.h"

#include <cstdlib>

namespace presentation {

namespace {

std::optional<util::JwtPayload> verifySession(const drogon::HttpRequestPtr &req) {
    const std::string *secret = nullptr;
    if (const char *env = std::getenv("JWT_SECRET")) {
        // Use a static to avoid repeated getenv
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
    // Prefer the parsed cookie so cookie-based sessions authenticate (Bearer
    // already worked; cookie did not).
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

void OwnerOnlyFilter::doFilter(const drogon::HttpRequestPtr &req,
                               drogon::FilterCallback &&fc,
                               drogon::FilterChainCallback &&fcc) {
    auto payload = verifySession(req);
    if (!payload.has_value()) {
        // 401 Unauthorized: no valid session
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k401Unauthorized);
        resp->setBody(R"({"error":"unauthorized"})");
        resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
        fc(resp);
        return;
    }

    if (payload->role != "OWNER") {
        // 403 Forbidden: authenticated but not Owner
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->setStatusCode(drogon::k403Forbidden);
        resp->setBody(R"({"error":"forbidden: owner required"})");
        resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
        fc(resp);
        return;
    }

    fcc();
}

bool OwnerOnlyFilter::isOwner(const drogon::HttpRequestPtr &req) {
    auto payload = verifySession(req);
    return payload.has_value() && payload->role == "OWNER";
}

}  // namespace presentation