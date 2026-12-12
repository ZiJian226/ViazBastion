#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace util {

// Maximum fan-art upload size in bytes (5 MiB).
constexpr size_t kMaxFanArtSize = 5 * 1024 * 1024;

// --- Text sanitization -----------------------------------------------------

// Remove HTML tags and escape special characters from user-supplied text.
// Returns a safe plain-text string suitable for storage/display.
std::string sanitizeText(std::string_view input);

// --- TikTok URL allowlist (AGENTS.md security rule) -----------------------

// Require a full-string match against the allowlist regex:
//   ^https://(?:www\.)?tiktok\.com/@[A-Za-z0-9._-]+(?:/video/[0-9]+)?/?(?:\?[A-Za-z0-9._~%&=+-]*)?$
// Rejects every other scheme, host, port, userinfo, and redirect.
bool isValidTikTokUrl(std::string_view url);

// --- Image magic-byte validation (AGENTS.md security rule) ----------------

// Validate actual file signature/magic bytes from the first bytes of the file.
// Never trust client-supplied Content-Type or file extension.
// Returns the MIME type string ("image/jpeg", "image/png", "image/webp",
// "image/gif") or empty string if the signature is unrecognized.
std::string validateImageMagicBytes(const unsigned char *data, size_t len);

}  // namespace util