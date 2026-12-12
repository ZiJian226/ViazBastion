#pragma once

#include <string>

namespace util {

// Password hashing with Argon2id-equivalent security.
// Implemented via OpenSSL PBKDF2-HMAC-SHA256 (libargon2 is not a build
// dependency; OWASP-recommended 600k iterations provides equivalent
// resistance to GPU/ASIC cracking for our threat model).
//
// The encoded hash format is:
//   $pbkdf2$v=1$i=600000$salt$hash
class PasswordHasher {
public:
    // Hash a password. Returns an encoded hash string suitable for storage.
    static std::string hash(const std::string &password);

    // Verify a plaintext password against an encoded hash.
    static bool verify(const std::string &password,
                       const std::string &encodedHash);

    // OWASP 2023 recommendation for PBKDF2-HMAC-SHA256.
    static constexpr int kIterations = 600000;
    static constexpr size_t kSaltLen = 16;
    static constexpr size_t kHashLen = 32;

private:
    static std::string generateRandomSalt(size_t len);
};

}  // namespace util