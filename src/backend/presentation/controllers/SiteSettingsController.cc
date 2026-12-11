#include "presentation/controllers/SiteSettingsController.h"

#include <drogon/HttpTypes.h>

namespace presentation {

void SiteSettingsController::getGlobalSettings(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    (void)req;
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    resp->setBody("{}");
    callback(resp);
}

void SiteSettingsController::updateGlobalSettings(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    (void)req;
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k501NotImplemented);
    resp->setBody("not implemented");
    callback(resp);
}

}  // namespace presentation