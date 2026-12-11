#pragma once

#include <memory>
#include <string>
#include <vector>

#include "domain/entities/MemberProfile.h"

namespace domain {

class IMemberRepository {
public:
    virtual ~IMemberRepository() = default;

    virtual std::shared_ptr<MemberProfile> findBySlug(
        const std::string &slug) = 0;
    virtual std::shared_ptr<MemberProfile> findByUserId(
        const std::string &userId) = 0;
    virtual std::vector<std::shared_ptr<MemberProfile>> findAll() = 0;
    virtual void save(const MemberProfile &profile) = 0;
    virtual void remove(const std::string &slug) = 0;
};

}  // namespace domain