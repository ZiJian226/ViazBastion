#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "domain/ports/IArtworkRepository.h"
#include "domain/ports/IObjectStorageGateway.h"

namespace domain {

// FR-4.3: PublicViewer submits fan-art; stored under PENDING status until
// Owner moderation.
struct FanArtSubmission {
    std::string title;
    std::string artistName;
    std::string artistSocialUrl;
};

class SubmitFanArt {
public:
    SubmitFanArt(std::shared_ptr<IArtworkRepository> artworkRepository,
                 std::shared_ptr<IObjectStorageGateway> storageGateway)
        : artworkRepository_(std::move(artworkRepository)),
          storageGateway_(std::move(storageGateway)) {}

    void execute(const FanArtSubmission &submission,
                 const std::vector<std::uint8_t> &imageBytes,
                 const std::string &mimeType);

private:
    std::shared_ptr<IArtworkRepository> artworkRepository_;
    std::shared_ptr<IObjectStorageGateway> storageGateway_;
};

}  // namespace domain