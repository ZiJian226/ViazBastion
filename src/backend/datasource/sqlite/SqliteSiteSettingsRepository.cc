#include "datasource/sqlite/SqliteSiteSettingsRepository.h"

namespace datasource {

SqliteSiteSettingsRepository::SqliteSiteSettingsRepository(const std::string &dbPath)
    : db_(std::make_shared<SqliteDb>(dbPath)) {
    db_->runSchema();
}

std::shared_ptr<domain::SiteSettings>
SqliteSiteSettingsRepository::findGlobal() {
    std::shared_ptr<domain::SiteSettings> result = nullptr;
    db_->query("SELECT * FROM site_settings WHERE setting_id = ?",
               [&](sqlite3_stmt *stmt) {
                   result = rowToSettings(stmt);
               },
               "GLOBAL");
    return result;
}

void SqliteSiteSettingsRepository::save(const domain::SiteSettings &settings) {
    std::string featuredJson = serializeTiktokUrls(settings.featuredTiktokUrls);
    auto existing = findGlobal();
    if (existing) {
        db_->execute(
            "UPDATE site_settings SET live_status = ?, featured_tiktok_urls = ?, "
            "announcement_banner = ?, updated_at = ? WHERE setting_id = ?",
            (settings.liveStatus == domain::LiveStatus::LIVE ? "LIVE" :
             settings.liveStatus == domain::LiveStatus::COOP_OPEN ? "COOP_OPEN" : "OFFLINE"),
            featuredJson,
            settings.announcementBanner,
            settings.updatedAt,
            "GLOBAL");
    } else {
        db_->execute(
            "INSERT INTO site_settings (setting_id, live_status, featured_tiktok_urls, "
            "announcement_banner, updated_at) "
            "VALUES (?, ?, ?, ?, ?)",
            "GLOBAL",
            (settings.liveStatus == domain::LiveStatus::LIVE ? "LIVE" :
             settings.liveStatus == domain::LiveStatus::COOP_OPEN ? "COOP_OPEN" : "OFFLINE"),
            featuredJson,
            settings.announcementBanner,
            settings.updatedAt);
    }
}

std::shared_ptr<domain::SiteSettings>
SqliteSiteSettingsRepository::rowToSettings(sqlite3_stmt *stmt) const {
    auto s = std::make_shared<domain::SiteSettings>();
    std::string ls = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
    if (ls == "LIVE") s->liveStatus = domain::LiveStatus::LIVE;
    else if (ls == "COOP_OPEN") s->liveStatus = domain::LiveStatus::COOP_OPEN;
    else s->liveStatus = domain::LiveStatus::OFFLINE;

    std::string featuredJson = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));
    s->featuredTiktokUrls = deserializeTiktokUrls(featuredJson);

    s->announcementBanner = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 3));
    s->updatedAt = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 4));
    return s;
}

std::string SqliteSiteSettingsRepository::serializeTiktokUrls(
    const std::vector<std::string> &urls) const {
    std::string json = "[";
    for (size_t i = 0; i < urls.size(); ++i) {
        if (i > 0) json += ",";
        json += "\"";
        for (char ch : urls[i]) {
            if (ch == '"') json += "\\\"";
            else if (ch == '\\') json += "\\\\";
            else json += ch;
        }
        json += "\"";
    }
    json += "]";
    return json;
}

std::vector<std::string> SqliteSiteSettingsRepository::deserializeTiktokUrls(
    const std::string &json) const {
    std::vector<std::string> result;
    if (json.empty() || json == "[]") return result;

    size_t pos = 0;
    while (pos < json.size()) {
        if (json[pos] == '"') {
            ++pos;
            std::string val;
            while (pos < json.size() && json[pos] != '"') {
                if (json[pos] == '\\' && pos + 1 < json.size()) {
                    ++pos;
                    if (json[pos] == '"') val += '"';
                    else if (json[pos] == '\\') val += '\\';
                    else val += json[pos];
                } else {
                    val += json[pos];
                }
                ++pos;
            }
            result.push_back(val);
        }
        ++pos;
    }
    return result;
}

}  // namespace datasource