#include "datasource/sqlite/SqliteUserRepository.h"

#include <ctime>

namespace datasource {

SqliteUserRepository::SqliteUserRepository(const std::string &dbPath)
    : db_(std::make_shared<SqliteDb>(dbPath)) {
    db_->runSchema();
}

std::shared_ptr<domain::UserAccount>
SqliteUserRepository::findById(const std::string &userId) {
    std::shared_ptr<domain::UserAccount> result = nullptr;
    db_->query("SELECT * FROM users WHERE user_id = ?",
               [&](sqlite3_stmt *stmt) {
                   result = rowToUser(stmt);
               },
               userId);
    return result;
}

std::shared_ptr<domain::UserAccount>
SqliteUserRepository::findByEmail(const std::string &email) {
    std::shared_ptr<domain::UserAccount> result = nullptr;
    db_->query("SELECT * FROM users WHERE email = ?",
               [&](sqlite3_stmt *stmt) {
                   result = rowToUser(stmt);
               },
               email);
    return result;
}

void SqliteUserRepository::save(const domain::UserAccount &account) {
    auto existing = findById(account.userId);
    if (existing) {
        db_->execute(
            "UPDATE users SET email = ?, password_hash = ?, google_sub = ?, "
            "role = ?, status = ?, member_slug = ?, created_at = ? "
            "WHERE user_id = ?",
            account.email,
            account.passwordHash,
            account.googleSub,
            (account.role == domain::AccountRole::OWNER ? "OWNER" : "STAFF"),
            (account.status == domain::AccountStatus::ACTIVE ? "ACTIVE" :
             account.status == domain::AccountStatus::SUSPENDED ? "SUSPENDED" : "PENDING"),
            account.memberSlug,
            account.createdAt,
            account.userId);
    } else {
        db_->execute(
            "INSERT INTO users (user_id, email, password_hash, google_sub, "
            "role, status, member_slug, created_at) "
            "VALUES (?, ?, ?, ?, ?, ?, ?, ?)",
            account.userId,
            account.email,
            account.passwordHash,
            account.googleSub,
            (account.role == domain::AccountRole::OWNER ? "OWNER" : "STAFF"),
            (account.status == domain::AccountStatus::ACTIVE ? "ACTIVE" :
             account.status == domain::AccountStatus::SUSPENDED ? "SUSPENDED" : "PENDING"),
            account.memberSlug,
            account.createdAt);
    }
}

std::shared_ptr<domain::UserAccount>
SqliteUserRepository::rowToUser(sqlite3_stmt *stmt) const {
    auto user = std::make_shared<domain::UserAccount>();
    user->userId = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));
    user->email = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
    user->passwordHash = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));
    user->googleSub = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 3));

    std::string roleStr = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 4));
    user->role = (roleStr == "OWNER") ? domain::AccountRole::OWNER
                                      : domain::AccountRole::PERSONNEL;

    std::string statusStr = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 5));
    if (statusStr == "ACTIVE")
        user->status = domain::AccountStatus::ACTIVE;
    else if (statusStr == "SUSPENDED")
        user->status = domain::AccountStatus::SUSPENDED;
    else
        user->status = domain::AccountStatus::PENDING;

    user->memberSlug = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 6));
    user->createdAt = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 7));
    return user;
}

}  // namespace datasource