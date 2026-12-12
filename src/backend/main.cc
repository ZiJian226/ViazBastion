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
#include <ctime>

#include <drogon/drogon.h>

#include "presentation/AppServices.h"

#include "domain/usecases/ApproveStaffRegistration.h"
#include "domain/usecases/ModerateArtwork.h"
#include "domain/usecases/SubmitFanArt.h"

#include "datasource/nosql/OciNoSqlClient.h"
#include "datasource/nosql/OracleNoSqlArtworkRepository.h"
#include "datasource/nosql/OracleNoSqlCommissionRepository.h"
#include "datasource/nosql/OracleNoSqlMemberRepository.h"
#include "datasource/nosql/OracleNoSqlSiteSettingsRepository.h"
#include "datasource/nosql/OracleNoSqlUserRepository.h"
#include "datasource/s3/OracleS3StorageAdapter.h"
#include "datasource/smtp/OciSmtpEmailAdapter.h"

#include "util/PasswordHasher.h"
#include "util/JwtUtil.h"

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

    const std::string jwtSecret = envOrDefault("JWT_SECRET", "");
    const std::string jwtIssuer = envOrDefault("JWT_ISSUER", "viazbastion");
    const int jwtAccessTtl =
        std::atoi(envOrDefault("JWT_ACCESS_TTL", "3600").c_str());

    const std::string ownerSeedEmail = envOrDefault("OWNER_SEED_EMAIL", "");
    const std::string ownerSeedPassword = envOrDefault("OWNER_SEED_PASSWORD", "");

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

    const std::string smtpHost = envOrDefault("SMTP_HOST", "oraclecloud.com");
    const std::string smtpPort = envOrDefault("SMTP_PORT", "587");
    const std::string smtpUser = envOrDefault("SMTP_USER", "");
    const std::string smtpPassword = envOrDefault("SMTP_PASSWORD", "");
    const std::string emailFrom = envOrDefault("EMAIL_FROM", "");

    (void)appUrl;
    (void)jwtSecret;
    (void)jwtIssuer;
    (void)jwtAccessTtl;
    (void)ownerSeedEmail;
    (void)ownerSeedPassword;
    (void)nosqlRegion;
    (void)nosqlCompartmentId;
    (void)objectStorageRegion;
    (void)objectStorageNamespace;
    (void)objectStorageBucket;
    (void)objectStorageEndpoint;
    (void)objectStorageAccessKeyId;
    (void)objectStorageSecretAccessKey;
    (void)smtpHost;
    (void)smtpPort;
    (void)smtpUser;
    (void)smtpPassword;
    (void)emailFrom;

    // Datasource adapters (backed by OCI NoSQL / S3 / SMTP).
    auto userRepo = std::make_shared<datasource::OracleNoSqlUserRepository>();
    auto memberRepo =
        std::make_shared<datasource::OracleNoSqlMemberRepository>();
    auto commissionRepo =
        std::make_shared<datasource::OracleNoSqlCommissionRepository>();
    auto artworkRepo =
        std::make_shared<datasource::OracleNoSqlArtworkRepository>();
    auto settingsRepo =
        std::make_shared<datasource::OracleNoSqlSiteSettingsRepository>();
    auto storage = std::make_shared<datasource::OracleS3StorageAdapter>();
    auto mail = std::make_shared<datasource::OciSmtpEmailAdapter>();

    // Domain use cases (wired to ports, never to concrete adapters).
    auto approveStaff = std::make_shared<domain::ApproveStaffRegistration>(
        userRepo, mail);
    auto submitFanArt =
        std::make_shared<domain::SubmitFanArt>(artworkRepo, storage);
    auto moderateArt = std::make_shared<domain::ModerateArtwork>(artworkRepo);

    // --- FR-1.1: Seed the Owner on first boot ---
    if (!ownerSeedEmail.empty() && !ownerSeedPassword.empty()) {
        auto existing = userRepo->findByEmail(ownerSeedEmail);
        if (!existing) {
            auto owner = std::make_shared<domain::UserAccount>();
            owner->userId = "owner_seed_" +
                           std::to_string(std::time(nullptr));
            owner->email = ownerSeedEmail;
            owner->passwordHash =
                util::PasswordHasher::hash(ownerSeedPassword);
            owner->role = domain::AccountRole::OWNER;
            owner->status = domain::AccountStatus::ACTIVE;
            owner->memberSlug = "owner";
            owner->createdAt = std::to_string(std::time(nullptr));
            userRepo->save(*owner);

            // Seed the Owner member profile
            auto ownerProfile = std::make_shared<domain::MemberProfile>();
            ownerProfile->slug = "owner";
            ownerProfile->displayName = "Owner";
            ownerProfile->organizationRole =
                domain::OrganizationRole::OWNER;
            ownerProfile->specialty = domain::Specialty::VTUBER;
            ownerProfile->displayOrder = 0;
            memberRepo->save(*ownerProfile);

            // Seed default site settings
            auto settings = std::make_shared<domain::SiteSettings>();
            settings->settingId = "GLOBAL";
            settings->liveStatus = domain::LiveStatus::OFFLINE;
            settings->updatedAt = std::to_string(std::time(nullptr));
            settingsRepo->save(*settings);
        }
    }

    // Publish dependencies to the presentation composition root. Drogon
    // auto-creates controllers/filters (they are default-constructible) and
    // registers their routes from METHOD_LIST; handlers read their use cases
    // from AppServices, so no manual registerController call is needed.
    auto &services = presentation::AppServices::instance();
    services.approveStaff = approveStaff;
    services.submitFanArt = submitFanArt;
    services.moderateArtwork = moderateArt;
    services.userRepo = userRepo;
    services.memberRepo = memberRepo;
    services.commissionRepo = commissionRepo;
    services.artworkRepo = artworkRepo;
    services.settingsRepo = settingsRepo;
    services.storage = storage;

    drogon::app().loadConfigFile("config.json");
    drogon::app().run();
    return 0;
}