#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace domain {

class IObjectStorageGateway {
public:
    virtual ~IObjectStorageGateway() = default;

    // Upload object bytes directly (backend-to-S3).
    virtual void putObject(const std::string &key,
                           const std::vector<std::uint8_t> &bytes,
                           const std::string &mimeType) = 0;
    virtual void deleteObject(const std::string &key) = 0;

    // Build a presigned read URL for a private-bucket object.
    virtual std::string buildPublicUrl(const std::string &key) = 0;

    // --- Presigned URL strategy (private bucket + presign) ----------------

    // Generate a presigned PUT URL so the client can upload directly to S3.
    // ttlSeconds defaults to 5 minutes.
    virtual std::string generatePresignedPutUrl(
        const std::string &key,
        const std::string &mimeType,
        int ttlSeconds = 300) = 0;

    // Generate a presigned read (GET) URL for a private-bucket object.
    virtual std::string generatePresignedReadUrl(
        const std::string &key,
        int ttlSeconds = 3600) = 0;
};

}  // namespace domain