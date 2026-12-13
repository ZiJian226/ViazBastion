#include "presentation/controllers/SiteSettingsController.h"

#include <drogon/HttpTypes.h>
#include <drogon/HttpResponse.h>

#include "presentation/AppServices.h"
#include "util/JwtUtil.h"
#include "util/Sanitizer.h"

#include <cstdlib>
#include <ctime>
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

}  // namespace

void SiteSettingsController::getGlobalSettings(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    (void)req;
    auto &services = AppServices::instance();
    auto settings = services.settingsRepo->findGlobal();
    if (!settings) {
        callback(jsonResponse(404, R"({"error":"settings not found"})"));
        return;
    }

    std::ostringstream oss;
    oss << "{";
    oss << "\"settingId\":\"GLOBAL\",";
    oss << "\"liveStatus\":\"";
    switch (settings->liveStatus) {
        case domain::LiveStatus::LIVE: oss << "LIVE"; break;
        case domain::LiveStatus::COOP_OPEN: oss << "COOP_OPEN"; break;
        default: oss << "OFFLINE"; break;
    }
    oss << "\",";
    oss << "\"featuredTiktokUrls\":[";
    for (size_t i = 0; i < settings->featuredTiktokUrls.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "\"" << settings->featuredTiktokUrls[i] << "\"";
    }
    oss << "]";
    oss << "}";

    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    resp->setBody(oss.str());
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    callback(resp);
}

void SiteSettingsController::updateGlobalSettings(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    // FR-2.1: Owner updates global site settings. Requires OwnerOnlyFilter.
    (void)req;

    auto &services = AppServices::instance();
    auto settings = services.settingsRepo->findGlobal();
    if (!settings) {
        settings = std::make_shared<domain::SiteSettings>();
        settings->settingId = "GLOBAL";
    }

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

    if (auto liveStatus = extractField("liveStatus"); !liveStatus.empty()) {
        if (liveStatus == "LIVE")
            settings->liveStatus = domain::LiveStatus::LIVE;
        else if (liveStatus == "COOP_OPEN")
            settings->liveStatus = domain::LiveStatus::COOP_OPEN;
        else
            settings->liveStatus = domain::LiveStatus::OFFLINE;
    }
    if (auto banner = extractField("announcementBanner"); !banner.empty())
        settings->announcementBanner = util::sanitizeText(banner);

    settings->updatedAt = std::to_string(std::time(nullptr));
    services.settingsRepo->save(*settings);

    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    resp->setBody(R"({"status":"ok"})");
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    callback(resp);
}

}  // namespace presentation