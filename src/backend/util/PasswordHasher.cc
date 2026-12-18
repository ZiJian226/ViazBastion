#include "util/PasswordHasher.h"

#include <openssl/evp.h>
#include <openssl/rand.h>
#include <sstream>
#include <cstring>
#include <ctime>

namespace util {

namespace {

std::string hexEncode(const unsigned char *data, size_t len) {
    static const char *hex = "0123456789abcdef";
    std::string out;
    out.reserve(len * 2);
    for (size_t i = 0; i < len; ++i) {
        out += hex[(data[i] >> 4) & 0xF];
        out += hex[data[i] & 0xF];
    }
    return out;
}

std::string hexDecode(const std::string &s, std::string &out) {
    out.clear();
    out.reserve(s.size() / 2);
    for (size_t i = 0; i + 1 < s.size(); i += 2) {
        char hi = s[i], lo = s[i + 1];
        auto hd = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            return -1;
        };
        int a = hd(hi), b = hd(lo);
        if (a < 0 || b < 0) return "invalid hex";
        out += static_cast<char>((a << 4) | b);
    }
    return {};
}

}  // namespace

std::string PasswordHasher::generateRandomSalt(size_t len) {
    std::string salt(len, '\0');
    if (RAND_bytes(reinterpret_cast<unsigned char *>(&salt[0]),
                   static_cast<int>(len)) != 1) {
        // Fallback: time-based salt (should not happen on a proper OS)
        salt.clear();
        salt.resize(len);
        uint64_t now = static_cast<uint64_t>(std::time(nullptr)) * 1000000ULL;
        for (size_t i = 0; i < len; ++i) {
            salt[i] = static_cast<char>((now >> (i * 8)) & 0xFF);
        }
    }
    return salt;
}

std::string PasswordHasher::hash(const std::string &password) {
    std::string salt = generateRandomSalt(kSaltLen);
    unsigned char key[kHashLen];
    if (PKCS5_PBKDF2_HMAC(password.data(), static_cast<int>(password.size()),
                          reinterpret_cast<const unsigned char *>(salt.data()),
                          static_cast<int>(salt.size()),
                          kIterations, EVP_sha256(), kHashLen, key) != 1) {
        return "";  // should not happen
    }
    std::string hashHex = hexEncode(key, kHashLen);
    std::string saltHex = hexEncode(
        reinterpret_cast<const unsigned char *>(salt.data()), salt.size());

    std::ostringstream enc;
    enc << "$pbkdf2$v=1$i=" << kIterations << "$" << saltHex << "$" << hashHex;
    return enc.str();
}

bool PasswordHasher::verify(const std::string &password,
                            const std::string &encodedHash) {
    // Parse: $pbkdf2$v=1$i=ITER$salt$hash
    // NOTE: the prefix "$pbkdf2$" is 8 chars. Comparing/consuming 9 chars here
    // compared "$pbkdf2$v" against "$pbkdf2$" (never equal) and started parsing
    // one char late, so every verify() returned false and ALL password logins
    // were rejected even with correct credentials.
    static const std::string kPrefix = "$pbkdf2$";
    if (encodedHash.compare(0, kPrefix.size(), kPrefix) != 0)
        return false;

    size_t pos = kPrefix.size();
    auto nextSep = [&](size_t from) -> size_t {
        return encodedHash.find('$', from);
    };

    size_t vSep = nextSep(pos);
    if (vSep == std::string::npos) return false;
    std::string ver = encodedHash.substr(pos, vSep - pos);
    if (ver != "v=1") return false;

    size_t iSep = nextSep(vSep + 1);
    if (iSep == std::string::npos) return false;
    std::string iterStr = encodedHash.substr(vSep + 1, iSep - vSep - 1);
    if (iterStr.compare(0, 2, "i=") != 0) return false;
    int iterations = std::stoi(iterStr.substr(2));

    size_t sSep = nextSep(iSep + 1);
    if (sSep == std::string::npos) return false;
    std::string saltHex = encodedHash.substr(iSep + 1, sSep - iSep - 1);

    std::string hashHex = encodedHash.substr(sSep + 1);

    std::string saltBytes;
    if (hexDecode(saltHex, saltBytes) != "") return false;

    unsigned char key[kHashLen];
    if (PKCS5_PBKDF2_HMAC(password.data(), static_cast<int>(password.size()),
                          reinterpret_cast<const unsigned char *>(saltBytes.data()),
                          static_cast<int>(saltBytes.size()),
                          iterations, EVP_sha256(), kHashLen, key) != 1) {
        return false;
    }

    std::string computedHash = hexEncode(key, kHashLen);

    // Constant-time comparison
    if (computedHash.size() != hashHex.size()) return false;
    int result = 0;
    for (size_t i = 0; i < computedHash.size(); ++i)
        result |= computedHash[i] ^ hashHex[i];
    return result == 0;
}

}  // namespace util