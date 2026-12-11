#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace domain {

class IObjectStorageGateway {
public:
    virtual ~IObjectStorageGateway() = default;

    virtual void putObject(const std::string &key,
                           const std::vector<std::uint8_t> &bytes,
                           const std::string &mimeType) = 0;
    virtual void deleteObject(const std::string &key) = 0;
    virtual std::string buildPublicUrl(const std::string &key) = 0;
};

}  // namespace domain