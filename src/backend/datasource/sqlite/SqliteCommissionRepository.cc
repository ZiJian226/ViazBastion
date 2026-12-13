#include "datasource/sqlite/SqliteCommissionRepository.h"

#include <vector>

namespace datasource {

SqliteCommissionRepository::SqliteCommissionRepository(const std::string &dbPath)
    : db_(std::make_shared<SqliteDb>(dbPath)) {
    db_->runSchema();
}

std::shared_ptr<domain::Commission>
SqliteCommissionRepository::findById(const std::string &commissionId) {
    std::shared_ptr<domain::Commission> result = nullptr;
    db_->query("SELECT * FROM commissions WHERE commission_id = ?",
               [&](sqlite3_stmt *stmt) {
                   result = rowToCommission(stmt);
               },
               commissionId);
    return result;
}

std::vector<std::shared_ptr<domain::Commission>>
SqliteCommissionRepository::findByMemberSlug(const std::string &memberSlug) {
    std::vector<std::shared_ptr<domain::Commission>> result;
    db_->query("SELECT * FROM commissions WHERE member_slug = ?",
               [&](sqlite3_stmt *stmt) {
                   result.push_back(rowToCommission(stmt));
               },
               memberSlug);
    return result;
}

std::vector<std::shared_ptr<domain::Commission>>
SqliteCommissionRepository::findAll() {
    std::vector<std::shared_ptr<domain::Commission>> result;
    db_->query("SELECT * FROM commissions",
               [&](sqlite3_stmt *stmt) {
                   result.push_back(rowToCommission(stmt));
               });
    return result;
}

void SqliteCommissionRepository::save(const domain::Commission &commission) {
    auto existing = findById(commission.commissionId);
    std::string showcaseJson = serializeTiktokUrls(commission.showcaseTiktokUrls);
    if (existing) {
        db_->execute(
            "UPDATE commissions SET member_slug = ?, category = ?, is_open = ?, "
            "description = ?, showcase_tiktok_urls = ?, updated_at = ? "
            "WHERE commission_id = ?",
            commission.memberSlug,
            (commission.category == domain::CommissionCategory::ART ? "ART" : "VOICE_ACTING"),
            commission.isOpen ? 1 : 0,
            commission.description,
            showcaseJson,
            commission.updatedAt,
            commission.commissionId);
    } else {
        db_->execute(
            "INSERT INTO commissions (commission_id, member_slug, category, is_open, "
            "description, showcase_tiktok_urls, updated_at) "
            "VALUES (?, ?, ?, ?, ?, ?, ?)",
            commission.commissionId,
            commission.memberSlug,
            (commission.category == domain::CommissionCategory::ART ? "ART" : "VOICE_ACTING"),
            commission.isOpen ? 1 : 0,
            commission.description,
            showcaseJson,
            commission.updatedAt);
    }
}

void SqliteCommissionRepository::remove(const std::string &commissionId) {
    db_->execute("DELETE FROM commissions WHERE commission_id = ?", commissionId);
}

std::shared_ptr<domain::Commission>
SqliteCommissionRepository::rowToCommission(sqlite3_stmt *stmt) const {
    auto c = std::make_shared<domain::Commission>();
    c->commissionId = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
    c->memberSlug = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));

    std::string categoryStr = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));
    c->category = (categoryStr == "ART")
        ? domain::CommissionCategory::ART : domain::CommissionCategory::VOICE_ACTING;

    c->isOpen = sqlite3_column_int(stmt, 3) != 0;
    c->description = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 4));

    std::string showcaseJson = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 5));
    c->showcaseTiktokUrls = deserializeTiktokUrls(showcaseJson);

    c->updatedAt = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 6));
    return c;
}

std::string SqliteCommissionRepository::serializeTiktokUrls(
    const std::vector<std::string> &urls) const {
    std::string json = "[";
    for (size_t i = 0; i < urls.size(); ++i) {
        if (i > 0) json += ",";
        json += "\"";
        // Escape quotes and backslashes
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

std::vector<std::string> SqliteCommissionRepository::deserializeTiktokUrls(
    const std::string &json) const {
    std::vector<std::string> result;
    if (json.empty() || json == "[]") return result;

    // Simple JSON array parser for strings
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