#pragma once

#include <drogon/HttpController.h>

#include "presentation/filters/OwnerOnlyFilter.h"

namespace presentation {

// ARCHITECTURE.md §2: SiteSettingsController
//   +getGlobalSettings(req, callback)
//   +updateGlobalSettings(req, callback)
class SiteSettingsController
    : public drogon::HttpController<SiteSettingsController> {
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(SiteSettingsController::getGlobalSettings, "/api/settings",
                  drogon::Get);
    ADD_METHOD_TO(SiteSettingsController::updateGlobalSettings, "/api/settings",
                  drogon::Put);
    ADD_FILTER_TO(SiteSettingsController, "/api/settings", OwnerOnlyFilter,
                  drogon::Put);
    METHOD_LIST_END

    void getGlobalSettings(const drogon::HttpRequestPtr &req,
                           std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void updateGlobalSettings(const drogon::HttpRequestPtr &req,
                              std::function<void(const drogon::HttpResponsePtr &)> &&callback);
};

}  // namespace presentation