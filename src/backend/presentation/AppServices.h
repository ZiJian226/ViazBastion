#pragma once

#include <memory>

<<<<<<< Updated upstream
=======
#include "domain/ports/IArtworkRepository.h"
>>>>>>> Stashed changes
#include "domain/ports/ICommissionRepository.h"
#include "domain/ports/IMemberRepository.h"
#include "domain/ports/IObjectStorageGateway.h"
#include "domain/ports/ISiteSettingsRepository.h"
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

    // Use cases
    std::shared_ptr<domain::ApproveStaffRegistration> approveStaff;
    std::shared_ptr<domain::SubmitFanArt> submitFanArt;
    std::shared_ptr<domain::ModerateArtwork> moderateArtwork;

    // Ports (resolved to concrete adapters in main())
    std::shared_ptr<domain::IUserRepository> userRepo;
    std::shared_ptr<domain::IMemberRepository> memberRepo;
    std::shared_ptr<domain::ICommissionRepository> commissionRepo;
    std::shared_ptr<domain::IArtworkRepository> artworkRepo;
    std::shared_ptr<domain::ISiteSettingsRepository> settingsRepo;
    std::shared_ptr<domain::IObjectStorageGateway> storage;

private:
    AppServices() = default;
};

}  // namespace presentation
