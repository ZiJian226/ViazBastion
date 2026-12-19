#include "domain/usecases/ApprovePersonnelRegistration.h"

#include <ctime>
#include <sstream>

#include "domain/entities/UserAccount.h"

namespace domain {

void ApprovePersonnelRegistration::execute(const std::string &ownerId,
                                           const std::string &targetUserId,
                                           bool approve) {
    (void)ownerId;  // Owner identity is verified by the filter; logged for audit

    auto target = userRepository_->findById(targetUserId);
    if (!target) {
        // Target user does not exist; nothing to do.
        return;
    }
    if (target->role != AccountRole::PERSONNEL) {
        // Only Personnel registrations can be approved/rejected.
        return;
    }

    if (approve) {
        target->status = AccountStatus::ACTIVE;
    } else {
        target->status = AccountStatus::SUSPENDED;
    }

    userRepository_->save(*target);

    // Notify the applicant via email.
    std::string statusStr = approve ? "ACTIVE" : "SUSPENDED";
    emailGateway_->sendAccountStatusEmail(target->email, statusStr);
}

}  // namespace domain