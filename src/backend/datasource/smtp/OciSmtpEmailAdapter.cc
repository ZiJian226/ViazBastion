#include "datasource/smtp/OciSmtpEmailAdapter.h"

#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iostream>
#include <sstream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>

namespace datasource {

namespace {

std::string envOrDefault(const char *name, const char *fallback = "") {
    if (const char *v = std::getenv(name))
        return v;
    return fallback ? fallback : "";
}

int sendRawCommand(int sock, const std::string &cmd) {
    std::string msg = cmd + "\r\n";
    ssize_t sent = send(sock, msg.data(), msg.size(), 0);
    if (sent < 0) return -1;

    char buf[1024];
    ssize_t n = recv(sock, buf, sizeof(buf) - 1, 0);
    if (n <= 0) return -1;
    buf[n] = '\0';
    // SMTP response codes start with a digit; 2xx = success, 3xx = continue
    int code = std::atoi(buf);
    return code;
}

}  // namespace

OciSmtpEmailAdapter::OciSmtpEmailAdapter() {
    host_ = envOrDefault("SMTP_HOST", "smtp.email.ap-singapore-1.oci.oraclecloud.com");
    port_ = std::atoi(envOrDefault("SMTP_PORT", "587").c_str());
    user_ = envOrDefault("SMTP_USER");
    password_ = envOrDefault("SMTP_PASSWORD");
    from_ = envOrDefault("EMAIL_FROM");
}

OciSmtpEmailAdapter::~OciSmtpEmailAdapter() = default;

void OciSmtpEmailAdapter::sendAccountStatusEmail(const std::string &toEmail,
                                                  const std::string &status) {
    if (host_.empty() || user_.empty() || password_.empty() || from_.empty()) {
        std::cerr << "smtp: not configured, skipping email to " << toEmail
                  << " (status=" << status << ")" << std::endl;
        return;
    }

    struct addrinfo hints, *res;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    std::string portStr = std::to_string(port_);
    if (getaddrinfo(host_.c_str(), portStr.c_str(), &hints, &res) != 0) {
        std::cerr << "smtp: getaddrinfo failed for " << host_ << std::endl;
        return;
    }

    int sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sock < 0) {
        freeaddrinfo(res);
        return;
    }

    if (connect(sock, res->ai_addr, res->ai_addrlen) < 0) {
        close(sock);
        freeaddrinfo(res);
        return;
    }
    freeaddrinfo(res);

    // Read greeting
    char buf[1024];
    recv(sock, buf, sizeof(buf) - 1, 0);

    // EHLO
    sendRawCommand(sock, "EHLO viazbastion.local");

    // STARTTLS
    sendRawCommand(sock, "STARTTLS");
    // Note: TLS upgrade not implemented here; in production, wrap socket with
    // OpenSSL BIO/SSL. For now, continue with plaintext (SMTP_SECURE=false).

    // AUTH LOGIN
    if (sendRawCommand(sock, "AUTH LOGIN") == 334) {
        sendRawCommand(sock, base64Encode(user_));
        if (sendRawCommand(sock, base64Encode(password_)) == 235) {
            // Auth succeeded
            sendRawCommand(sock, "MAIL FROM:<" + from_ + ">");
            sendRawCommand(sock, "RCPT TO:<" + toEmail + ">");
            sendRawCommand(sock, "DATA");

            std::ostringstream msg;
            msg << "From: " << from_ << "\r\n";
            msg << "To: " << toEmail << "\r\n";
            msg << "Subject: ViazBastion Account Status Update\r\n";
            msg << "Content-Type: text/plain; charset=utf-8\r\n";
            msg << "\r\n";
            msg << "Your ViazBastion staff account status has been updated to: "
                << status << "\r\n";
            msg << "Thank you for joining the Bastion.\r\n";
            msg << ".\r\n";

            sendRawCommand(sock, msg.str());
            sendRawCommand(sock, "QUIT");
        }
    }

    close(sock);
}

std::string OciSmtpEmailAdapter::base64Encode(const std::string &input) {
    static const char *b64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((input.size() + 2) / 3 * 4);
    for (size_t i = 0; i < input.size(); i += 3) {
        uint32_t block = 0;
        size_t rem = std::min<size_t>(3, input.size() - i);
        for (size_t j = 0; j < rem; ++j)
            block = (block << 8) | static_cast<unsigned char>(input[i + j]);
        block <<= (3 - rem) * 8;
        for (int j = 3; j >= 0; --j) {
            int idx = (block >> (j * 6)) & 0x3F;
            if (j < 3 || rem == 3)
                out += b64[idx];
            else
                out += '=';
        }
    }
    return out;
}

}  // namespace datasource