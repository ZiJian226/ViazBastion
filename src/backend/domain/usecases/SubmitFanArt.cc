#include "domain/entities/Artwork.h"
#include "domain/usecases/SubmitFanArt.h"

#include <ctime>

#include "util/Sanitizer.h"

namespace domain {

void SubmitFanArt::execute(const FanArtSubmission &submission,
                           const std::vector<std::uint8_t> &imageBytes,
                           const std::string &mimeType) {
    (void)mimeType;

    // --- Gate 1: magic-byte validation (never trust client Content-Type) ---
    std::string actualMime =
        util::validateImageMagicBytes(imageBytes.data(), imageBytes.size());
    if (actualMime.empty()) {
        // Invalid or unrecognized image format — reject before any presigned URL.
        return;
    }

    // --- Gate 2: explicit maximum file size ---
    if (imageBytes.size() > util::kMaxFanArtSize) {
        return;
    }

    // --- Gate 3: TikTok URL allowlist for artistSocialUrl ---
    if (!submission.artistSocialUrl.empty() &&
        !util::isValidTikTokUrl(submission.artistSocialUrl)) {
        return;
    }

    // --- Sanitize all user-supplied text ---
    FanArtSubmission sanitized;
    sanitized.title = util::sanitizeText(submission.title);
    sanitized.artistName = util::sanitizeText(submission.artistName);
    sanitized.artistSocialUrl = util::sanitizeText(submission.artistSocialUrl);

    Artwork artwork;
    artwork.title = sanitized.title;
    artwork.artistName = sanitized.artistName;
    artwork.artistSocialUrl = sanitized.artistSocialUrl;
    artwork.category = ArtworkCategory::FAN_ART;
    artwork.status = ArtworkStatus::PENDING;
    artwork.createdAt = std::to_string(std::time(nullptr));
    artworkRepository_->insert(artwork);
}

}  // namespace domain
