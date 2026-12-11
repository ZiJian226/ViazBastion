#include "domain/usecases/ModerateArtwork.h"

namespace domain {

void ModerateArtwork::execute(const std::string &ownerId,
                              const std::string &artworkId,
                              ArtworkStatus status,
                              bool isFeatured) {
    (void)ownerId;
    (void)artworkId;
    (void)status;
    (void)isFeatured;
    // Not implemented: update artworks.status / is_featured.
}

}  // namespace domain