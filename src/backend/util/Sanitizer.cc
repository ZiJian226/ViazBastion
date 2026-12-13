#include "util/Sanitizer.h"

#include <cctype>

namespace util {

std::string sanitizeText(std::string_view input) {
    std::string out;
    out.reserve(input.size());
    bool inTag = false;
    for (char c : input) {
        if (!inTag) {
            if (c == '<') {
                inTag = true;
            } else {
                switch (c) {
                    case '&': out += "&amp;"; break;
                    case '<': out += "&lt;"; break;
                    case '>': out += "&gt;"; break;
                    case '"': out += "&#34;"; break;
                    case '\'': out += "&#39;"; break;
                    default: out += c; break;
                }
            }
        } else {
            if (c == '>') {
                inTag = false;
            }
            // Strip everything inside HTML tags
        }
    }
    // Collapse excessive whitespace
    std::string result;
    result.reserve(out.size());
    bool prevSpace = true;  // trim leading
    for (char c : out) {
        if (std::isspace(static_cast<unsigned char>(c))) {
            if (!prevSpace) {
                result += ' ';
                prevSpace = true;
            }
        } else {
            result += c;
            prevSpace = false;
        }
    }
    // Trim trailing space
    if (!result.empty() && result.back() == ' ')
        result.pop_back();
    return result;
}

bool isValidTikTokUrl(std::string_view url) {
    // Full-string match against the allowlist regex:
    // ^https://(?:www\.)?tiktok\.com/@[A-Za-z0-9._-]+(?:/video/[0-9]+)?/?(?:\?[A-Za-z0-9._~%&=+-]*)?$
    // Manual parser (no <regex> dependency, avoids ReDoS).

    const std::string u(url);

    // Must start with https://
    const std::string prefix = "https://";
    if (u.compare(0, prefix.size(), prefix) != 0)
        return false;
    size_t pos = prefix.size();

    // Optional "www."
    if (u.compare(pos, 4, "www.") == 0)
        pos += 4;

    // Host: tiktok.com
    const std::string host = "tiktok.com";
    if (u.compare(pos, host.size(), host) != 0)
        return false;
    pos += host.size();

    // Must be followed by / or end (but we need /@path so / is required)
    if (pos >= u.size() || u[pos] != '/')
        return false;
    ++pos;

    // Must be @username
    if (pos >= u.size() || u[pos] != '@')
        return false;
    ++pos;

    // Username: [A-Za-z0-9._-]+
    size_t userStart = pos;
    while (pos < u.size()) {
        char c = u[pos];
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-') {
            ++pos;
        } else {
            break;
        }
    }
    if (pos == userStart)  // empty username
        return false;

    // Optional: /video/<digits>
    if (pos < u.size() && u[pos] == '/') {
        ++pos;
        const std::string video = "video";
        if (u.compare(pos, video.size(), video) == 0) {
            pos += video.size();
            if (pos < u.size() && u[pos] == '/')
                ++pos;
            size_t vidStart = pos;
            while (pos < u.size() && u[pos] >= '0' && u[pos] <= '9')
                ++pos;
            if (pos == vidStart)  // no digits
                return false;
        }
    }

    // Optional trailing /
    if (pos < u.size() && u[pos] == '/')
        ++pos;

    // Optional query string
    if (pos < u.size() && u[pos] == '?') {
        ++pos;
        // Query: [A-Za-z0-9._~%&=+-]* (each param separated by &)
        while (pos < u.size()) {
            char c = u[pos];
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '~' ||
                c == '%' || c == '&' || c == '=' || c == '+' || c == '-') {
                ++pos;
            } else {
                return false;  // invalid character in query
            }
        }
    }

    // Must consume the entire string
    return pos == u.size();
}

std::string validateImageMagicBytes(const unsigned char *data, size_t len) {
    // Require at least 12 bytes so every signature check below is in-bounds.
    if (len < 12)
        return "";

    // JPEG: FF D8 FF
    if (data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF)
        return "image/jpeg";

    // PNG: 89 50 4E 47 0D 0A 1A 0A
    if (data[0] == 0x89 && data[1] == 0x50 && data[2] == 0x4E &&
        data[3] == 0x47 && data[4] == 0x0D && data[5] == 0x0A &&
        data[6] == 0x1A && data[7] == 0x0A)
        return "image/png";

    // WebP: RIFF....WEBP
    if (data[0] == 0x52 && data[1] == 0x49 && data[2] == 0x46 &&
        data[3] == 0x46 && data[8] == 0x57 && data[9] == 0x45 &&
        data[10] == 0x42 && data[11] == 0x50)
        return "image/webp";

    // GIF: GIF87a or GIF89a
    if (data[0] == 0x47 && data[1] == 0x49 && data[2] == 0x46 &&
        data[3] == 0x38 && data[5] == 0x61 &&
        (data[4] == 0x37 || data[4] == 0x39))
        return "image/gif";

    return "";
}

}  // namespace util