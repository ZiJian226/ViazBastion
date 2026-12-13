#pragma once

#include <memory>
#include <string>
#include <vector>

#include "domain/entities/Artwork.h"
#include "domain/ports/IArtworkRepository.h"
#include "datasource/sqlite/SqliteDb.h"

namespace datasource {

// SQLite implementation of domain::IArtworkRepository.
class SqliteArtworkRepository : public domain::IArtworkRepository {
public:
    explicit SqliteArtworkRepository(const std::string &dbPath);
    ~SqliteArtworkRepository() override = default;

    std::vector<std::shared_ptr<domain::Artwork>> findByStatus(
        domain::ArtworkStatus status) override;
    void insert(const domain::Artwork &artwork) override;
    void updateModeration(const std::string &artworkId,
                          domain::ArtworkStatus status,
                          bool isFeatured) override;

private:
    std::shared_ptr<SqliteDb> db_;

    std::shared_ptr<domain::Artwork> rowToArtwork(sqlite3_stmt *stmt) const;
};

}  // namespace datasource