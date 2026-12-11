// ViazBastion backend entry point (C++20 + Drogon).
//
// Strict layering: Presentation -> Domain -> Datasource.
//   * Domain sources include ZERO Drogon/OCI headers.
//   * All runtime configuration is read from environment variables
//     (docs/SPEC.md §3). No secrets are hardcoded in this binary.

#include <cstdlib>
#include <memory>
#include <string>
#include <string_view>

#include <drogon/drogon.h>

#include "presentation/AppServices.h"

#include "domain/usecases/ApproveStaffRegistration.h"
#include "domain/usecases/ModerateArtwork.h"
#include "domain/usecases/SubmitFanArt.h"

#include "datasource/nosql/OracleNoSqlArtworkRepository.h"
#include "datasource/nosql/OracleNoSqlUserRepository.h"
#include "datasource/s3/OracleS3StorageAdapter.h"
#include "datasource/smtp/OciSmtpEmailAdapter.h"

namespace {
std::string envOrDefault(std::string_view name, std::string_view fallback) {
    if (const char *value = std::getenv(name.data())) {
        return value;
    }
    return std::string(fallback);
}
}  // namespace

int main() {
    // Configuration sourced exclusively from environment variables / secrets
    // mounts (SPEC.md §3). Defaults below are non-secret placeholders only.
    const std::string appUrl = envOrDefault("APP_URL", "http://localhost:8080");

    const std::string nosqlRegion = envOrDefault("OCI_NOSQL_REGION", "ap-singapore-1");
    const std::string nosqlCompartmentId =
        envOrDefault("OCI_NOSQL_COMPARTMENT_ID", "");

    const std::string objectStorageRegion = envOrDefault("OBJECT_STORAGE_REGION", "ap-singapore-1");
    const std::string objectStorageNamespace =
        envOrDefault("OBJECT_STORAGE_NAMESPACE", "");
    const std::string objectStorageBucket =
        envOrDefault("OBJECT_STORAGE_BUCKET", "viazbastion-media");
    const std::string objectStorageEndpoint =
        envOrDefault("OBJECT_STORAGE_ENDPOINT", "");
    const std::string objectStorageAccessKeyId =
        envOrDefault("OBJECT_STORAGE_ACCESS_KEY_ID", "");
    const std::string objectStorageSecretAccessKey =
        envOrDefault("OBJECT_STORAGE_SECRET_ACCESS_KEY", "");

    const std::string googleClientId = envOrDefault("GOOGLE_CLIENT_ID", "");

    const std::string smtpHost = envOrDefault("SMTP_HOST", "oraclecloud.com");
    const std::string smtpPort = envOrDefault("SMTP_PORT", "587");
    const std::string smtpUser = envOrDefault("SMTP_USER", "");
    const std::string smtpPassword = envOrDefault("SMTP_PASSWORD", "");
    const std::string emailFrom = envOrDefault("EMAIL_FROM", "");

    (void)appUrl;
    (void)nosqlRegion;
    (void)nosqlCompartmentId;
    (void)objectStorageRegion;
    (void)objectStorageNamespace;
    (void)objectStorageBucket;
    (void)objectStorageEndpoint;
    (void)objectStorageAccessKeyId;
    (void)objectStorageSecretAccessKey;
    (void)googleClientId;
    (void)smtpHost;
    (void)smtpPort;
    (void)smtpUser;
    (void)smtpPassword;
    (void)emailFrom;

    // Datasource adapters (stubs: return empty / "not implemented").
    auto userRepo = std::make_shared<datasource::OracleNoSqlUserRepository>();
    auto artworkRepo =
        std::make_shared<datasource::OracleNoSqlArtworkRepository>();
    auto storage = std::make_shared<datasource::OracleS3StorageAdapter>();
    auto mail = std::make_shared<datasource::OciSmtpEmailAdapter>();

    // Domain use cases (wired to ports, never to concrete adapters).
    auto approveStaff = std::make_shared<domain::ApproveStaffRegistration>(
        userRepo, mail);
    auto submitFanArt =
        std::make_shared<domain::SubmitFanArt>(artworkRepo, storage);
    auto moderateArt = std::make_shared<domain::ModerateArtwork>(artworkRepo);

    // Publish dependencies to the presentation composition root. Drogon
    // auto-creates controllers/filters (they are default-constructible) and
    // registers their routes from METHOD_LIST; handlers read their use cases
    // from AppServices, so no manual registerController call is needed.
    auto &services = presentation::AppServices::instance();
    services.approveStaff = approveStaff;
    services.submitFanArt = submitFanArt;
    services.moderateArtwork = moderateArt;
    services.userRepo = userRepo;

    drogon::app().loadConfigFile("config.json");
    drogon::app().run();
    return 0;
}