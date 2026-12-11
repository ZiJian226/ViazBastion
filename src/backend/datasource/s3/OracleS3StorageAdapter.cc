#include "datasource/s3/OracleS3StorageAdapter.h"

namespace datasource {

void OracleS3StorageAdapter::putObject(
    const std::string &key,
    const std::vector<std::uint8_t> &bytes,
    const std::string &mimeType) {
    (void)key;
    (void)bytes;
    (void)mimeType;  // not implemented
}

void OracleS3StorageAdapter::deleteObject(const std::string &key) {
    (void)key;  // not implemented
}

std::string OracleS3StorageAdapter::buildPublicUrl(const std::string &key) {
    (void)key;
    return "";  // not implemented
}

}  // namespace datasource