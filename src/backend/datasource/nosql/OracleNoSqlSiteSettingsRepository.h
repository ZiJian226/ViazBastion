#pragma once

#include <memory>
#include <string>

#include "domain/entities/SiteSettings.h"
#include "domain/ports/ISiteSettingsRepository.h"

#include "datasource/nosql/OciNoSqlClient.h"

namespace datasource {

class OracleNoSqlSiteSettingsRepository : public domain::ISiteSettingsRepository {
public:
    OracleNoSqlSiteSettingsRepository();
    ~OracleNoSqlSiteSettingsRepository() override = default;

    std::shared_ptr<domain::SiteSettings> findGlobal() override;
    void save(const domain::SiteSettings &settings) override;

private:
    std::shared_ptr<OciNoSqlClient> client_;
    std::string tableName_ = "site_settings";

    std::shared_ptr<domain::SiteSettings> rowToSettings(const std::string &json);
    std::string settingsToJson(const domain::SiteSettings &settings);
};

}  // namespace datasource