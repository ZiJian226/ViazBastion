#include "domain/usecases/ApproveStaffRegistration.h"

namespace domain {

void ApproveStaffRegistration::execute(const std::string &ownerId,
                                       const std::string &targetUserId,
                                       bool approve) {
    (void)ownerId;
    (void)targetUserId;
    (void)approve;
    // Not implemented: set users.status = ACTIVE (approve) or SUSPENDED
    // (reject), then send notification email via emailGateway_.
}

}  // namespace domain