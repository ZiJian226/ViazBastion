cmake_minimum_required(VERSION 3.16)
project(viaz-bastion-backend VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Drogon C++20 application framework: https://github.com/drogonframework/drogon
find_package(Drogon REQUIRED)

# SQLite3 - required for our custom SqliteDb wrapper (Drogon built without -DBUILD_SQLITE=ON)
find_package(SQLite3 REQUIRED)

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
    presentation/filters/AuthenticatedPersonnelFilter.cc
    domain/usecases/ApprovePersonnelRegistration.cc
    domain/usecases/SubmitFanArt.cc
    domain/usecases/ModerateArtwork.cc
    datasource/sqlite/SqliteDb.cc
    datasource/sqlite/SqliteUserRepository.cc
    datasource/sqlite/SqliteMemberRepository.cc
    datasource/sqlite/SqliteCommissionRepository.cc
    datasource/sqlite/SqliteArtworkRepository.cc
    datasource/sqlite/SqliteSiteSettingsRepository.cc
    datasource/s3/OracleS3StorageAdapter.cc
    datasource/smtp/OciSmtpEmailAdapter.cc
)

target_include_directories(viaz-bastion PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${SQLite3_INCLUDE_DIRS}
)

target_link_libraries(viaz-bastion PRIVATE
    Drogon::Drogon
)

# Link SQLite3 explicitly with -lsqlite3 so all sqlite3_* symbols resolve
# regardless of whether FindSQLite3 produced a usable imported target.
target_link_libraries(viaz-bastion PRIVATE sqlite3)