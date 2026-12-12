#include "datasource/nosql/OracleNoSqlArtworkRepository.h"

#include <ctime>
#include <sstream>

namespace datasource {

namespace {

std::string jstr(const std::string &key, const std::string &value) {
    std::ostringstream oss;
    oss << "\"" << key << "\":\"";
    for (char c : value) {
        if (c == '"') oss << "\\\"";
        else if (c == '\\') oss << "\\\\";
        else oss << c;
    }
    oss << "\"";
    return oss.str();
}

std::string xstr(const std::string &json, const std::string &key) {
    std::string search = "\"" + key + "\"";
    size_t pos = json.find(search);
    if (pos == std::string::npos) return "";
    size_t colon = json.find(':', pos + search.size());
    if (colon == std::string::npos) return "";
    size_t vs = json.find('"', colon + 1);
    if (vs == std::string::npos) return "";
    size_t ve = json.find('"', vs + 1);
    if (ve == std::string::npos) return "";
    return json.substr(vs + 1, ve - vs - 1);
}

}  // namespace

OracleNoSqlArtworkRepository::OracleNoSqlArtworkRepository() {
    client_ = std::make_shared<OciNoSqlClient>();
    client_->initFromEnv();
}

std::vector<std::shared_ptr<domain::Artwork>>
OracleNoSqlArtworkRepository::findByStatus(domain::ArtworkStatus status) {
    if (!client_->isConfigured()) return {};
    std::string statusStr;
    switch (status) {
        case domain::ArtworkStatus::APPROVED: statusStr = "APPROVED"; break;
        case domain::ArtworkStatus::REJECTED: statusStr = "REJECTED"; break;
        default: statusStr = "PENDING"; break;
    }
    std::string statement = "SELECT * FROM artworks WHERE status = '" + statusStr + "'";
    std::string json = client_->queryRows(tableName_, statement);
    std::vector<std::shared_ptr<domain::Artwork>> result;
    (void)json;
    return result;
}

void OracleNoSqlArtworkRepository::insert(const domain::Artwork &artwork) {
    std::string json = artworkToJson(artwork);
    client_->insertRow(tableName_, json);
}

void OracleNoSqlArtworkRepository::updateModeration(
    const std::string &artworkId,
    domain::ArtworkStatus status,
    bool isFeatured) {
    if (!client_->isConfigured()) return;
    std::string statusStr;
    switch (status) {
        case domain::ArtworkStatus::APPROVED: statusStr = "APPROVED"; break;
        case domain::ArtworkStatus::REJECTED: statusStr = "REJECTED"; break;
        default: statusStr = "PENDING"; break;
    }
    std::string json = "{\"status\":\"" + statusStr + "\",\"is_featured\":" +
                       (isFeatured ? "true" : "false") + "}";
    client_->updateRow(tableName_, artworkId, json);
}

std::shared_ptr<domain::Artwork>
OracleNoSqlArtworkRepository::rowToArtwork(const std::string &json) {
    auto a = std::make_shared<domain::Artwork>();
    a->artworkId = xstr(json, "artwork_id");
    a->category = (xstr(json, "category") == "MODEL_REF")
        ? domain::ArtworkCategory::MODEL_REF : domain::ArtworkCategory::FAN_ART;
    a->title = xstr(json, "title");
    a->artistName = xstr(json, "artist_name");
    a->artistSocialUrl = xstr(json, "artist_social_url");
    a->storageKey = xstr(json, "storage_key");
    std::string statusStr = xstr(json, "status");
    if (statusStr == "APPROVED") a->status = domain::ArtworkStatus::APPROVED;
    else if (statusStr == "REJECTED") a->status = domain::ArtworkStatus::REJECTED;
    else a->status = domain::ArtworkStatus::PENDING;
    a->isFeatured = (xstr(json, "is_featured") == "true");
    a->createdAt = xstr(json, "created_at");
    return a;
}

std::string OracleNoSqlArtworkRepository::artworkToJson(
    const domain::Artwork &artwork) {
    std::ostringstream oss;
    oss << "{";
    oss << jstr("artwork_id", artwork.artworkId) << ",";
    oss << jstr("category",
        artwork.category == domain::ArtworkCategory::MODEL_REF ? "MODEL_REF" : "FAN_ART") << ",";
    oss << jstr("title", artwork.title) << ",";
    oss << jstr("artist_name", artwork.artistName) << ",";
    oss << jstr("artist_social_url", artwork.artistSocialUrl) << ",";
    oss << jstr("storage_key", artwork.storageKey) << ",";
    oss << jstr("status",
        artwork.status == domain::ArtworkStatus::APPROVED ? "APPROVED" :
        artwork.status == domain::ArtworkStatus::REJECTED ? "REJECTED" : "PENDING") << ",";
    oss << "\"is_featured\":" << (artwork.isFeatured ? "true" : "false") << ",";
    oss << jstr("created_at", artwork.createdAt);
    oss << "}";
    return oss.str();
}

}  // namespace datasource