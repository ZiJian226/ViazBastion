#pragma once

#include <memory>
#include <string>

#include "domain/entities/UserAccount.h"
#include "domain/ports/IUserRepository.h"

namespace datasource {

// Stub implementation of domain::IUserRepository backed by Oracle Cloud
// NoSQL (not implemented: returns empty / no-op).
class OracleNoSqlUserRepository : public domain::IUserRepository {
public:
    std::shared_ptr<domain::UserAccount> findById(
        const std::string &userId) override;
    std::shared_ptr<domain::UserAccount> findByEmail(
        const std::string &email) override;
    void save(const domain::UserAccount &account) override;
};

}  // namespace datasource