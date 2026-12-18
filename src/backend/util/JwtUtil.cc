#include "util/JwtUtil.h"

#include <ctime>
#include <sstream>
#include <iomanip>
#include <openssl/hmac.h>
#include <openssl/evp.h>
#include <openssl/bio.h>
#include <openssl/buffer.h>

namespace util {

namespace {

std::string jsonEscape(const std::string &s) {
    std::string out;
    out.reserve(s.size() + 2);
    for (char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += c;
                }
        }
    }
    return out;
}

std::string hmacSha256Raw(const std::string &key, const std::string &data) {
    unsigned int len = 0;
    unsigned char md[EVP_MAX_MD_SIZE];
    HMAC(EVP_sha256(), key.data(), static_cast<int>(key.size()),
         reinterpret_cast<const unsigned char *>(data.data()), data.size(),
         md, &len);
    return std::string(reinterpret_cast<char *>(md), len);
}

const char *kB64Url = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

std::string b64UrlEncodeRaw(const unsigned char *data, size_t len) {
    std::string out;
    out.reserve(((len + 2) / 3) * 4);
    for (size_t i = 0; i < len; i += 3) {
        uint32_t block = 0;
        size_t rem = std::min<size_t>(3, len - i);
        for (size_t j = 0; j < rem; ++j) block = (block << 8) | data[i + j];
        block <<= (3 - rem) * 8;
        // Unpadded base64url emits rem+1 chars for the final block:
        // rem==3 -> 4, rem==2 -> 3, rem==1 -> 2. The previous condition
        // (j < 3 || rem == 3) wrongly emitted 3 chars when rem==1, appending a
        // bogus trailing char that corrupted the JWT payload (broke "exp"),
        // so verifyJwt rejected every freshly-issued token -> checkSession 401.
        const size_t emit = rem + 1;  // chars to output for this block
        for (size_t k = 0; k < emit; ++k) {
            int shift = (3 - static_cast<int>(k)) * 6;
            int idx = (block >> shift) & 0x3F;
            out += kB64Url[idx];
        }
    }
    return out;
}

std::optional<std::string> b64UrlDecodeRaw(const std::string &input) {
    std::string buf;
    buf.reserve(input.size());
    for (char c : input) {
        if (c == '-' || c == '_') buf += c;
        else if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                 (c >= '0' && c <= '9') || c == '+' || c == '/')
            buf += c;
        else return std::nullopt;
    }
    while (buf.size() % 4 != 0) buf += '=';

    BIO *b64 = BIO_new(BIO_f_base64());
    BIO *mem = BIO_new_mem_buf(buf.data(), static_cast<int>(buf.size()));
    mem = BIO_push(b64, mem);
    BIO_set_flags(mem, BIO_FLAGS_BASE64_NO_NL);
    std::string out;
    char inbuf[128];
    int n;
    while ((n = BIO_read(mem, inbuf, sizeof(inbuf))) > 0)
        out.append(inbuf, n);
    BIO_free_all(mem);
    return out;
}

}  // namespace
std::optional<JwtPayload> verifyJwt(const std::string &token,
                                          const std::string &secret,
                                          const std::string &issuer) {
    size_t dot1 = token.find('.');
    size_t dot2 = token.rfind('.');
    if (dot1 == std::string::npos || dot2 == std::string::npos || dot1 == dot2)
        return std::nullopt;

    std::string headerB64 = token.substr(0, dot1);
    std::string payloadB64 = token.substr(dot1 + 1, dot2 - dot1 - 1);
    std::string sigB64 = token.substr(dot2 + 1);

    std::string signingInput = headerB64 + "." + payloadB64;
    std::string expectedSig = hmacSha256Raw(secret, signingInput);
    std::string expectedSigB64 = base64UrlEncode(
        reinterpret_cast<const unsigned char *>(expectedSig.data()), expectedSig.size());

    if (sigB64 != expectedSigB64)
        return std::nullopt;

    auto payloadJson = base64UrlDecode(payloadB64);
    if (!payloadJson.has_value())
        return std::nullopt;

    const std::string &pj = *payloadJson;
    JwtPayload payload;

    auto extractStr = [&](const std::string &key) -> std::string {
        std::string search = "\"" + key + "\"";
        size_t pos = pj.find(search);
        if (pos == std::string::npos) return "";
        size_t colon = pj.find(':', pos + search.size());
        if (colon == std::string::npos) return "";
        size_t valStart = pj.find('"', colon + 1);
        if (valStart == std::string::npos) return "";
        size_t valEnd = pj.find('"', valStart + 1);
        if (valEnd == std::string::npos) return "";
        return pj.substr(valStart + 1, valEnd - valStart - 1);
    };

    auto extractInt = [&](const std::string &key) -> int64_t {
        std::string search = "\"" + key + "\"";
        size_t pos = pj.find(search);
        if (pos == std::string::npos) return 0;
        size_t colon = pj.find(':', pos + search.size());
        if (colon == std::string::npos) return 0;
        size_t valStart = colon + 1;
        while (valStart < pj.size() && (pj[valStart] == ' ' || pj[valStart] == '\t'))
            ++valStart;
        size_t valEnd = valStart;
        while (valEnd < pj.size() && pj[valEnd] >= '0' && pj[valEnd] <= '9')
            ++valEnd;
        if (valEnd == valStart) return 0;
        return std::stoll(pj.substr(valStart, valEnd - valStart));
    };

    payload.sub = extractStr("sub");
    payload.role = extractStr("role");
    payload.status = extractStr("status");
    payload.email = extractStr("email");
    payload.iss = extractStr("iss");
    payload.iat = extractInt("iat");
    payload.exp = extractInt("exp");

    if (payload.iss != issuer)
        return std::nullopt;

    const int64_t now = static_cast<int64_t>(std::time(nullptr));
    if (payload.exp <= 0 || payload.exp <= now)
        return std::nullopt;

    return payload;
}

