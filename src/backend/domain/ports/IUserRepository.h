#pragma once

#include <memory>
#include <string>

#include "domain/entities/UserAccount.h"

namespace domain {

class IUserRepository {
public:
    virtual ~IUserRepository() = default;

    virtual std::shared_ptr<UserAccount> findById(
        const std::string &userId) = 0;
    virtual std::shared_ptr<UserAccount> findByEmail(
        const std::string &email) = 0;
    virtual void save(const UserAccount &account) = 0;
};

}  // namespace domain