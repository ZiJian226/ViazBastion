#pragma once

#include <drogon/HttpClient.h>
#include <drogon/HttpTypes.h>

#include <memory>
#include <string>

namespace datasource {

// Minimal OCI NoSQL Data Plane REST client.
// Uses Drogon's HttpClient for HTTP transport and signs requests with the
// OCI API-key signature scheme (RSA-SHA256). All configuration is read from
// environment variables (SPEC.md §3): OCI_NOSQL_REGION, OCI_NOSQL_COMPARTMENT_ID.
//
// Note: live OCI credentials are required for actual cloud operations.
// Without them, repository methods return empty / not-found results.
class OciNoSqlClient {
public:
    OciNoSqlClient();
    ~OciNoSqlClient();

    // Initialize from environment. Returns false if required env vars are
    // missing (client operates in "offline" mode).
    bool initFromEnv();

    bool isConfigured() const { return configured_; }

    // --- Row operations ----------------------------------------------------

    // Insert a row into a table. Returns true on success.
    bool insertRow(const std::string &tableName,
                   const std::string &jsonPayload);

    // Get a row by shard key. Returns the JSON body or empty on failure.
    std::string getRow(const std::string &tableName,
                       const std::string &key);

    // Update a row. Returns true on success.
    bool updateRow(const std::string &tableName,
                   const std::string &key,
                   const std::string &jsonPayload);

    // Delete a row by shard key. Returns true on success.
    bool deleteRow(const std::string &tableName,
                   const std::string &key);

    // Query rows (NoSQL SQL-like query). Returns JSON array body.
    std::string queryRows(const std::string &tableName,
                          const std::string &statement);

private:
    std::string buildSignature(const std::string &method,
                               const std::string &path,
                               const std::string &contentType,
                               const std::string &contentSha256,
                               const std::string &date);

    std::string endpoint_;
    std::string compartmentId_;
    std::string tenancyId_;
    std::string userId_;
    std::string keyFingerprint_;
    std::string privateKeyPem_;
    bool configured_ = false;

    drogon::HttpClientPtr httpClient_;
};

}  // namespace datasource