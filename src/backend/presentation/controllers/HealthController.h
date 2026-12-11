#pragma once

#include <drogon/HttpController.h>

namespace presentation {

// WORKING endpoint: GET /api/health -> {"status":"ok"} (200).
class HealthController : public drogon::HttpController<HealthController> {
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(HealthController::getHealth, "/api/health", drogon::Get);
    METHOD_LIST_END

    void getHealth(const drogon::HttpRequestPtr &req,
                   std::function<void(const drogon::HttpResponsePtr &)> &&callback) const;
};

}  // namespace presentation