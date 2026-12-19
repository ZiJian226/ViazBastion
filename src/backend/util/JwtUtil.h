#pragma once

#include <string>
#include <unordered_map>
#include <optional>

namespace util {

// Payload claims carried in the ViazBastion session JWT.
// Note: The role field uses the stored database string values ("OWNER", "STAFF"),
// not the C++ enum names (AccountRole::OWNER, AccountRole::PERSONNEL).
struct JwtPayload {
    std::string sub;      // userId
    std::string role;     // "OWNER" | "STAFF" (stored DB string)
    std::string status;   // "PENDING" | "ACTIVE" | "SUSPENDED"
    std::string email;
    std::string iss;
    int64_t exp = 0;
    int64_t iat = 0;
    std::unordered_map<std::string, std::string> extra;
};

// Sign an HS256 JWT (RFC 7519) using OpenSSL HMAC-SHA256.
// Returns the compact JWS serialization (header.payload.signature).
std::string signJwt(const std::string &secret,
                    const std::string &issuer,
                    int64_t ttlSeconds,
                    const std::string &userId,
                    const std::string &role,
                    const std::string &status,
                    const std::string &email);

// Verify and decode an HS256 JWT.
// Returns std::nullopt if the token is malformed, signature-invalid, or expired.
std::optional<JwtPayload> verifyJwt(const std::string &token,
                                    const std::string &secret,
                                    const std::string &issuer);

// Extract a bearer JWT from the Cookie header (HttpOnly "vb_session" cookie)
// or the Authorization: Bearer header.
std::optional<std::string> extractToken(const std::string &cookieHeader,
                                        const std::string &authHeader);

// Base64url-encode (no padding) per RFC 7515 §C.
std::string base64UrlEncode(const std::string &data);
std::string base64UrlEncode(const unsigned char *data, size_t len);

// Base64url-decode. Returns std::nullopt on invalid input.
std::optional<std::string> base64UrlDecode(const std::string &input);

}  // namespace util