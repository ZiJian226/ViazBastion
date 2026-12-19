#include "datasource/s3/OracleS3StorageAdapter.h"

#include <cstdlib>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <openssl/hmac.h>
#include <openssl/sha.h>

namespace datasource {

namespace {

std::string envOrDefault(const char *name, const char *fallback = "") {
    if (const char *v = std::getenv(name))
        return v;
    return fallback ? fallback : "";
}

std::string hexLower(const unsigned char *data, size_t len) {
    static const char *hex = "0123456789abcdef";
    std::string out;
    out.reserve(len * 2);
    for (size_t i = 0; i < len; ++i) {
        out += hex[(data[i] >> 4) & 0xF];
        out += hex[data[i] & 0xF];
    }
    return out;
}

std::string sha256Hex(const std::string &data) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_CTX ctx;
    SHA256_Init(&ctx);
    SHA256_Update(&ctx, data.data(), data.size());
    SHA256_Final(hash, &ctx);
    return hexLower(hash, SHA256_DIGEST_LENGTH);
}

std::string hmacSha256(const std::string &key, const std::string &data) {
    unsigned int len = 0;
    unsigned char md[EVP_MAX_MD_SIZE];
    HMAC(EVP_sha256(), key.data(), static_cast<int>(key.size()),
         reinterpret_cast<const unsigned char *>(data.data()), data.size(),
         md, &len);
    return std::string(reinterpret_cast<char *>(md), len);
}

std::string urlEncode(const std::string &s) {
    static const char *hex = "0123456789ABCDEF";
    std::string out;
    out.reserve(s.size());
    for (unsigned char c : s) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' ||
            c == '~') {
            out += c;
        } else {
            out += '%';
            out += hex[c >> 4];
            out += hex[c & 0xF];
        }
    }
    return out;
}

// Extract bare hostname from endpoint URL (e.g., "https://example.com" -> "example.com")
std::string extractHost(const std::string &endpoint) {
    std::string host = endpoint;
    size_t schemePos = host.find("://");
    if (schemePos != std::string::npos) {
        host = host.substr(schemePos + 3);
    }
    size_t pathPos = host.find('/');
    if (pathPos != std::string::npos) {
        host = host.substr(0, pathPos);
    }
    size_t portPos = host.find(':');
    if (portPos != std::string::npos) {
        host = host.substr(0, portPos);
    }
    return host;
}

// Encode path segments individually: split key by "/", urlEncode each segment, join with "/"
std::string encodePathSegments(const std::string &key) {
    if (key.empty()) return "";
    std::string result;
    size_t start = 0;
    while (true) {
        size_t slash = key.find('/', start);
        std::string segment = (slash == std::string::npos) ? key.substr(start) : key.substr(start, slash - start);
        result += urlEncode(segment);
        if (slash == std::string::npos) break;
        result += '/';
        start = slash + 1;
    }
    return result;
}

std::string iso8601Time(std::time_t t) {
    std::tm tm;
    gmtime_r(&t, &tm);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y%m%dT%H%M%SZ", &tm);
    return buf;
}

std::string iso8601Date(std::time_t t) {
    std::tm tm;
    gmtime_r(&t, &tm);
    char buf[16];
    std::strftime(buf, sizeof(buf), "%Y%m%d", &tm);
    return buf;
}

}  // namespace

OracleS3StorageAdapter::OracleS3StorageAdapter() {
    endpoint_ = envOrDefault("OBJECT_STORAGE_ENDPOINT");
    if (!endpoint_.empty() && endpoint_.back() == '/') {
        endpoint_.pop_back();
    }
    namespace_ = envOrDefault("OBJECT_STORAGE_NAMESPACE");
    bucket_ = envOrDefault("OBJECT_STORAGE_BUCKET", "viazbastion-media");
    accessKeyId_ = envOrDefault("OBJECT_STORAGE_ACCESS_KEY_ID");
    secretAccessKey_ = envOrDefault("OBJECT_STORAGE_SECRET_ACCESS_KEY");
    region_ = envOrDefault("OBJECT_STORAGE_REGION", "ap-singapore-1");
}

void OracleS3StorageAdapter::putObject(
    const std::string &key,
    const std::vector<std::uint8_t> &bytes,
    const std::string &mimeType) {
    (void)key;
    (void)bytes;
    (void)mimeType;
    // Direct backend-to-S3 upload. Not used in the presigned-URL flow;
    // clients upload directly using generatePresignedPutUrl().
}

void OracleS3StorageAdapter::deleteObject(const std::string &key) {
    (void)key;
    // Not implemented: direct delete requires SigV4 signed HTTP request.
}

