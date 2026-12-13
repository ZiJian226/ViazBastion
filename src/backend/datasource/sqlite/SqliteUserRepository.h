#pragma once

#include <memory>
#include <string>

#include "domain/entities/UserAccount.h"
#include "domain/ports/IUserRepository.h"
#include "datasource/sqlite/SqliteDb.h"

namespace datasource {

// SQLite implementation of domain::IUserRepository.
class SqliteUserRepository : public domain::IUserRepository {
public:
    explicit SqliteUserRepository(const std::string &dbPath);
    ~SqliteUserRepository() override = default;

    std::shared_ptr<domain::UserAccount> findById(
        const std::string &userId) override;
    std::shared_ptr<domain::UserAccount> findByEmail(
        const std::string &email) override;
    void save(const domain::UserAccount &account) override;

private:
    std::shared_ptr<SqliteDb> db_;

    std::shared_ptr<domain::UserAccount> rowToUser(sqlite3_stmt *stmt) const;
};

}  // namespace datasource