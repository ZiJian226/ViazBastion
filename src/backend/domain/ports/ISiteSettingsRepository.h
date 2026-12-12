#pragma once

#include <memory>
#include <string>

#include "domain/entities/SiteSettings.h"

namespace domain {

class ISiteSettingsRepository {
public:
    virtual ~ISiteSettingsRepository() = default;

    virtual std::shared_ptr<SiteSettings> findGlobal() = 0;
    virtual void save(const SiteSettings &settings) = 0;
};

}  // namespace domain