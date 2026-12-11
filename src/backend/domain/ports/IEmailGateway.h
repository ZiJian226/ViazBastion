#pragma once

#include <string>

namespace domain {

class IEmailGateway {
public:
    virtual ~IEmailGateway() = default;

    virtual void sendAccountStatusEmail(const std::string &toEmail,
                                        const std::string &status) = 0;
};

}  // namespace domain