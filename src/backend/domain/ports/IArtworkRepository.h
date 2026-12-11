#pragma once

#include <memory>
#include <string>
#include <vector>

#include "domain/entities/Artwork.h"

namespace domain {

class IArtworkRepository {
public:
    virtual ~IArtworkRepository() = default;

    virtual std::vector<std::shared_ptr<Artwork>> findByStatus(
        ArtworkStatus status) = 0;
    virtual void insert(const Artwork &artwork) = 0;
    virtual void updateModeration(const std::string &artworkId,
                                  ArtworkStatus status,
                                  bool isFeatured) = 0;
};

}  // namespace domain