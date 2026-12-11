#include "presentation/controllers/CommissionController.h"

#include <drogon/HttpTypes.h>

namespace presentation {

void CommissionController::listCommissions(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    (void)req;
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    resp->setBody("[]");
    callback(resp);
}

void CommissionController::updateCommissionSlot(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback,
    std::string commissionId) {
    (void)req;
    (void)commissionId;
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k501NotImplemented);
    resp->setBody("not implemented");
    callback(resp);
}

}  // namespace presentation