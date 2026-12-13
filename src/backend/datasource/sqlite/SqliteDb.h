#pragma once

#include <memory>
#include <string>
#include <sqlite3.h>

namespace datasource {

// Thin RAII wrapper around a single SQLite database connection.
// Opens DATABASE_PATH, enables PRAGMA foreign_keys=ON and journal_mode=WAL,
// and provides helper methods for running DDL and preparing statements.
class SqliteDb {
public:
    explicit SqliteDb(const std::string &dbPath);
    ~SqliteDb();

    // Non-copyable, movable
    SqliteDb(const SqliteDb &) = delete;
    SqliteDb &operator=(const SqliteDb &) = delete;
    SqliteDb(SqliteDb &&) noexcept = default;
    SqliteDb &operator=(SqliteDb &&) noexcept = default;

    // Returns true if the connection is open and valid.
    bool isOpen() const noexcept { return db_ != nullptr; }

    // Executes a DDL/DML statement (no bindings). Throws std::runtime_error on error.
    void exec(const std::string &sql) const;

    // Runs the full schema DDL from ARCHITECTURE.md §3.
    // Uses CREATE TABLE IF NOT EXISTS / CREATE INDEX IF NOT EXISTS so it's idempotent.
    void runSchema() const;

    // Prepares a parameterized statement. The caller owns the returned stmt
    // and must call sqlite3_finalize() when done.
    // Throws std::runtime_error on prepare failure.
    sqlite3_stmt *prepare(const std::string &sql) const;

    // Convenience: prepare, bind parameters from a tuple, step once, finalize.
    // Returns true if a row was returned (SQLITE_ROW), false if SQLITE_DONE.
    template <typename... Args>
    bool execute(const std::string &sql, Args... args) const {
        sqlite3_stmt *stmt = prepare(sql);
        int idx = 1;
        (bindParam(stmt, idx++, args), ...);
        int rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        if (rc == SQLITE_DONE) return false;
        if (rc == SQLITE_ROW) return true;
        throw std::runtime_error("SQLite execute failed: " + std::string(sqlite3_errmsg(db_)));
    }

    // Convenience: prepare, bind, step into a callback for each row, finalize.
    template <typename... Args, typename Callback>
    void query(const std::string &sql, Callback &&callback, Args... args) const {
        sqlite3_stmt *stmt = prepare(sql);
        int idx = 1;
        (bindParam(stmt, idx++, args), ...);
        while (true) {
            int rc = sqlite3_step(stmt);
            if (rc == SQLITE_ROW) {
                callback(stmt);
            } else if (rc == SQLITE_DONE) {
                break;
            } else {
                sqlite3_finalize(stmt);
                throw std::runtime_error("SQLite query failed: " + std::string(sqlite3_errmsg(db_)));
            }
        }
        sqlite3_finalize(stmt);
    }

    // Get the raw sqlite3 pointer for advanced use.
    sqlite3 *raw() const noexcept { return db_; }

private:
    sqlite3 *db_ = nullptr;

    // Bind helpers (overloaded for different types)
    static void bindParam(sqlite3_stmt *stmt, int &idx, const std::string &v);
    static void bindParam(sqlite3_stmt *stmt, int &idx, const char *v);
    static void bindParam(sqlite3_stmt *stmt, int &idx, int v);
    static void bindParam(sqlite3_stmt *stmt, int &idx, int64_t v);
    static void bindParam(sqlite3_stmt *stmt, int &idx, double v);
    static void bindParam(sqlite3_stmt *stmt, int &idx, bool v);
};

}  // namespace datasource