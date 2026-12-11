#pragma once

#include <memory>
#include <string>

#include "domain/entities/Artwork.h"
#include "domain/ports/IArtworkRepository.h"

namespace domain {

// FR-2.1: Owner reviews, approves, features, or rejects fan-art submissions.
class ModerateArtwork {
public:
    explicit ModerateArtwork(std::shared_ptr<IArtworkRepository> artworkRepository)
        : artworkRepository_(std::move(artworkRepository)) {}

    void execute(const std::string &ownerId,
                 const std::string &artworkId,
                 ArtworkStatus status,
                 bool isFeatured);

private:
    std::shared_ptr<IArtworkRepository> artworkRepository_;
};

}  // namespace domain