#pragma once

#include <drogon/HttpFilter.h>

#include <string>

namespace presentation {

// RBAC filter: allows requests only when the caller carries a valid Owner JWT
// in the HttpOnly "vb_session" cookie or Authorization: Bearer header.
// Rejects with 401 if no token or 403 if the token is not an Owner role.
class OwnerOnlyFilter : public drogon::HttpFilter<OwnerOnlyFilter> {
public:
    void doFilter(const drogon::HttpRequestPtr &req,
                  drogon::FilterCallback &&fc,
                  drogon::FilterChainCallback &&fcc) override;

private:
    static bool isOwner(const drogon::HttpRequestPtr &req);
};

}  // namespace presentation