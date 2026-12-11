#include "datasource/nosql/OracleNoSqlArtworkRepository.h"

namespace datasource {

std::vector<std::shared_ptr<domain::Artwork>>
OracleNoSqlArtworkRepository::findByStatus(domain::ArtworkStatus status) {
    (void)status;
    return {};  // not implemented
}

void OracleNoSqlArtworkRepository::insert(const domain::Artwork &artwork) {
    (void)artwork;  // not implemented
}

void OracleNoSqlArtworkRepository::updateModeration(
    const std::string &artworkId,
    domain::ArtworkStatus status,
    bool isFeatured) {
    (void)artworkId;
    (void)status;
    (void)isFeatured;  // not implemented
}

}  // namespace datasource