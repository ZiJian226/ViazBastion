#include "datasource/sqlite/SqliteMemberRepository.h"

#include <vector>

namespace datasource {

SqliteMemberRepository::SqliteMemberRepository(const std::string &dbPath)
    : db_(std::make_shared<SqliteDb>(dbPath)) {
    db_->runSchema();
}

std::shared_ptr<domain::MemberProfile>
SqliteMemberRepository::findBySlug(const std::string &slug) {
    std::shared_ptr<domain::MemberProfile> result = nullptr;
    db_->query("SELECT * FROM members WHERE slug = ?",
               [&](sqlite3_stmt *stmt) {
                   result = rowToMember(stmt);
               },
               slug);
    return result;
}

std::shared_ptr<domain::MemberProfile>
SqliteMemberRepository::findByUserId(const std::string &userId) {
    // member_slug in members table is the PK, user_id is in users table
    // We need to find the user first to get member_slug, then look up member
    std::shared_ptr<domain::MemberProfile> result = nullptr;
    db_->query(
        "SELECT m.* FROM members m "
        "JOIN users u ON m.slug = u.member_slug "
        "WHERE u.user_id = ?",
        [&](sqlite3_stmt *stmt) {
            result = rowToMember(stmt);
        },
        userId);
    return result;
}

std::vector<std::shared_ptr<domain::MemberProfile>>
SqliteMemberRepository::findAll() {
    std::vector<std::shared_ptr<domain::MemberProfile>> result;
    db_->query("SELECT * FROM members ORDER BY display_order",
               [&](sqlite3_stmt *stmt) {
                   result.push_back(rowToMember(stmt));
               });
    return result;
}

void SqliteMemberRepository::save(const domain::MemberProfile &profile) {
    auto existing = findBySlug(profile.slug);
    if (existing) {
        db_->execute(
            "UPDATE members SET display_name = ?, organization_role = ?, "
            "specialty = ?, tiktok_url = ?, bio = ?, avatar_key = ?, "
            "cut_in_eyes_key = ?, theme_accent_hex = ?, display_order = ? "
            "WHERE slug = ?",
            profile.displayName,
            (profile.organizationRole == domain::OrganizationRole::OWNER ? "OWNER" : "STAFF"),
            (profile.specialty == domain::Specialty::VTUBER ? "VTUBER" :
             profile.specialty == domain::Specialty::VOICE_ACTOR ? "VOICE_ACTOR" :
             profile.specialty == domain::Specialty::ARTIST ? "ARTIST" : "COOP"),
            profile.tiktokUrl,
            profile.bio,
            profile.avatarKey,
            profile.cutInEyesKey,
            profile.themeAccentHex,
            profile.displayOrder,
            profile.slug);
    } else {
        db_->execute(
            "INSERT INTO members (slug, display_name, organization_role, specialty, "
            "tiktok_url, bio, avatar_key, cut_in_eyes_key, theme_accent_hex, display_order) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?)",
            profile.slug,
            profile.displayName,
            (profile.organizationRole == domain::OrganizationRole::OWNER ? "OWNER" : "STAFF"),
            (profile.specialty == domain::Specialty::VTUBER ? "VTUBER" :
             profile.specialty == domain::Specialty::VOICE_ACTOR ? "VOICE_ACTOR" :
             profile.specialty == domain::Specialty::ARTIST ? "ARTIST" : "COOP"),
            profile.tiktokUrl,
            profile.bio,
            profile.avatarKey,
            profile.cutInEyesKey,
            profile.themeAccentHex,
            profile.displayOrder);
    }
}

void SqliteMemberRepository::remove(const std::string &slug) {
    db_->execute("DELETE FROM members WHERE slug = ?", slug);
}

std::shared_ptr<domain::MemberProfile>
SqliteMemberRepository::rowToMember(sqlite3_stmt *stmt) const {
    auto p = std::make_shared<domain::MemberProfile>();
    p->slug = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
    p->displayName = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));

    std::string orgRole = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));
    p->organizationRole = (orgRole == "OWNER")
        ? domain::OrganizationRole::OWNER : domain::OrganizationRole::PERSONNEL;

    std::string specialty = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 3));
    if (specialty == "VTUBER") p->specialty = domain::Specialty::VTUBER;
    else if (specialty == "VOICE_ACTOR") p->specialty = domain::Specialty::VOICE_ACTOR;
    else if (specialty == "ARTIST") p->specialty = domain::Specialty::ARTIST;
    else p->specialty = domain::Specialty::COOP;

    p->tiktokUrl = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 4));
    p->bio = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 5));
    p->avatarKey = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 6));
    p->cutInEyesKey = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 7));
    p->themeAccentHex = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 8));
    p->displayOrder = sqlite3_column_int(stmt, 9);
    return p;
}

}  // namespace datasource