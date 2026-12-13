#include "datasource/sqlite/SqliteDb.h"

#include <filesystem>
#include <stdexcept>
#include <string>

namespace datasource {

SqliteDb::SqliteDb(const std::string &dbPath) {
    // Ensure the parent directory exists and is usable. SQLite can create the
    // database FILE (SQLITE_OPEN_CREATE) but not missing parent DIRECTORIES, so
    // a path like /data/viazbastion.db fails if /data is absent. Create it.
    try {
        std::filesystem::path p(dbPath);
        if (p.has_parent_path() && !p.parent_path().empty()) {
            std::filesystem::create_directories(p.parent_path());
        }
    } catch (const std::exception &e) {
        throw std::runtime_error(
            "Failed to prepare SQLite directory for '" + dbPath + "': " + e.what() +
            " (the DATABASE_PATH directory must be writable — mount a volume there)");
    }

    int rc = sqlite3_open_v2(dbPath.c_str(), &db_,
                             SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
                             nullptr);
    if (rc != SQLITE_OK) {
        std::string err = db_ ? sqlite3_errmsg(db_) : "sqlite3_open_v2 failed (null db)";
        if (db_) sqlite3_close(db_);
        db_ = nullptr;
        throw std::runtime_error("Failed to open SQLite database at '" + dbPath + "': " + err);
    }

    // Enable foreign keys and WAL mode for better concurrency
    exec("PRAGMA foreign_keys = ON;");
    exec("PRAGMA journal_mode = WAL;");
}

SqliteDb::~SqliteDb() {
    if (db_) {
        sqlite3_close(db_);
        db_ = nullptr;
    }
}

void SqliteDb::exec(const std::string &sql) const {
    char *errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::string err = errMsg ? errMsg : "unknown error";
        sqlite3_free(errMsg);
        throw std::runtime_error("SQLite exec failed: " + err + " (SQL: " + sql + ")");
    }
}

void SqliteDb::runSchema() const {
    // Schema from ARCHITECTURE.md §3
    // 1. users table
    exec(R"(
        CREATE TABLE IF NOT EXISTS users (
            user_id        TEXT PRIMARY KEY,
            email          TEXT NOT NULL UNIQUE,
            password_hash  TEXT,
            google_sub     TEXT,
            role           TEXT NOT NULL,   -- 'OWNER' | 'STAFF'
            status         TEXT NOT NULL,   -- 'PENDING' | 'ACTIVE' | 'SUSPENDED'
            member_slug    TEXT,
            created_at     TEXT NOT NULL    -- ISO-8601 UTC
        );
    )");
    exec("CREATE INDEX IF NOT EXISTS idx_users_email  ON users (email);");
    exec("CREATE INDEX IF NOT EXISTS idx_users_status ON users (status);");

    // 2. members table
    exec(R"(
        CREATE TABLE IF NOT EXISTS members (
            slug              TEXT PRIMARY KEY,
            display_name      TEXT NOT NULL,
            organization_role TEXT NOT NULL,  -- 'OWNER' | 'STAFF'
            specialty         TEXT NOT NULL,  -- 'VTUBER' | 'VOICE_ACTOR' | 'ARTIST' | 'COOP'
            tiktok_url        TEXT,
            bio               TEXT,
            avatar_key        TEXT,
            cut_in_eyes_key   TEXT,
            theme_accent_hex  TEXT,
            display_order     INTEGER NOT NULL DEFAULT 0
        );
    )");

    // 3. commissions table
    exec(R"(
        CREATE TABLE IF NOT EXISTS commissions (
            commission_id        TEXT PRIMARY KEY,
            member_slug          TEXT NOT NULL,
            category             TEXT NOT NULL,     -- 'VOICE_ACTING' | 'ART'
            is_open              INTEGER NOT NULL DEFAULT 0,  -- boolean 0/1
            description          TEXT,
            showcase_tiktok_urls TEXT NOT NULL DEFAULT '[]', -- JSON array
            updated_at           TEXT NOT NULL,
            FOREIGN KEY (member_slug) REFERENCES members (slug)
        );
    )");
    exec("CREATE INDEX IF NOT EXISTS idx_commissions_member ON commissions (member_slug);");

    // 4. artworks table
    exec(R"(
        CREATE TABLE IF NOT EXISTS artworks (
            artwork_id        TEXT PRIMARY KEY,
            category          TEXT NOT NULL,   -- 'MODEL_REF' | 'FAN_ART'
            title             TEXT,
            artist_name       TEXT,
            artist_social_url TEXT,
            storage_key       TEXT,
            status            TEXT NOT NULL,   -- 'PENDING' | 'APPROVED' | 'REJECTED'
            is_featured       INTEGER NOT NULL DEFAULT 0,  -- boolean 0/1
            created_at        TEXT NOT NULL
        );
    )");
    exec("CREATE INDEX IF NOT EXISTS idx_artworks_status ON artworks (status);");

    // 5. site_settings table (singleton)
    exec(R"(
        CREATE TABLE IF NOT EXISTS site_settings (
            setting_id           TEXT PRIMARY KEY,  -- fixed 'GLOBAL'
            live_status          TEXT NOT NULL,     -- 'OFFLINE' | 'LIVE' | 'COOP_OPEN'
            featured_tiktok_urls TEXT NOT NULL DEFAULT '[]', -- JSON array
            announcement_banner  TEXT,
            updated_at           TEXT NOT NULL
        );
    )");
}

sqlite3_stmt *SqliteDb::prepare(const std::string &sql) const {
    sqlite3_stmt *stmt = nullptr;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        std::string err = sqlite3_errmsg(db_);
        if (stmt) sqlite3_finalize(stmt);
        throw std::runtime_error("SQLite prepare failed: " + err + " (SQL: " + sql + ")");
    }
    return stmt;
}

// Bind helpers
void SqliteDb::bindParam(sqlite3_stmt *stmt, int &idx, const std::string &v) {
    sqlite3_bind_text(stmt, idx, v.c_str(), -1, SQLITE_TRANSIENT);
    ++idx;
}

void SqliteDb::bindParam(sqlite3_stmt *stmt, int &idx, const char *v) {
    sqlite3_bind_text(stmt, idx, v, -1, SQLITE_TRANSIENT);
    ++idx;
}

void SqliteDb::bindParam(sqlite3_stmt *stmt, int &idx, int v) {
    sqlite3_bind_int(stmt, idx, v);
    ++idx;
}

void SqliteDb::bindParam(sqlite3_stmt *stmt, int &idx, int64_t v) {
    sqlite3_bind_int64(stmt, idx, v);
    ++idx;
}

void SqliteDb::bindParam(sqlite3_stmt *stmt, int &idx, double v) {
    sqlite3_bind_double(stmt, idx, v);
    ++idx;
}

void SqliteDb::bindParam(sqlite3_stmt *stmt, int &idx, bool v) {
    sqlite3_bind_int(stmt, idx, v ? 1 : 0);
    ++idx;
}

}  // namespace datasource