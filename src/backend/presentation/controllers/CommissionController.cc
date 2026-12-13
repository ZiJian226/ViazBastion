#include "presentation/controllers/CommissionController.h"

#include <drogon/HttpTypes.h>
#include <drogon/HttpResponse.h>

#include "presentation/AppServices.h"
#include "util/JwtUtil.h"
#include "util/Sanitizer.h"

#include <cstdlib>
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

void CommissionController::listCommissions(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
    (void)req;
    auto &services = AppServices::instance();
    auto commissions = services.commissionRepo->findAll();

    std::ostringstream oss;
    oss << "[";
    bool first = true;
    for (const auto &c : commissions) {
        if (!first) oss << ",";
        first = false;
        oss << "{";
        oss << "\"commissionId\":\"" << c->commissionId << "\",";
        oss << "\"memberSlug\":\"" << c->memberSlug << "\",";
        oss << "\"category\":\"";
        oss << (c->category == domain::CommissionCategory::ART ? "ART" : "VOICE_ACTING");
        oss << "\",";
        oss << "\"isOpen\":" << (c->isOpen ? "true" : "false") << ",";
        oss << "\"description\":\"" << c->description << "\",";
        oss << "\"showcaseTiktokUrls\":[";
        for (size_t i = 0; i < c->showcaseTiktokUrls.size(); ++i) {
            if (i > 0) oss << ",";
            oss << "\"" << c->showcaseTiktokUrls[i] << "\"";
        }
        oss << "]";
        oss << "}";
    }
    oss << "]";

    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    resp->setBody(oss.str());
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    callback(resp);
}

void CommissionController::updateCommissionSlot(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback,
    std::string commissionId) {
    // FR-2.2: Staff updates their own commission slot. Requires
    // AuthenticatedStaffFilter.
    (void)req;
    (void)commissionId;

    auto &services = AppServices::instance();
    auto commission = services.commissionRepo->findById(commissionId);
    if (!commission) {
        callback(jsonResponse(404, R"({"error":"commission not found"})"));
        return;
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

    if (auto desc = extractField("description"); !desc.empty())
        commission->description = util::sanitizeText(desc);
    if (auto isOpen = extractField("isOpen"); !isOpen.empty())
        commission->isOpen = (isOpen == "true");

    services.commissionRepo->save(*commission);

    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    resp->setBody(R"({"status":"ok"})");
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    callback(resp);
}

}  // namespace presentation