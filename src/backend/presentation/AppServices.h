#pragma once

#include <memory>

#include "domain/ports/IUserRepository.h"
#include "domain/usecases/ApproveStaffRegistration.h"
#include "domain/usecases/ModerateArtwork.h"
#include "domain/usecases/SubmitFanArt.h"

namespace presentation {

// Application-scoped composition root.
//
// Drogon's HttpController<T> auto-creates controllers with their default
// constructor, so dependencies cannot be passed in via a controller ctor.
// Instead, main() populates this registry once at startup and controllers
// resolve their domain use cases/ports from it on demand. This preserves the
// Presentation -> Domain dependency direction (controllers depend only on
// domain abstractions, never on datasource concretes).
class AppServices {
public:
    static AppServices &instance() {
        static AppServices services;
        return services;
    }

    std::shared_ptr<domain::ApproveStaffRegistration> approveStaff;
    std::shared_ptr<domain::SubmitFanArt> submitFanArt;
    std::shared_ptr<domain::ModerateArtwork> moderateArtwork;
    std::shared_ptr<domain::IUserRepository> userRepo;

private:
    AppServices() = default;
};

}  // namespace presentation
