#include "presentation/filters/AuthenticatedStaffFilter.h"

namespace presentation {

void AuthenticatedStaffFilter::doFilter(const drogon::HttpRequestPtr &req,
                                        drogon::FilterCallback &&fc,
                                        drogon::FilterChainCallback &&fcc) {
    (void)req;
    (void)fc;
    // Stub: no JWT verification yet; pass every request through the chain.
    fcc();
}

}  // namespace presentation