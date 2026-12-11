#pragma once

#include <string>
#include <vector>

namespace domain {

// SPEC.md §6: site_settings.live_status = "OFFLINE" | "LIVE" | "COOP_OPEN"
enum class LiveStatus { OFFLINE, LIVE, COOP_OPEN };

struct SiteSettings {
    std::string settingId = "GLOBAL";
    LiveStatus liveStatus = LiveStatus::OFFLINE;
    std::vector<std::string> featuredTiktokUrls;
    std::string announcementBanner;
    std::string updatedAt;
};

}  // namespace domain