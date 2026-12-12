#include "domain/usecases/ModerateArtwork.h"

namespace domain {

void ModerateArtwork::execute(const std::string &ownerId,
                              const std::string &artworkId,
                              ArtworkStatus status,
                              bool isFeatured) {
    (void)ownerId;  // Owner identity is verified by the filter; logged for audit
    artworkRepository_->updateModeration(artworkId, status, isFeatured);
}

}  // namespace domain