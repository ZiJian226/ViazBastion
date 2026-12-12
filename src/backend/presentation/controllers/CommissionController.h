#pragma once

#include <drogon/HttpController.h>

#include "presentation/filters/AuthenticatedStaffFilter.h"

namespace presentation {

// ARCHITECTURE.md §2: CommissionController
//   +listCommissions(req, callback)
//   +updateCommissionSlot(req, callback)
class CommissionController : public drogon::HttpController<CommissionController> {
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(CommissionController::listCommissions, "/api/commissions",
                  drogon::Get);
    ADD_METHOD_TO(CommissionController::updateCommissionSlot,
                  "/api/commissions/{1}",
                  drogon::Put);
    ADD_FILTER_TO(CommissionController, "/api/commissions/{1}", AuthenticatedStaffFilter);
    METHOD_LIST_END

    void listCommissions(const drogon::HttpRequestPtr &req,
                         std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void updateCommissionSlot(const drogon::HttpRequestPtr &req,
                              std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                              std::string commissionId);
};

}  // namespace presentation