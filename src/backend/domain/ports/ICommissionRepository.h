#pragma once

#include <memory>
#include <string>
#include <vector>

#include "domain/entities/Commission.h"

namespace domain {

class ICommissionRepository {
public:
    virtual ~ICommissionRepository() = default;

    virtual std::shared_ptr<Commission> findById(
        const std::string &commissionId) = 0;
    virtual std::vector<std::shared_ptr<Commission>> findByMemberSlug(
        const std::string &memberSlug) = 0;
    virtual std::vector<std::shared_ptr<Commission>> findAll() = 0;
    virtual void save(const Commission &commission) = 0;
    virtual void remove(const std::string &commissionId) = 0;
};

}  // namespace domain