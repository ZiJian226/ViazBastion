#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "domain/ports/IObjectStorageGateway.h"

namespace datasource {

// Oracle Object Storage (S3-compatible) adapter.
// Implements presigned PUT + read-URL strategy for a private bucket.
// All configuration from environment variables (SPEC.md §3).
class OracleS3StorageAdapter : public domain::IObjectStorageGateway {
public:
    OracleS3StorageAdapter();
    ~OracleS3StorageAdapter() override = default;

    void putObject(const std::string &key,
                   const std::vector<std::uint8_t> &bytes,
                   const std::string &mimeType) override;
    void deleteObject(const std::string &key) override;
    std::string buildPublicUrl(const std::string &key) override;

    std::string generatePresignedPutUrl(
        const std::string &key,
        const std::string &mimeType,
        int ttlSeconds = 300) override;
    std::string generatePresignedReadUrl(
        const std::string &key,
        int ttlSeconds = 3600) override;

private:
    bool initFromEnv();

    std::string endpoint_;
    std::string namespace_;
    std::string bucket_;
    std::string accessKeyId_;
    std::string secretAccessKey_;
    std::string region_;
    bool configured_ = false;
};

}  // namespace datasource