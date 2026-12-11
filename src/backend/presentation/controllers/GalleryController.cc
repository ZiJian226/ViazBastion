#include "presentation/controllers/GalleryController.h"

#include <drogon/HttpTypes.h>

#include "presentation/AppServices.h"

namespace presentation {

void GalleryController::listApprovedArtworks(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    (void)req;
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    resp->setBody("[]");
    callback(resp);
}

void GalleryController::submitPublicFanArt(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    (void)req;
    AppServices::instance().submitFanArt->execute(
        domain::FanArtSubmission{}, std::vector<std::uint8_t>{}, "");
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k202Accepted);
    resp->setBody("not implemented");
    callback(resp);
}

void GalleryController::moderateArtwork(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback,
    std::string artworkId) {
    (void)req;
    (void)artworkId;
    AppServices::instance().moderateArtwork->execute(
        "stub-owner-id", artworkId, domain::ArtworkStatus::PENDING, false);
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k501NotImplemented);
    resp->setBody("not implemented");
    callback(resp);
}

}  // namespace presentation