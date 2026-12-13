#pragma once

#include <memory>
#include <string>
#include <vector>

#include "domain/entities/Commission.h"
#include "domain/ports/ICommissionRepository.h"
#include "datasource/sqlite/SqliteDb.h"

namespace datasource {

// SQLite implementation of domain::ICommissionRepository.
class SqliteCommissionRepository : public domain::ICommissionRepository {
public:
    explicit SqliteCommissionRepository(const std::string &dbPath);
    ~SqliteCommissionRepository() override = default;

    std::shared_ptr<domain::Commission> findById(
        const std::string &commissionId) override;
    std::vector<std::shared_ptr<domain::Commission>> findByMemberSlug(
        const std::string &memberSlug) override;
    std::vector<std::shared_ptr<domain::Commission>> findAll() override;
    void save(const domain::Commission &commission) override;
    void remove(const std::string &commissionId) override;

private:
    std::shared_ptr<SqliteDb> db_;

    std::shared_ptr<domain::Commission> rowToCommission(sqlite3_stmt *stmt) const;
    std::string serializeTiktokUrls(const std::vector<std::string> &urls) const;
    std::vector<std::string> deserializeTiktokUrls(const std::string &json) const;
};

}  // namespace datasource