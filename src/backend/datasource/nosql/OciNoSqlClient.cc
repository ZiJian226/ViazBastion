#include "datasource/nosql/OciNoSqlClient.h"

#include <cstdlib>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <vector>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/rsa.h>
#include <openssl/sha.h>
#include <openssl/hmac.h>
#include <openssl/bio.h>
#include <openssl/buffer.h>

#include <drogon/HttpTypes.h>
#include <drogon/utils/Utilities.h>

namespace datasource {

namespace {

// Forward declarations (definitions live at the bottom of this anon namespace).
std::string rsaSha256Sign(const std::string &pemPrivateKey,
                          const std::string &data);
std::string httpDate();

std::string envOrDefault(const char *name, const char *fallback = "") {
    if (const char *v = std::getenv(name))
        return v;
    return fallback ? fallback : "";
}

std::string base64Encode(const unsigned char *data, size_t len) {
    BIO *b64 = BIO_new(BIO_f_base64());
    BIO *mem = BIO_new(BIO_s_mem());
    b64 = BIO_push(b64, mem);
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
    BIO_write(b64, data, static_cast<int>(len));
    BIO_flush(b64);
    BUF_MEM *buf = nullptr;
    BIO_get_mem_ptr(b64, &buf);
    std::string result(buf->data, buf->length);
    BIO_free_all(b64);
    return result;
}

std::string sha256Hex(const std::string &data) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_CTX ctx;
    SHA256_Init(&ctx);
    SHA256_Update(&ctx, data.data(), data.size());
    SHA256_Final(hash, &ctx);
    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (unsigned char b : hash)
        oss << std::setw(2) << static_cast<int>(b);
    return oss.str();
}

}  // anonymous namespace

bool OciNoSqlClient::deleteRow(const std::string &tableName,
                               const std::string &key) {
    if (!configured_)
        return false;

    std::string path = "/20190828/tables/" + tableName + "/rows/" + key;
    std::string date = httpDate();
    std::string signingString = buildSignature("DELETE", path, "", "", date);
    std::string signature = rsaSha256Sign(privateKeyPem_, signingString);

    std::string authHeader = "Signature-Version=1,Signature=\"";
    authHeader += signature + "\",";
    authHeader += "keyId=\"ocid1.tenancy.oc1.." + tenancyId_ +
                  "/ocid1.user.oc1.." + userId_ +
                  "/ocid1.keypair.oc1.." + keyFingerprint_ + "\",";
    authHeader += "algorithm=\"rsa-sha256\"";

    auto req = drogon::HttpRequest::newHttpRequest();
    req->setMethod(drogon::Delete);
    req->setPath(path);
    req->addHeader("host", endpoint_);
    req->addHeader("date", date);
    req->addHeader("authorization", authHeader);

    auto [result, resp] = httpClient_->sendRequest(req);
    return result == drogon::ReqResult::Ok && resp && resp->getStatusCode() == drogon::k200OK;
}

std::string OciNoSqlClient::queryRows(const std::string &tableName,
                                      const std::string &statement) {
    if (!configured_)
        return "";

    std::string path = "/20190828/tables/" + tableName + "/rows/query";
    std::string date = httpDate();
    std::string jsonPayload = "{\"statement\":\"" + statement + "\"}";
    std::string contentSha256 = sha256Hex(jsonPayload);
    std::string signingString = buildSignature("POST", path, "application/json",
                                               contentSha256, date);
    std::string signature = rsaSha256Sign(privateKeyPem_, signingString);

    std::string authHeader = "Signature-Version=1,Signature=\"";
    authHeader += signature + "\",";
    authHeader += "keyId=\"ocid1.tenancy.oc1.." + tenancyId_ +
                  "/ocid1.user.oc1.." + userId_ +
                  "/ocid1.keypair.oc1.." + keyFingerprint_ + "\",";
    authHeader += "algorithm=\"rsa-sha256\"";

    auto req = drogon::HttpRequest::newHttpRequest();
    req->setMethod(drogon::Post);
    req->setPath(path);
    req->addHeader("host", endpoint_);
    req->addHeader("date", date);
    req->addHeader("content-type", "application/json");
    req->addHeader("content-length", std::to_string(jsonPayload.size()));
    req->addHeader("x-content-sha256", contentSha256);
    req->addHeader("authorization", authHeader);
    req->setBody(jsonPayload);

    auto [result, resp] = httpClient_->sendRequest(req);
    if (result == drogon::ReqResult::Ok && resp && resp->getStatusCode() == drogon::k200OK)
        return std::string(resp->getBody());
    return "";
}

