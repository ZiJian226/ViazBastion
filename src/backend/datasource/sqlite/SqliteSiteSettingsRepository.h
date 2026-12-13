#pragma once

#include <memory>
#include <string>
#include <vector>

#include "domain/entities/SiteSettings.h"
#include "domain/ports/ISiteSettingsRepository.h"
#include "datasource/sqlite/SqliteDb.h"

namespace datasource {

// SQLite implementation of domain::ISiteSettingsRepository.
class SqliteSiteSettingsRepository : public domain::ISiteSettingsRepository {
public:
    explicit SqliteSiteSettingsRepository(const std::string &dbPath);
    ~SqliteSiteSettingsRepository() override = default;

    std::shared_ptr<domain::SiteSettings> findGlobal() override;
    void save(const domain::SiteSettings &settings) override;

private:
    std::shared_ptr<SqliteDb> db_;

    std::shared_ptr<domain::SiteSettings> rowToSettings(sqlite3_stmt *stmt) const;
    std::string serializeTiktokUrls(const std::vector<std::string> &urls) const;
    std::vector<std::string> deserializeTiktokUrls(const std::string &json) const;
};

}  // namespace datasource