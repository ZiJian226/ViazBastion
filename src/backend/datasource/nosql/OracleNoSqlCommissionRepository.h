#pragma once

#include <memory>
#include <string>
#include <vector>

#include "domain/entities/Commission.h"
#include "domain/ports/ICommissionRepository.h"

#include "datasource/nosql/OciNoSqlClient.h"

namespace datasource {

class OracleNoSqlCommissionRepository : public domain::ICommissionRepository {
public:
    OracleNoSqlCommissionRepository();
    ~OracleNoSqlCommissionRepository() override = default;

    std::shared_ptr<domain::Commission> findById(
        const std::string &commissionId) override;
    std::vector<std::shared_ptr<domain::Commission>> findByMemberSlug(
        const std::string &memberSlug) override;
    std::vector<std::shared_ptr<domain::Commission>> findAll() override;
    void save(const domain::Commission &commission) override;
    void remove(const std::string &commissionId) override;

private:
    std::shared_ptr<OciNoSqlClient> client_;
    std::string tableName_ = "commissions";

    std::shared_ptr<domain::Commission> rowToCommission(const std::string &json);
    std::string commissionToJson(const domain::Commission &commission);
};

}  // namespace datasource