std::optional<std::string> extractToken(const std::string &cookieHeader,
                                              const std::string &authHeader) {
    if (!authHeader.empty() && authHeader.size() > 7 &&
        authHeader.compare(0, 7, "Bearer ") == 0) {
        return authHeader.substr(7);
    }

    if (!cookieHeader.empty()) {
        std::string search = "vb_session=";
        size_t pos = cookieHeader.find(search);
        if (pos != std::string::npos) {
            size_t valStart = pos + search.size();
            size_t valEnd = cookieHeader.find(';', valStart);
            if (valEnd == std::string::npos)
                valEnd = cookieHeader.size();
            return cookieHeader.substr(valStart, valEnd - valStart);
        }
    }

    return std::nullopt;
}

std::string base64UrlEncode(const std::string &data) {
    return b64UrlEncodeRaw(reinterpret_cast<const unsigned char *>(data.data()), data.size());
}

std::string base64UrlEncode(const unsigned char *data, size_t len) {
    return b64UrlEncodeRaw(data, len);
}

std::optional<std::string> base64UrlDecode(const std::string &input) {
    return b64UrlDecodeRaw(input);
}

std::string signJwt(const std::string &secret,
                          const std::string &issuer,
                          int64_t ttlSeconds,
                          const std::string &userId,
                          const std::string &role,
                          const std::string &status,
                          const std::string &email) {
    const int64_t now = static_cast<int64_t>(std::time(nullptr));

    std::string header = R"({"alg":"HS256","typ":"JWT"})";
    std::string headerB64 = base64UrlEncode(header);

    std::ostringstream payload;
    payload << "{";
    payload << "\"sub\":\"" << jsonEscape(userId) << "\",";
    payload << "\"role\":\"" << jsonEscape(role) << "\",";
    payload << "\"status\":\"" << jsonEscape(status) << "\",";
    payload << "\"email\":\"" << jsonEscape(email) << "\",";
    payload << "\"iss\":\"" << jsonEscape(issuer) << "\",";
    payload << "\"iat\":" << now << ",";
    payload << "\"exp\":" << (now + ttlSeconds);
    payload << "}";
    std::string payloadB64 = base64UrlEncode(payload.str());

    std::string signingInput = headerB64 + "." + payloadB64;
    std::string sig = hmacSha256Raw(secret, signingInput);
    std::string sigB64 = base64UrlEncode(
        reinterpret_cast<const unsigned char *>(sig.data()), sig.size());

    return signingInput + "." + sigB64;
}

}  // namespace util
