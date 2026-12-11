#pragma once

#include <memory>
#include <string>
#include <vector>

#include "domain/entities/Artwork.h"
#include "domain/ports/IArtworkRepository.h"

namespace datasource {

// Stub implementation of domain::IArtworkRepository backed by Oracle Cloud
// NoSQL (not implemented: returns empty / no-op).
class OracleNoSqlArtworkRepository : public domain::IArtworkRepository {
public:
    std::vector<std::shared_ptr<domain::Artwork>> findByStatus(
        domain::ArtworkStatus status) override;
    void insert(const domain::Artwork &artwork) override;
    void updateModeration(const std::string &artworkId,
                          domain::ArtworkStatus status,
                          bool isFeatured) override;
};

}  // namespace datasource