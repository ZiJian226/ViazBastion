cmake_minimum_required(VERSION 3.16)
project(viaz-bastion-backend VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Drogon C++20 application framework: https://github.com/drogonframework/drogon
find_package(Drogon REQUIRED)

add_executable(viaz-bastion
    main.cc
    util/JwtUtil.cc
    util/PasswordHasher.cc
    util/Sanitizer.cc
    presentation/controllers/HealthController.cc
    presentation/controllers/AuthController.cc
    presentation/controllers/RosterController.cc
    presentation/controllers/GalleryController.cc
    presentation/controllers/CommissionController.cc
    presentation/controllers/SiteSettingsController.cc
    presentation/filters/OwnerOnlyFilter.cc
    presentation/filters/AuthenticatedStaffFilter.cc
    domain/usecases/ApproveStaffRegistration.cc
    domain/usecases/SubmitFanArt.cc
    domain/usecases/ModerateArtwork.cc
    datasource/nosql/OciNoSqlClient.cc
    datasource/nosql/OracleNoSqlUserRepository.cc
    datasource/nosql/OracleNoSqlMemberRepository.cc
    datasource/nosql/OracleNoSqlCommissionRepository.cc
    datasource/nosql/OracleNoSqlArtworkRepository.cc
    datasource/nosql/OracleNoSqlSiteSettingsRepository.cc
    datasource/s3/OracleS3StorageAdapter.cc
    datasource/smtp/OciSmtpEmailAdapter.cc
)

target_include_directories(viaz-bastion PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(viaz-bastion PRIVATE
    Drogon::Drogon
)