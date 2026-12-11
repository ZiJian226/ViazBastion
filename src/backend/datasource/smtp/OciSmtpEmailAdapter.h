#pragma once

#include <string>

#include "domain/ports/IEmailGateway.h"

namespace datasource {

// Stub implementation of domain::IEmailGateway backed by OCI SMTP
// (not implemented: no-op).
class OciSmtpEmailAdapter : public domain::IEmailGateway {
public:
    OciSmtpEmailAdapter();
    ~OciSmtpEmailAdapter() override;

    void sendAccountStatusEmail(const std::string &toEmail,
                                const std::string &status) override;

private:
    std::string host_;
    int port_ = 587;
    std::string user_;
    std::string password_;
    std::string from_;

    std::string base64Encode(const std::string &input);
};

}  // namespace datasource