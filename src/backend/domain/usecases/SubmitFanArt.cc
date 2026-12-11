#include "domain/entities/Artwork.h"
#include "domain/usecases/SubmitFanArt.h"

namespace domain {

void SubmitFanArt::execute(const FanArtSubmission &submission,
                           const std::vector<std::uint8_t> &imageBytes,
                           const std::string &mimeType) {
    (void)submission;
    (void)imageBytes;
    (void)mimeType;

    // TODO(AGENTS.md security): Before any presigned upload URL is generated
    // via storageGateway_, validate:
    //   1. actual file signature/magic bytes (JPEG, PNG, WebP, GIF) from
    //      imageBytes -- never trust the client-supplied Content-Type or
    //      file extension alone;
    //   2. explicit maximum file size;
    //   3. artistSocialUrl (and any featured TikTok link) parsed with a URL
    //      parser and fully matching
    //      ^https://(?:www\.)?tiktok\.com/@[A-Za-z0-9._-]+(?:/video/[0-9]+)?/?(?:\?[A-Za-z0-9._~%&=+-]*)?$
    //      ; reject every other scheme, host, port, userinfo, and redirect.

    Artwork artwork;
    artwork.title = submission.title;
    artwork.artistName = submission.artistName;
    artwork.artistSocialUrl = submission.artistSocialUrl;
    artwork.category = ArtworkCategory::FAN_ART;
    artwork.status = ArtworkStatus::PENDING;
    artworkRepository_->insert(artwork);
}

}  // namespace domain