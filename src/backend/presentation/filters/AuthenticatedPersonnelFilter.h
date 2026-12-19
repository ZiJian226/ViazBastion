#pragma once

#include <drogon/HttpFilter.h>

#include <string>

namespace presentation {

// RBAC filter: allows requests only from authenticated Personnel or Owner
// (valid JWT, status ACTIVE). Rejects with 401 if no token, 403 if the
// account is PENDING or SUSPENDED, or if the role is not Personnel/Owner.
class AuthenticatedPersonnelFilter : public drogon::HttpFilter<AuthenticatedPersonnelFilter> {
public:
    void doFilter(const drogon::HttpRequestPtr &req,
                  drogon::FilterCallback &&fc,
                  drogon::FilterChainCallback &&fcc) override;

private:
    static bool isAuthenticatedPersonnel(const drogon::HttpRequestPtr &req);
};

}  // namespace presentation