#include "datasource/nosql/OracleNoSqlUserRepository.h"

#include <ctime>
#include <sstream>

#include "util/PasswordHasher.h"

namespace datasource {

namespace {

std::string jsonStr(const std::string &key, const std::string &value) {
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

std::string jsonStr(const std::string &key, int value) {
    std::ostringstream oss;
    oss << "\"" << key << "\":" << value;
    return oss.str();
}

std::string extractJsonString(const std::string &json, const std::string &key) {
    std::string search = "\"" + key + "\"";
    size_t pos = json.find(search);
    if (pos == std::string::npos) return "";
    size_t colon = json.find(':', pos + search.size());
    if (colon == std::string::npos) return "";
    size_t valStart = json.find('"', colon + 1);
    if (valStart == std::string::npos) return "";
    size_t valEnd = json.find('"', valStart + 1);
    if (valEnd == std::string::npos) return "";
    return json.substr(valStart + 1, valEnd - valStart - 1);
}

int extractJsonInt(const std::string &json, const std::string &key, int def = 0) {
    std::string search = "\"" + key + "\"";
    size_t pos = json.find(search);
    if (pos == std::string::npos) return def;
    size_t colon = json.find(':', pos + search.size());
    if (colon == std::string::npos) return def;
    size_t valStart = colon + 1;
    while (valStart < json.size() && (json[valStart] == ' ' || json[valStart] == '\t'))
        ++valStart;
    size_t valEnd = valStart;
    while (valEnd < json.size() && json[valEnd] >= '0' && json[valEnd] <= '9')
        ++valEnd;
    if (valEnd == valStart) return def;
    return std::stoi(json.substr(valStart, valEnd - valStart));
}

}  // namespace

OracleNoSqlUserRepository::OracleNoSqlUserRepository() {
    client_ = std::make_shared<OciNoSqlClient>();
    client_->initFromEnv();
}

std::shared_ptr<domain::UserAccount>
OracleNoSqlUserRepository::findById(const std::string &userId) {
    std::string json = client_->getRow(tableName_, userId);
    if (json.empty())
        return nullptr;
    return rowToUser(json);
}

std::shared_ptr<domain::UserAccount>
OracleNoSqlUserRepository::findByEmail(const std::string &email) {
    if (!client_->isConfigured())
        return nullptr;
    std::string statement = "SELECT * FROM users WHERE email = '" + email + "'";
    std::string json = client_->queryRows(tableName_, statement);
    if (json.empty())
        return nullptr;
    size_t rowsPos = json.find("\"rows\"");
    if (rowsPos == std::string::npos) return nullptr;
    size_t bracket = json.find('[', rowsPos);
    if (bracket == std::string::npos) return nullptr;
    size_t endBracket = json.find(']', bracket);
    if (endBracket == std::string::npos) return nullptr;
    std::string firstRow = json.substr(bracket + 1, endBracket - bracket - 1);
    if (firstRow.empty() || firstRow == "null")
        return nullptr;
    return rowToUser(firstRow);
}

void OracleNoSqlUserRepository::save(const domain::UserAccount &account) {
    std::string json = userToJson(account);
    auto existing = findById(account.userId);
    if (existing) {
        client_->updateRow(tableName_, account.userId, json);
    } else {
        client_->insertRow(tableName_, json);
    }
}

std::shared_ptr<domain::UserAccount>
OracleNoSqlUserRepository::rowToUser(const std::string &json) {
    auto user = std::make_shared<domain::UserAccount>();
    user->userId = extractJsonString(json, "user_id");
    user->email = extractJsonString(json, "email");
    user->passwordHash = extractJsonString(json, "password_hash");
    user->googleSub = extractJsonString(json, "google_sub");

    std::string roleStr = extractJsonString(json, "role");
    user->role = (roleStr == "OWNER") ? domain::AccountRole::OWNER
                                      : domain::AccountRole::STAFF;

    std::string statusStr = extractJsonString(json, "status");
    if (statusStr == "ACTIVE")
        user->status = domain::AccountStatus::ACTIVE;
    else if (statusStr == "SUSPENDED")
        user->status = domain::AccountStatus::SUSPENDED;
    else
        user->status = domain::AccountStatus::PENDING;

    user->memberSlug = extractJsonString(json, "member_slug");
    user->createdAt = extractJsonString(json, "created_at");
    return user;
}

std::string OracleNoSqlUserRepository::userToJson(
    const domain::UserAccount &account) {
    std::ostringstream oss;
    oss << "{";
    oss << jsonStr("user_id", account.userId) << ",";
    oss << jsonStr("email", account.email) << ",";
    oss << jsonStr("password_hash", account.passwordHash) << ",";
    oss << jsonStr("google_sub", account.googleSub) << ",";
    oss << jsonStr("role", account.role == domain::AccountRole::OWNER ? "OWNER" : "STAFF") << ",";
    oss << jsonStr("status",
                   account.status == domain::AccountStatus::ACTIVE ? "ACTIVE" :
                   account.status == domain::AccountStatus::SUSPENDED ? "SUSPENDED" : "PENDING") << ",";
    oss << jsonStr("member_slug", account.memberSlug) << ",";
    oss << jsonStr("created_at", account.createdAt);
    oss << "}";
    return oss.str();
}

}  // namespace datasource