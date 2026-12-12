#pragma once

#include <memory>
#include <string>
#include <vector>

#include "domain/entities/Artwork.h"
#include "domain/ports/IArtworkRepository.h"

#include "datasource/nosql/OciNoSqlClient.h"

namespace datasource {

class OracleNoSqlArtworkRepository : public domain::IArtworkRepository {
public:
    OracleNoSqlArtworkRepository();
    ~OracleNoSqlArtworkRepository() override = default;

    std::vector<std::shared_ptr<domain::Artwork>> findByStatus(
        domain::ArtworkStatus status) override;
    void insert(const domain::Artwork &artwork) override;
    void updateModeration(const std::string &artworkId,
                          domain::ArtworkStatus status,
                          bool isFeatured) override;

private:
    std::shared_ptr<OciNoSqlClient> client_;
    std::string tableName_ = "artworks";

    std::shared_ptr<domain::Artwork> rowToArtwork(const std::string &json);
    std::string artworkToJson(const domain::Artwork &artwork);
};

}  // namespace datasource