bool OciNoSqlClient::updateRow(const std::string &tableName,
                               const std::string &key,
                               const std::string &jsonPayload) {
    if (!configured_)
        return false;

    std::string path = "/20190828/tables/" + tableName + "/rows/" + key;
    std::string date = httpDate();
    std::string contentSha256 = sha256Hex(jsonPayload);
    std::string signingString = buildSignature("PUT", path, "application/json",
                                               contentSha256, date);
    std::string signature = rsaSha256Sign(privateKeyPem_, signingString);

    std::string authHeader = "Signature-Version=1,Signature=\"";
    authHeader += signature + "\",";
    authHeader += "keyId=\"ocid1.tenancy.oc1.." + tenancyId_ +
                  "/ocid1.user.oc1.." + userId_ +
                  "/ocid1.keypair.oc1.." + keyFingerprint_ + "\",";
    authHeader += "algorithm=\"rsa-sha256\"";

    auto req = drogon::HttpRequest::newHttpRequest();
    req->setMethod(drogon::Put);
    req->setPath(path);
    req->addHeader("host", endpoint_);
    req->addHeader("date", date);
    req->addHeader("content-type", "application/json");
    req->addHeader("content-length", std::to_string(jsonPayload.size()));
    req->addHeader("x-content-sha256", contentSha256);
    req->addHeader("authorization", authHeader);
    req->setBody(jsonPayload);

    auto [result, resp] = httpClient_->sendRequest(req);
    return result == drogon::ReqResult::Ok && resp && resp->getStatusCode() == drogon::k200OK;
}

std::string OciNoSqlClient::getRow(const std::string &tableName,
                                   const std::string &key) {
    if (!configured_)
        return "";

    std::string path = "/20190828/tables/" + tableName + "/rows";
    std::string date = httpDate();
    std::string signingString = buildSignature("GET", path, "", "", date);
    std::string signature = rsaSha256Sign(privateKeyPem_, signingString);

    std::string authHeader = "Signature-Version=1,Signature=\"";
    authHeader += signature + "\",";
    authHeader += "keyId=\"ocid1.tenancy.oc1.." + tenancyId_ +
                  "/ocid1.user.oc1.." + userId_ +
                  "/ocid1.keypair.oc1.." + keyFingerprint_ + "\",";
    authHeader += "algorithm=\"rsa-sha256\"";

    auto req = drogon::HttpRequest::newHttpRequest();
    req->setMethod(drogon::Get);
    req->setPath(path + "?key=" + drogon::utils::urlEncode(key));
    req->addHeader("host", endpoint_);
    req->addHeader("date", date);
    req->addHeader("authorization", authHeader);

    auto [result, resp] = httpClient_->sendRequest(req);
    if (result == drogon::ReqResult::Ok && resp && resp->getStatusCode() == drogon::k200OK)
        return std::string(resp->getBody());
    return "";
}

bool OciNoSqlClient::insertRow(const std::string &tableName,
                               const std::string &jsonPayload) {
    if (!configured_)
        return false;

    std::string path = "/20190828/tables/" + tableName + "/rows";
    std::string date = httpDate();
    std::string contentSha256 = sha256Hex(jsonPayload);
    std::string signingString = buildSignature("POST", path, "application/json",
                                               contentSha256, date);
    std::string signature = rsaSha256Sign(privateKeyPem_, signingString);

    std::string authHeader = "Signature-Version=1,Signature=\"";
    authHeader += signature + "\",";
    authHeader += "keyId=\"ocid1.tenancy.oc1.." + tenancyId_ +
                  "/ocid1.user.oc1.." + userId_ +
                  "/ocid1.keypair.oc1.." + keyFingerprint_ + "\",";
    authHeader += "algorithm=\"rsa-sha256\"";

    auto req = drogon::HttpRequest::newHttpRequest();
    req->setMethod(drogon::Post);
    req->setPath(path);
    req->addHeader("host", endpoint_);
    req->addHeader("date", date);
    req->addHeader("content-type", "application/json");
    req->addHeader("content-length", std::to_string(jsonPayload.size()));
    req->addHeader("x-content-sha256", contentSha256);
    req->addHeader("authorization", authHeader);
    req->setBody(jsonPayload);

    auto [result, resp] = httpClient_->sendRequest(req);
    return result == drogon::ReqResult::Ok && resp && resp->getStatusCode() == drogon::k200OK;
}

