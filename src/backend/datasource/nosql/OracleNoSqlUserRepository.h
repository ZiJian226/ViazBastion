#pragma once

#include <memory>
#include <string>

#include "domain/entities/UserAccount.h"
#include "domain/ports/IUserRepository.h"

#include "datasource/nosql/OciNoSqlClient.h"

namespace datasource {

// Oracle Cloud NoSQL implementation of domain::IUserRepository.
// Uses the OCI NoSQL Data Plane REST API via OciNoSqlClient.
// All configuration is read from environment variables (SPEC.md §3).
class OracleNoSqlUserRepository : public domain::IUserRepository {
public:
    OracleNoSqlUserRepository();
    ~OracleNoSqlUserRepository() override = default;

    std::shared_ptr<domain::UserAccount> findById(
        const std::string &userId) override;
    std::shared_ptr<domain::UserAccount> findByEmail(
        const std::string &email) override;
    void save(const domain::UserAccount &account) override;

private:
    std::shared_ptr<OciNoSqlClient> client_;
    std::string tableName_ = "users";

    std::shared_ptr<domain::UserAccount> rowToUser(const std::string &json);
    std::string userToJson(const domain::UserAccount &account);
};

}  // namespace datasource