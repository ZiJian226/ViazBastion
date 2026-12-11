#include "datasource/nosql/OracleNoSqlUserRepository.h"

namespace datasource {

std::shared_ptr<domain::UserAccount> OracleNoSqlUserRepository::findById(
    const std::string &userId) {
    (void)userId;
    return nullptr;  // not implemented
}

std::shared_ptr<domain::UserAccount> OracleNoSqlUserRepository::findByEmail(
    const std::string &email) {
    (void)email;
    return nullptr;  // not implemented
}

void OracleNoSqlUserRepository::save(const domain::UserAccount &account) {
    (void)account;  // not implemented
}

}  // namespace datasource