OciNoSqlClient::OciNoSqlClient() = default;
OciNoSqlClient::~OciNoSqlClient() = default;

bool OciNoSqlClient::initFromEnv() {
    endpoint_ = envOrDefault("OCI_NOSQL_ENDPOINT");
    if (endpoint_.empty()) {
        std::string region = envOrDefault("OCI_NOSQL_REGION", "ap-singapore-1");
        endpoint_ = "https://nosql." + region + ".oci.oraclecloud.com";
    }
    compartmentId_ = envOrDefault("OCI_NOSQL_COMPARTMENT_ID");
    tenancyId_ = envOrDefault("OCI_TENANCY_ID");
    userId_ = envOrDefault("OCI_USER_ID");
    keyFingerprint_ = envOrDefault("OCI_KEY_FINGERPRINT");
    privateKeyPem_ = envOrDefault("OCI_PRIVATE_KEY_PEM");
    // The PEM is supplied as a single-line env value with newlines escaped as
    // the two characters backslash-n (standard for .env / K8s Secrets). Convert
    // those back to real newlines so OpenSSL's PEM reader can parse it.
    {
        std::string decoded;
        decoded.reserve(privateKeyPem_.size());
        for (size_t i = 0; i < privateKeyPem_.size(); ++i) {
            if (privateKeyPem_[i] == '\\' && i + 1 < privateKeyPem_.size() &&
                privateKeyPem_[i + 1] == 'n') {
                decoded.push_back('\n');
                ++i;
            } else {
                decoded.push_back(privateKeyPem_[i]);
            }
        }
        privateKeyPem_ = decoded;
    }

    configured_ = !compartmentId_.empty() && !tenancyId_.empty() &&
                  !userId_.empty() && !keyFingerprint_.empty() &&
                  !privateKeyPem_.empty();

    httpClient_ = drogon::HttpClient::newHttpClient(endpoint_);
    return configured_;
}

std::string OciNoSqlClient::buildSignature(const std::string &method,
                                           const std::string &path,
                                           const std::string &contentType,
                                           const std::string &contentSha256,
                                           const std::string &date) {
    std::ostringstream ss;
    ss << method << "\n";
    ss << path << "\n";
    ss << endpoint_ << "\n";
    if (!contentType.empty())
        ss << contentType << "\n";
    if (!contentSha256.empty())
        ss << contentSha256 << "\n";
    ss << date << "\n";
    return ss.str();
}

namespace {

std::string rsaSha256Sign(const std::string &pemPrivateKey,
                          const std::string &signingString) {
    BIO *keyBio = BIO_new_mem_buf(pemPrivateKey.data(),
                                  static_cast<int>(pemPrivateKey.size()));
    EVP_PKEY *pkey = PEM_read_bio_PrivateKey(keyBio, nullptr, nullptr, nullptr);
    BIO_free_all(keyBio);
    if (!pkey)
        return "";

    EVP_MD_CTX *mdCtx = EVP_MD_CTX_new();
    EVP_DigestSignInit(mdCtx, nullptr, EVP_sha256(), nullptr, pkey);
    EVP_DigestSignUpdate(mdCtx, signingString.data(), signingString.size());

    size_t sigLen = 0;
    EVP_DigestSignFinal(mdCtx, nullptr, &sigLen);
    std::vector<unsigned char> sig(sigLen);
    EVP_DigestSignFinal(mdCtx, sig.data(), &sigLen);
    EVP_MD_CTX_free(mdCtx);
    EVP_PKEY_free(pkey);

    return base64Encode(sig.data(), sig.size());
}

std::string httpDate() {
    std::time_t now = std::time(nullptr);
    std::tm tm;
    gmtime_r(&now, &tm);
    char buf[64];
    std::strftime(buf, sizeof(buf), "%a, %d %b %Y %H:%M:%S GMT", &tm);
    return buf;
}

}  // anonymous namespace

}  // namespace datasource