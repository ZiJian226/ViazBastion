#pragma once

#include <drogon/HttpFilter.h>

namespace presentation {

// RBAC filter stub: allows requests only from authenticated Staff (or Owner).
// Stub passes every request through.
class AuthenticatedStaffFilter : public drogon::HttpFilter<AuthenticatedStaffFilter> {
public:
    void doFilter(const drogon::HttpRequestPtr &req,
                  drogon::FilterCallback &&fc,
                  drogon::FilterChainCallback &&fcc) override;
};

}  // namespace presentation