#include "presentation/controllers/AuthController.h"

#include <drogon/HttpTypes.h>

#include "presentation/AppServices.h"

namespace presentation {

void AuthController::loginWithGoogle(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    (void)req;
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k501NotImplemented);
    resp->setBody("not implemented");
    callback(resp);
}

void AuthController::registerStaff(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    (void)req;
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k501NotImplemented);
    resp->setBody("not implemented");
    callback(resp);
}

void AuthController::approveStaffAccount(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback,
    std::string userId) {
    (void)req;
    (void)userId;
    AppServices::instance().approveStaff->execute("stub-owner-id", userId,
                                                  true);
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    resp->setBody("not implemented");
    callback(resp);
}

}  // namespace presentation