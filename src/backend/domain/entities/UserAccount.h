#pragma once

#include <string>

namespace domain {

// SPEC.md §6: users.role  = "OWNER" | "STAFF"
// SPEC.md §6: users.status = "PENDING" | "ACTIVE" | "SUSPENDED"
enum class AccountRole { OWNER, STAFF };
enum class AccountStatus { PENDING, ACTIVE, SUSPENDED };

struct UserAccount {
    std::string userId;
    std::string email;
    std::string passwordHash;
    std::string googleSub;
    AccountRole role = AccountRole::STAFF;
    AccountStatus status = AccountStatus::PENDING;
    std::string memberSlug;
    std::string createdAt;
};

}  // namespace domain