#pragma once

#include <memory>
#include <string>
#include <vector>

#include "domain/entities/MemberProfile.h"
#include "domain/ports/IMemberRepository.h"
#include "datasource/sqlite/SqliteDb.h"

namespace datasource {

// SQLite implementation of domain::IMemberRepository.
class SqliteMemberRepository : public domain::IMemberRepository {
public:
    explicit SqliteMemberRepository(const std::string &dbPath);
    ~SqliteMemberRepository() override = default;

    std::shared_ptr<domain::MemberProfile> findBySlug(
        const std::string &slug) override;
    std::shared_ptr<domain::MemberProfile> findByUserId(
        const std::string &userId) override;
    std::vector<std::shared_ptr<domain::MemberProfile>> findAll() override;
    void save(const domain::MemberProfile &profile) override;
    void remove(const std::string &slug) override;

private:
    std::shared_ptr<SqliteDb> db_;

    std::shared_ptr<domain::MemberProfile> rowToMember(sqlite3_stmt *stmt) const;
};

}  // namespace datasource