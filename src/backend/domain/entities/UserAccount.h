#pragma once

#include <string>

namespace domain {

// SPEC.md §6: users.role  = "OWNER" | "STAFF"
// SPEC.md §6: users.status = "PENDING" | "ACTIVE" | "SUSPENDED"
// Note: The stored role string in the database remains "STAFF" for backward
// compatibility. The C++ enum uses "PERSONNEL" as the user-facing term.
enum class AccountRole { OWNER, PERSONNEL };
enum class AccountStatus { PENDING, ACTIVE, SUSPENDED };

struct UserAccount {
    std::string userId;
    std::string email;
    std::string passwordHash;
    std::string googleSub;
    AccountRole role = AccountRole::PERSONNEL;
    AccountStatus status = AccountStatus::PENDING;
    std::string memberSlug;
    std::string createdAt;
};

}  // namespace domain