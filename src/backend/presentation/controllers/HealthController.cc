#include "presentation/controllers/HealthController.h"

#include <drogon/HttpTypes.h>

namespace presentation {

void HealthController::getHealth(const drogon::HttpRequestPtr &req,
                                 std::function<void(const drogon::HttpResponsePtr &)> &&callback) const {
    (void)req;
    Json::Value body;
    body["status"] = "ok";
    auto resp = drogon::HttpResponse::newHttpJsonResponse(body);
    resp->setStatusCode(drogon::k200OK);
    callback(resp);
}

}  // namespace presentation