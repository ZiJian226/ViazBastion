#pragma once

#include <string>

#include "domain/ports/IEmailGateway.h"

namespace datasource {

// Stub implementation of domain::IEmailGateway backed by OCI SMTP
// (not implemented: no-op).
class OciSmtpEmailAdapter : public domain::IEmailGateway {
public:
    void sendAccountStatusEmail(const std::string &toEmail,
                                const std::string &status) override;
};

}  // namespace datasource