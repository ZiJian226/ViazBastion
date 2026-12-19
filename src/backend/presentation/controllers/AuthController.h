#pragma once

#include <drogon/HttpController.h>
#include <memory>
#include <string>

#include "util/JwtUtil.h"
#include "domain/usecases/ApprovePersonnelRegistration.h"
#include "presentation/filters/OwnerOnlyFilter.h"

namespace presentation {

// ARCHITECTURE.md §2: AuthController
//   +loginWithGoogle(req, callback)
//   +registerPersonnel(req, callback)
//   +approvePersonnelAccount(req, callback)
// Default-constructible: Drogon auto-creates this controller. Domain use cases
// are resolved from presentation::AppServices at request time.
class AuthController : public drogon::HttpController<AuthController> {
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AuthController::loginWithGoogle,
                  "/api/auth/login/google",
                  drogon::Post);
    ADD_METHOD_TO(AuthController::registerPersonnel,
                  "/api/auth/register/personnel",
                  drogon::Post);
    ADD_METHOD_TO(AuthController::loginWithPassword,
                  "/api/auth/login", drogon::Post);
    ADD_METHOD_TO(AuthController::approvePersonnelAccount,
                  "/api/admin/registrations/{1}",
                  "presentation::OwnerOnlyFilter",
                  drogon::Patch);
    METHOD_LIST_END

    void loginWithGoogle(const drogon::HttpRequestPtr &req,
                         std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void loginWithPassword(const drogon::HttpRequestPtr &req,
                           std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void registerPersonnel(const drogon::HttpRequestPtr &req,
                           std::function<void(const drogon::HttpResponsePtr &)> &&callback);
    void approvePersonnelAccount(const drogon::HttpRequestPtr &req,
                                 std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                                 std::string userId);

    // Generate a session JWT cookie response for an active user
    static drogon::HttpResponsePtr sessionResponse(const util::JwtPayload &payload,
                                                   const std::string &secret,
                                                   const std::string &issuer,
                                                   int ttlSeconds);
};

}  // namespace presentation