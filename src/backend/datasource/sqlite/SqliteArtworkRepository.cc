#include "datasource/sqlite/SqliteArtworkRepository.h"

#include <vector>

namespace datasource {

SqliteArtworkRepository::SqliteArtworkRepository(const std::string &dbPath)
    : db_(std::make_shared<SqliteDb>(dbPath)) {
    db_->runSchema();
}

std::vector<std::shared_ptr<domain::Artwork>>
SqliteArtworkRepository::findByStatus(domain::ArtworkStatus status) {
    std::vector<std::shared_ptr<domain::Artwork>> result;
    std::string statusStr;
    switch (status) {
        case domain::ArtworkStatus::APPROVED: statusStr = "APPROVED"; break;
        case domain::ArtworkStatus::REJECTED: statusStr = "REJECTED"; break;
        default: statusStr = "PENDING"; break;
    }
    db_->query("SELECT * FROM artworks WHERE status = ? ORDER BY created_at DESC",
               [&](sqlite3_stmt *stmt) {
                   result.push_back(rowToArtwork(stmt));
               },
               statusStr);
    return result;
}

void SqliteArtworkRepository::insert(const domain::Artwork &artwork) {
    db_->execute(
        "INSERT INTO artworks (artwork_id, category, title, artist_name, "
        "artist_social_url, storage_key, status, is_featured, created_at) "
        "VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)",
        artwork.artworkId,
        (artwork.category == domain::ArtworkCategory::MODEL_REF ? "MODEL_REF" : "FAN_ART"),
        artwork.title,
        artwork.artistName,
        artwork.artistSocialUrl,
        artwork.storageKey,
        (artwork.status == domain::ArtworkStatus::APPROVED ? "APPROVED" :
         artwork.status == domain::ArtworkStatus::REJECTED ? "REJECTED" : "PENDING"),
        artwork.isFeatured ? 1 : 0,
        artwork.createdAt);
}

void SqliteArtworkRepository::updateModeration(const std::string &artworkId,
                                               domain::ArtworkStatus status,
                                               bool isFeatured) {
    std::string statusStr;
    switch (status) {
        case domain::ArtworkStatus::APPROVED: statusStr = "APPROVED"; break;
        case domain::ArtworkStatus::REJECTED: statusStr = "REJECTED"; break;
        default: statusStr = "PENDING"; break;
    }
    db_->execute(
        "UPDATE artworks SET status = ?, is_featured = ? WHERE artwork_id = ?",
        statusStr,
        isFeatured ? 1 : 0,
        artworkId);
}

std::shared_ptr<domain::Artwork>
SqliteArtworkRepository::rowToArtwork(sqlite3_stmt *stmt) const {
    auto a = std::make_shared<domain::Artwork>();
    a->artworkId = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 0));

    std::string categoryStr = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 1));
    a->category = (categoryStr == "MODEL_REF")
        ? domain::ArtworkCategory::MODEL_REF : domain::ArtworkCategory::FAN_ART;

    a->title = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 2));
    a->artistName = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 3));
    a->artistSocialUrl = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 4));
    a->storageKey = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 5));

    std::string statusStr = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 6));
    if (statusStr == "APPROVED") a->status = domain::ArtworkStatus::APPROVED;
    else if (statusStr == "REJECTED") a->status = domain::ArtworkStatus::REJECTED;
    else a->status = domain::ArtworkStatus::PENDING;

    a->isFeatured = sqlite3_column_int(stmt, 7) != 0;
    a->createdAt = reinterpret_cast<const char *>(sqlite3_column_text(stmt, 8));
    return a;
}

}  // namespace datasource