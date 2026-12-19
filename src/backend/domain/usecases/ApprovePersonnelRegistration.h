#pragma once

#include <memory>
#include <string>

#include "domain/ports/IEmailGateway.h"
#include "domain/ports/IUserRepository.h"

namespace domain {

// FR-1.3 / FR-2.1: Owner approves or rejects a pending Personnel registration.
class ApprovePersonnelRegistration {
public:
    ApprovePersonnelRegistration(std::shared_ptr<IUserRepository> userRepository,
                                 std::shared_ptr<IEmailGateway> emailGateway)
        : userRepository_(std::move(userRepository)),
          emailGateway_(std::move(emailGateway)) {}

    void execute(const std::string &ownerId,
                 const std::string &targetUserId,
                 bool approve);

private:
    std::shared_ptr<IUserRepository> userRepository_;
    std::shared_ptr<IEmailGateway> emailGateway_;
};

}  // namespace domain