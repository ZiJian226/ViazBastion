#include "datasource/nosql/OracleNoSqlCommissionRepository.h"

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

std::string jint(const std::string &key, int value) {
    std::ostringstream oss;
    oss << "\"" << key << "\":" << value;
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

OracleNoSqlCommissionRepository::OracleNoSqlCommissionRepository() {
    client_ = std::make_shared<OciNoSqlClient>();
    client_->initFromEnv();
}

std::shared_ptr<domain::Commission>
OracleNoSqlCommissionRepository::findById(const std::string &commissionId) {
    (void)commissionId;
    return nullptr;
}

std::vector<std::shared_ptr<domain::Commission>>
OracleNoSqlCommissionRepository::findByMemberSlug(
    const std::string &memberSlug) {
    if (!client_->isConfigured()) return {};
    std::string statement = "SELECT * FROM commissions WHERE member_slug = '" + memberSlug + "'";
    std::string json = client_->queryRows(tableName_, statement);
    std::vector<std::shared_ptr<domain::Commission>> result;
    (void)json;
    return result;
}

std::vector<std::shared_ptr<domain::Commission>>
OracleNoSqlCommissionRepository::findAll() {
    if (!client_->isConfigured()) return {};
    std::string json = client_->queryRows(tableName_, "SELECT * FROM commissions");
    std::vector<std::shared_ptr<domain::Commission>> result;
    (void)json;
    return result;
}

void OracleNoSqlCommissionRepository::save(const domain::Commission &commission) {
    std::string json = commissionToJson(commission);
    client_->insertRow(tableName_, json);
}

void OracleNoSqlCommissionRepository::remove(const std::string &commissionId) {
    client_->deleteRow(tableName_, commissionId);
}

std::shared_ptr<domain::Commission>
OracleNoSqlCommissionRepository::rowToCommission(const std::string &json) {
    auto c = std::make_shared<domain::Commission>();
    c->commissionId = xstr(json, "commission_id");
    c->memberSlug = xstr(json, "member_slug");
    c->category = (xstr(json, "category") == "ART")
        ? domain::CommissionCategory::ART : domain::CommissionCategory::VOICE_ACTING;
    c->isOpen = (xstr(json, "is_open") == "true");
    c->description = xstr(json, "description");
    c->updatedAt = xstr(json, "updated_at");
    return c;
}

std::string OracleNoSqlCommissionRepository::commissionToJson(
    const domain::Commission &commission) {
    std::ostringstream oss;
    oss << "{";
    oss << jstr("commission_id", commission.commissionId) << ",";
    oss << jstr("member_slug", commission.memberSlug) << ",";
    oss << jstr("category",
        commission.category == domain::CommissionCategory::ART ? "ART" : "VOICE_ACTING") << ",";
    oss << "\"is_open\":" << (commission.isOpen ? "true" : "false") << ",";
    oss << jstr("description", commission.description) << ",";
    oss << "\"showcase_tiktok_urls\":[]" << ",";
    oss << jstr("updated_at", commission.updatedAt);
    oss << "}";
    return oss.str();
}

}  // namespace datasource