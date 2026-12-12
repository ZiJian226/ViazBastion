#pragma once

#include <drogon/HttpController.h>
#include <memory>

#include "domain/ports/IUserRepository.h"
#include "presentation/filters/AuthenticatedStaffFilter.h"
#include "presentation/filters/OwnerOnlyFilter.h"

namespace presentation {

// ARCHITECTURE.md §2: RosterController
//   +getPublicRoster(req, callback)
//   +getMemberProfile(req, callback)
//   +updateOwnProfile(req, callback)
//   +ownerManageProfile(req, callback)
// Default-constructible: Drogon auto-creates this controller. The user
// repository is resolved from presentation::AppServices at request time.
//
// NOTE: /api/roster/me MUST be registered before /api/roster/{1} so that
// the literal "me" segment is not captured by the path parameter.
class RosterController : public drogon::HttpController<RosterController> {
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(RosterController::getPublicRoster, "/api/roster",
                  drogon::Get);
    ADD_METHOD_TO(RosterController::updateOwnProfile, "/api/roster/me",
                  drogon::Put);
    ADD_METHOD_TO(RosterController::getMemberProfile, "/api/roster/{1}",
                  drogon::Get);
    ADD_METHOD_TO(RosterController::ownerManageProfile,
                  "/api/admin/roster/{1}",
                  drogon::Put);
    ADD_FILTER_TO(RosterController, "/api/admin/roster/{1}", OwnerOnlyFilter);
    ADD_FILTER_TO(RosterController, "/api/roster/me", AuthenticatedStaffFilter);
    METHOD_LIST_END

    void getPublicRoster(const drogon::HttpRequestPtr &req,
                         std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void getMemberProfile(const drogon::HttpRequestPtr &req,
                          std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                          std::string slug);
    void updateOwnProfile(const drogon::HttpRequestPtr &req,
                          std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void ownerManageProfile(const drogon::HttpRequestPtr &req,
                            std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                            std::string slug);
};

}  // namespace presentation
