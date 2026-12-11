#pragma once

#include <string>
#include <vector>

namespace domain {

// SPEC.md §6: commissions.category = "VOICE_ACTING" | "ART"
enum class CommissionCategory { VOICE_ACTING, ART };

struct Commission {
    std::string commissionId;
    std::string memberSlug;
    CommissionCategory category = CommissionCategory::VOICE_ACTING;
    bool isOpen = false;
    std::string description;
    std::vector<std::string> showcaseTiktokUrls;
    std::string updatedAt;
};

}  // namespace domain