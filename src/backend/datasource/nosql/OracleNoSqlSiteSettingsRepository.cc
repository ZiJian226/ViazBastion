#include "datasource/nosql/OracleNoSqlSiteSettingsRepository.h"

#include <ctime>
#include <sstream>

namespace datasource {

namespace {

std::string jstr(const std::string &key, const std::string &value) {
    std::ostringstream oss;
    oss << "\"" << key << "\":\"";
    for (char c : value) {
        if (c == '"') oss << "\\\"";
        else if (c == '\\') oss << "\\\\";
        else oss << c;
    }
    oss << "\"";
    return oss.str();
}

std::string xstr(const std::string &json, const std::string &key) {
    std::string search = "\"" + key + "\"";
    size_t pos = json.find(search);
    if (pos == std::string::npos) return "";
    size_t colon = json.find(':', pos + search.size());
    if (colon == std::string::npos) return "";
    size_t vs = json.find('"', colon + 1);
    if (vs == std::string::npos) return "";
    size_t ve = json.find('"', vs + 1);
    if (ve == std::string::npos) return "";
    return json.substr(vs + 1, ve - vs - 1);
}

}  // namespace

OracleNoSqlSiteSettingsRepository::OracleNoSqlSiteSettingsRepository() {
    client_ = std::make_shared<OciNoSqlClient>();
    client_->initFromEnv();
}

std::shared_ptr<domain::SiteSettings>
OracleNoSqlSiteSettingsRepository::findGlobal() {
    std::string json = client_->getRow(tableName_, "GLOBAL");
    if (json.empty()) return nullptr;
    return rowToSettings(json);
}

void OracleNoSqlSiteSettingsRepository::save(const domain::SiteSettings &settings) {
    std::string json = settingsToJson(settings);
    client_->insertRow(tableName_, json);
}

std::shared_ptr<domain::SiteSettings>
OracleNoSqlSiteSettingsRepository::rowToSettings(const std::string &json) {
    auto s = std::make_shared<domain::SiteSettings>();
    std::string ls = xstr(json, "live_status");
    if (ls == "LIVE") s->liveStatus = domain::LiveStatus::LIVE;
    else if (ls == "COOP_OPEN") s->liveStatus = domain::LiveStatus::COOP_OPEN;
    else s->liveStatus = domain::LiveStatus::OFFLINE;
    s->announcementBanner = xstr(json, "announcement_banner");
    s->updatedAt = xstr(json, "updated_at");
    return s;
}

std::string OracleNoSqlSiteSettingsRepository::settingsToJson(
    const domain::SiteSettings &settings) {
    std::ostringstream oss;
    oss << "{";
    oss << jstr("setting_id", settings.settingId) << ",";
    oss << jstr("live_status",
        settings.liveStatus == domain::LiveStatus::LIVE ? "LIVE" :
        settings.liveStatus == domain::LiveStatus::COOP_OPEN ? "COOP_OPEN" : "OFFLINE") << ",";
    oss << "\"featured_tiktok_urls\":[]" << ",";
    oss << jstr("announcement_banner", settings.announcementBanner) << ",";
    oss << jstr("updated_at", settings.updatedAt);
    oss << "}";
    return oss.str();
}

}  // namespace datasource