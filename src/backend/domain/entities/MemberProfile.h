#pragma once

#include <string>

namespace domain {

// SPEC.md §6: members.organization_role = "OWNER" | "STAFF"
// SPEC.md §6: members.specialty = "VTUBER" | "VOICE_ACTOR" | "ARTIST" | "COOP"
// Note: The stored role string in the database remains "STAFF" for backward
// compatibility. The C++ enum uses "PERSONNEL" as the user-facing term.
enum class OrganizationRole { OWNER, PERSONNEL };
enum class Specialty { VTUBER, VOICE_ACTOR, ARTIST, COOP };

struct MemberProfile {
    std::string slug;
    std::string displayName;
    OrganizationRole organizationRole = OrganizationRole::PERSONNEL;
    Specialty specialty = Specialty::VTUBER;
    std::string tiktokUrl;
    std::string bio;
    std::string avatarKey;
    std::string cutInEyesKey;
    std::string themeAccentHex;
    int displayOrder = 0;
};

}  // namespace domain