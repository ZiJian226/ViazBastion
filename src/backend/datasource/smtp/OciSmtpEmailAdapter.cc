#include "datasource/smtp/OciSmtpEmailAdapter.h"

namespace datasource {

void OciSmtpEmailAdapter::sendAccountStatusEmail(const std::string &toEmail,
                                                 const std::string &status) {
    (void)toEmail;
    (void)status;  // not implemented
}

}  // namespace datasource