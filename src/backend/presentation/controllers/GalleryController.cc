#include "presentation/controllers/GalleryController.h"

#include <drogon/HttpTypes.h>
#include <drogon/HttpResponse.h>

#include "presentation/AppServices.h"
#include "util/JwtUtil.h"
#include "util/Sanitizer.h"

#include <cstdlib>
#include <cstring>
#include <sstream>

namespace presentation {

namespace {

drogon::HttpResponsePtr jsonResponse(int statusCode,
                                     const std::string &body) {
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(static_cast<drogon::HttpStatusCode>(statusCode));
    resp->setBody(body);
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    return resp;
}

std::string buildUrlSafe(const std::shared_ptr<domain::IObjectStorageGateway> &gateway,
                         const std::string &key) {
    if (key.empty()) return "";
    try {
        return gateway->buildPublicUrl(key);
    } catch (...) {
        return "";
    }
}

}  // namespace

void GalleryController::listApprovedArtworks(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    (void)req;
    auto &services = AppServices::instance();
    auto artworks = services.artworkRepo->findByStatus(domain::ArtworkStatus::APPROVED);
    auto gateway = services.storage;

    std::ostringstream oss;
    oss << "[";
    bool first = true;
    for (const auto &a : artworks) {
        if (!first) oss << ",";
        first = false;
        oss << "{";
        oss << "\"artworkId\":\"" << a->artworkId << "\",";
        oss << "\"category\":\"";
        oss << (a->category == domain::ArtworkCategory::MODEL_REF ? "MODEL_REF" : "FAN_ART");
        oss << "\",";
        oss << "\"title\":\"" << a->title << "\",";
        oss << "\"artistName\":\"" << a->artistName << "\",";
        oss << "\"artistSocialUrl\":\"" << a->artistSocialUrl << "\",";
        oss << "\"imageUrl\":\"" << buildUrlSafe(gateway, a->storageKey) << "\",";
        oss << "\"isFeatured\":" << (a->isFeatured ? "true" : "false");
        oss << "}";
    }
    oss << "]";

    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    resp->setBody(oss.str());
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    callback(resp);
}

void GalleryController::submitPublicFanArt(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    // FR-4.3: Public fan-art submission. Enforces AGENTS.md gate BEFORE any
    // presigned URL: magic-byte validation, max size, TikTok URL allowlist,
    // text sanitization.
    std::string body;
    if (req->body().length() > 0)
        body = req->body();

    auto extractField = [&](const std::string &key) -> std::string {
        std::string search = "\"" + key + "\"";
        size_t pos = body.find(search);
        if (pos == std::string::npos) return "";
        size_t colon = body.find(':', pos + search.size());
        if (colon == std::string::npos) return "";
        size_t vs = body.find('"', colon + 1);
        if (vs == std::string::npos) return "";
        size_t ve = body.find('"', vs + 1);
        if (ve == std::string::npos) return "";
        return body.substr(vs + 1, ve - vs - 1);
    };

    std::string title = util::sanitizeText(extractField("title"));
    std::string artistName = util::sanitizeText(extractField("artistName"));
    std::string artistSocialUrl = util::sanitizeText(extractField("artistSocialUrl"));
    std::string imageData = extractField("imageData");
    std::string mimeType = extractField("mimeType");

    if (title.empty() || artistName.empty()) {
        callback(jsonResponse(400, R"({"error":"title and artistName required"})"));
        return;
    }

    if (!artistSocialUrl.empty() && !util::isValidTikTokUrl(artistSocialUrl)) {
        callback(jsonResponse(400, R"({"error":"invalid artistSocialUrl"})"));
        return;
    }

    std::vector<std::uint8_t> imageBytes;
    if (!imageData.empty()) {
        static const char *b64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        for (size_t i = 0; i < imageData.size(); i += 4) {
            uint32_t block = 0;
            int count = 0;
            for (int j = 0; j < 4 && i + j < imageData.size(); ++j) {
                char c = imageData[i + j];
                if (c == '=') break;
                const char *p = strchr(b64, c);
                if (!p) break;
                block = (block << 6) | (p - b64);
                count++;
            }
            if (count >= 2) imageBytes.push_back((block >> 16) & 0xFF);
            if (count >= 3) imageBytes.push_back((block >> 8) & 0xFF);
            if (count >= 4) imageBytes.push_back(block & 0xFF);
        }
    }

    auto &services = AppServices::instance();
    domain::FanArtSubmission submission;
    submission.title = title;
    submission.artistName = artistName;
    submission.artistSocialUrl = artistSocialUrl;

    services.submitFanArt->execute(submission, imageBytes, mimeType);

    callback(jsonResponse(202,
        R"({"status":"pending","message":"fan-art submitted; awaiting moderation"})"));
}

void GalleryController::moderateArtwork(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback,
    std::string artworkId) {
    // FR-2.1: Owner moderates artwork (approve/feature/reject).
    // OwnerOnlyFilter ensures only Owner can reach this handler.
    (void)req;

    std::string body;
    if (req->body().length() > 0)
        body = req->body();

    std::string statusStr;
    bool isFeatured = false;

    size_t statusPos = body.find("\"status\"");
    if (statusPos != std::string::npos) {
        size_t colon = body.find(':', statusPos);
        size_t vs = body.find('"', colon + 1);
        size_t ve = body.find('"', vs + 1);
        if (vs != std::string::npos && ve != std::string::npos)
            statusStr = body.substr(vs + 1, ve - vs - 1);
    }

    size_t featPos = body.find("\"isFeatured\"");
    if (featPos != std::string::npos) {
        size_t colon = body.find(':', featPos);
        size_t vs = body.find_first_of("tf", colon + 1);
        if (vs != std::string::npos && body[vs] == 't')
            isFeatured = true;
    }

    domain::ArtworkStatus status;
    if (statusStr == "APPROVED") status = domain::ArtworkStatus::APPROVED;
    else if (statusStr == "REJECTED") status = domain::ArtworkStatus::REJECTED;
    else status = domain::ArtworkStatus::PENDING;

    auto &services = AppServices::instance();
    services.moderateArtwork->execute("owner", artworkId, status, isFeatured);

    callback(jsonResponse(200,
        R"({"status":"")" + statusStr + R"(","artworkId":")" + artworkId + R"("})"));
}

}  // namespace presentation