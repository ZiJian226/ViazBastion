#include "presentation/controllers/RosterController.h"

#include <drogon/HttpTypes.h>

namespace presentation {

void RosterController::getPublicRoster(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    (void)req;
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    resp->setBody("[]");
    callback(resp);
}

void RosterController::getMemberProfile(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback,
    std::string slug) {
    (void)req;
    (void)slug;
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k404NotFound);
    resp->setBody("not implemented");
    callback(resp);
}

void RosterController::updateOwnProfile(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    (void)req;
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k501NotImplemented);
    resp->setBody("not implemented");
    callback(resp);
}

void RosterController::ownerManageProfile(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback,
    std::string slug) {
    (void)req;
    (void)slug;
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k501NotImplemented);
    resp->setBody("not implemented");
    callback(resp);
}

}  // namespace presentation