std::string OracleS3StorageAdapter::buildPublicUrl(const std::string &key) {
    return generatePresignedReadUrl(key, 3600);
}

std::string OracleS3StorageAdapter::generatePresignedPutUrl(
    const std::string &key,
    const std::string &mimeType,
    int ttlSeconds) {
    (void)mimeType;
    std::time_t now = std::time(nullptr);
    std::string amzDate = iso8601Time(now);
    std::string dateStamp = iso8601Date(now);

    std::string host = extractHost(endpoint_);
    std::string canonicalUri = "/" + urlEncode(bucket_) + "/" + encodePathSegments(key);
    std::string canonicalQueryString =
        "X-Amz-Algorithm=AWS4-HMAC-SHA256&"
        "X-Amz-Credential=" + urlEncode(accessKeyId_ + "/" + dateStamp + "/" +
                                        region_ + "/s3/aws4_request") + "&"
        "X-Amz-Date=" + amzDate + "&"
        "X-Amz-Expires=" + std::to_string(ttlSeconds) + "&"
        "X-Amz-SignedHeaders=host";

    std::string canonicalHeaders = "host:" + host + "\n";
    std::string signedHeaders = "host";
    std::string hashedPayload = "UNSIGNED-PAYLOAD";

    std::string canonicalRequest =
        "PUT\n" + canonicalUri + "\n" + canonicalQueryString + "\n" +
        canonicalHeaders + "\n" + signedHeaders + "\n" + hashedPayload;

    std::string credentialScope = dateStamp + "/" + region_ + "/s3/aws4_request";
    std::string stringToSign = "AWS4-HMAC-SHA256\n" + amzDate + "\n" +
                               credentialScope + "\n" + sha256Hex(canonicalRequest);

    std::string kDate = hmacSha256("AWS4" + secretAccessKey_, dateStamp);
    std::string kRegion = hmacSha256(kDate, region_);
    std::string kService = hmacSha256(kRegion, "s3");
    std::string kSigning = hmacSha256(kService, "aws4_request");

    std::string sigBin = hmacSha256(kSigning, stringToSign);
    std::string signature = hexLower(reinterpret_cast<const unsigned char*>(sigBin.data()), sigBin.size());

    std::ostringstream url;
    url << endpoint_ << canonicalUri << "?" << canonicalQueryString
        << "&X-Amz-Signature=" << signature;
    return url.str();
}

std::string OracleS3StorageAdapter::generatePresignedReadUrl(
    const std::string &key,
    int ttlSeconds) {
    std::time_t now = std::time(nullptr);
    std::string amzDate = iso8601Time(now);
    std::string dateStamp = iso8601Date(now);

    std::string host = extractHost(endpoint_);
    std::string canonicalUri = "/" + urlEncode(bucket_) + "/" + encodePathSegments(key);
    std::string canonicalQueryString =
        "X-Amz-Algorithm=AWS4-HMAC-SHA256&"
        "X-Amz-Credential=" + urlEncode(accessKeyId_ + "/" + dateStamp + "/" +
                                        region_ + "/s3/aws4_request") + "&"
        "X-Amz-Date=" + amzDate + "&"
        "X-Amz-Expires=" + std::to_string(ttlSeconds) + "&"
        "X-Amz-SignedHeaders=host";

    std::string canonicalHeaders = "host:" + host + "\n";
    std::string signedHeaders = "host";
    std::string hashedPayload = "UNSIGNED-PAYLOAD";

    std::string canonicalRequest =
        "GET\n" + canonicalUri + "\n" + canonicalQueryString + "\n" +
        canonicalHeaders + "\n" + signedHeaders + "\n" + hashedPayload;

    std::string credentialScope = dateStamp + "/" + region_ + "/s3/aws4_request";
    std::string stringToSign = "AWS4-HMAC-SHA256\n" + amzDate + "\n" +
                               credentialScope + "\n" + sha256Hex(canonicalRequest);

    std::string kDate = hmacSha256("AWS4" + secretAccessKey_, dateStamp);
    std::string kRegion = hmacSha256(kDate, region_);
    std::string kService = hmacSha256(kRegion, "s3");
    std::string kSigning = hmacSha256(kService, "aws4_request");

    std::string sigBin = hmacSha256(kSigning, stringToSign);
    std::string signature = hexLower(reinterpret_cast<const unsigned char*>(sigBin.data()), sigBin.size());

    std::ostringstream url;
    url << endpoint_ << canonicalUri << "?" << canonicalQueryString
        << "&X-Amz-Signature=" << signature;
    return url.str();
}

}  // namespace datasource