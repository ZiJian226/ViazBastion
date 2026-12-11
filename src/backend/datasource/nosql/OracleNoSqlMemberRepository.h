#pragma once

#include <memory>
#include <string>
#include <vector>

#include "domain/entities/MemberProfile.h"
#include "domain/ports/IMemberRepository.h"

#include "datasource/nosql/OciNoSqlClient.h"

namespace datasource {

class OracleNoSqlMemberRepository : public domain::IMemberRepository {
public:
    OracleNoSqlMemberRepository();
    ~OracleNoSqlMemberRepository() override = default;

    std::shared_ptr<domain::MemberProfile> findBySlug(
        const std::string &slug) override;
    std::shared_ptr<domain::MemberProfile> findByUserId(
        const std::string &userId) override;
    std::vector<std::shared_ptr<domain::MemberProfile>> findAll() override;
    void save(const domain::MemberProfile &profile) override;
    void remove(const std::string &slug) override;

private:
    std::shared_ptr<OciNoSqlClient> client_;
    std::string tableName_ = "members";

    std::shared_ptr<domain::MemberProfile> rowToMember(const std::string &json);
    std::string memberToJson(const domain::MemberProfile &profile);
};

}  // namespace datasource