#pragma once

#include <string>

namespace domain {

// SPEC.md §6: artworks.category = "MODEL_REF" | "FAN_ART"
// SPEC.md §6: artworks.status  = "PENDING" | "APPROVED" | "REJECTED"
enum class ArtworkCategory { MODEL_REF, FAN_ART };
enum class ArtworkStatus { PENDING, APPROVED, REJECTED };

struct Artwork {
    std::string artworkId;
    ArtworkCategory category = ArtworkCategory::FAN_ART;
    std::string title;
    std::string artistName;
    std::string artistSocialUrl;
    std::string storageKey;
    ArtworkStatus status = ArtworkStatus::PENDING;
    bool isFeatured = false;
    std::string createdAt;
};

}  // namespace domain