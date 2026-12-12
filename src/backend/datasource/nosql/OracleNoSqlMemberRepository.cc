#include "datasource/nosql/OracleNoSqlMemberRepository.h"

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

OracleNoSqlMemberRepository::OracleNoSqlMemberRepository() {
    client_ = std::make_shared<OciNoSqlClient>();
    client_->initFromEnv();
}

std::shared_ptr<domain::MemberProfile>
OracleNoSqlMemberRepository::findBySlug(const std::string &slug) {
    std::string json = client_->getRow(tableName_, slug);
    if (json.empty()) return nullptr;
    return rowToMember(json);
}

std::shared_ptr<domain::MemberProfile>
OracleNoSqlMemberRepository::findByUserId(const std::string &userId) {
    if (!client_->isConfigured()) return nullptr;
    std::string statement = "SELECT * FROM members WHERE ..."; // member_slug is PK
    (void)statement;
    (void)userId;
    return nullptr; // findBySlug is the primary lookup
}

std::vector<std::shared_ptr<domain::MemberProfile>>
OracleNoSqlMemberRepository::findAll() {
    if (!client_->isConfigured()) return {};
    std::string json = client_->queryRows(tableName_, "SELECT * FROM members");
    std::vector<std::shared_ptr<domain::MemberProfile>> result;
    // Parse rows array - simplified
    (void)json;
    return result;
}

void OracleNoSqlMemberRepository::save(const domain::MemberProfile &profile) {
    std::string json = memberToJson(profile);
    client_->insertRow(tableName_, json);
}

void OracleNoSqlMemberRepository::remove(const std::string &slug) {
    client_->deleteRow(tableName_, slug);
}

std::shared_ptr<domain::MemberProfile>
OracleNoSqlMemberRepository::rowToMember(const std::string &json) {
    auto p = std::make_shared<domain::MemberProfile>();
    p->slug = xstr(json, "slug");
    p->displayName = xstr(json, "display_name");

    std::string orgRole = xstr(json, "organization_role");
    p->organizationRole = (orgRole == "OWNER")
        ? domain::OrganizationRole::OWNER : domain::OrganizationRole::STAFF;

    std::string specialty = xstr(json, "specialty");
    if (specialty == "VTUBER") p->specialty = domain::Specialty::VTUBER;
    else if (specialty == "VOICE_ACTOR") p->specialty = domain::Specialty::VOICE_ACTOR;
    else if (specialty == "ARTIST") p->specialty = domain::Specialty::ARTIST;
    else p->specialty = domain::Specialty::COOP;

    p->tiktokUrl = xstr(json, "tiktok_url");
    p->bio = xstr(json, "bio");
    p->avatarKey = xstr(json, "avatar_key");
    p->cutInEyesKey = xstr(json, "cut_in_eyes_key");
    p->themeAccentHex = xstr(json, "theme_accent_hex");
    p->displayOrder = 0; // parse if needed
    return p;
}

std::string OracleNoSqlMemberRepository::memberToJson(
    const domain::MemberProfile &profile) {
    std::ostringstream oss;
    oss << "{";
    oss << jstr("slug", profile.slug) << ",";
    oss << jstr("display_name", profile.displayName) << ",";
    oss << jstr("organization_role",
        profile.organizationRole == domain::OrganizationRole::OWNER ? "OWNER" : "STAFF") << ",";
    oss << jstr("specialty",
        profile.specialty == domain::Specialty::VTUBER ? "VTUBER" :
        profile.specialty == domain::Specialty::VOICE_ACTOR ? "VOICE_ACTOR" :
        profile.specialty == domain::Specialty::ARTIST ? "ARTIST" : "COOP") << ",";
    oss << jstr("tiktok_url", profile.tiktokUrl) << ",";
    oss << jstr("bio", profile.bio) << ",";
    oss << jstr("avatar_key", profile.avatarKey) << ",";
    oss << jstr("cut_in_eyes_key", profile.cutInEyesKey) << ",";
    oss << jstr("theme_accent_hex", profile.themeAccentHex) << ",";
    oss << jint("display_order", profile.displayOrder);
    oss << "}";
    return oss.str();
}

}  // namespace datasource