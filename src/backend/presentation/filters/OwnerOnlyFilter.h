#pragma once

#include <drogon/HttpFilter.h>

namespace presentation {

// RBAC filter stub: allows requests only when the caller carries an Owner JWT
// claim. Stub passes every request through (FR-2.1 Owner-only endpoints).
class OwnerOnlyFilter : public drogon::HttpFilter<OwnerOnlyFilter> {
public:
    void doFilter(const drogon::HttpRequestPtr &req,
                  drogon::FilterCallback &&fc,
                  drogon::FilterChainCallback &&fcc) override;
};

}  // namespace presentation