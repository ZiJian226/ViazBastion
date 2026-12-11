#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "domain/ports/IObjectStorageGateway.h"

namespace datasource {

// Stub implementation of domain::IObjectStorageGateway backed by Oracle
// Object Storage (S3-compatible) (not implemented: returns empty / no-op).
class OracleS3StorageAdapter : public domain::IObjectStorageGateway {
public:
    void putObject(const std::string &key,
                   const std::vector<std::uint8_t> &bytes,
                   const std::string &mimeType) override;
    void deleteObject(const std::string &key) override;
    std::string buildPublicUrl(const std::string &key) override;
};

}  // namespace datasource