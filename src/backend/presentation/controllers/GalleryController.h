#pragma once

#include <drogon/HttpController.h>
#include <memory>

#include "domain/usecases/ModerateArtwork.h"
#include "domain/usecases/SubmitFanArt.h"
#include "presentation/filters/OwnerOnlyFilter.h"

namespace presentation {

// ARCHITECTURE.md §2: GalleryController
//   +listApprovedArtworks(req, callback)
//   +submitPublicFanArt(req, callback)
//   +moderateArtwork(req, callback)
// Default-constructible: Drogon auto-creates this controller. Domain use cases
// are resolved from presentation::AppServices at request time.
class GalleryController : public drogon::HttpController<GalleryController> {
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(GalleryController::listApprovedArtworks, "/api/gallery",
                  drogon::Get);
    ADD_METHOD_TO(GalleryController::submitPublicFanArt,
                  "/api/gallery/submit",
                  drogon::Post);
    ADD_METHOD_TO(GalleryController::moderateArtwork,
                  "/api/admin/gallery/{1}",
                  drogon::Patch);
    ADD_FILTER_TO(GalleryController, "/api/admin/gallery/{1}", OwnerOnlyFilter);
    METHOD_LIST_END

    void listApprovedArtworks(const drogon::HttpRequestPtr &req,
                              std::function<void(
                                  const drogon::HttpResponsePtr &)> &&callback);
    void submitPublicFanArt(const drogon::HttpRequestPtr &req,
                            std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void moderateArtwork(const drogon::HttpRequestPtr &req,
                         std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                         std::string artworkId);
};

}  // namespace presentation