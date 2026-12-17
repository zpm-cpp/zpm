cmake_minimum_required(VERSION 3.26) 
project(zpm VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#[[
  Dependencies Now. We need the following - 
  VCPKG - 
  1. libgit2
  2. zlib 
  3. libcurl 
  4. OpenSSL (system)
  Online - 
  1. CLI11
  2. Sago::PlatformFolders 
  3. i dont fucking know.
  4. sqlite3
]]

# we'll be fetching sqlite3

include(FetchContent)
message("-- Downloading SQLite...")
FetchContent_Declare(
  sqlite3 
  URL https://www.sqlite.org/2026/sqlite-amalgamation-3550000.zip
  URL_HASH SHA3_256=d1ae05ff834bde94ce8d795034d3727ea12fae09711b96703539ba580b824214
)

FetchContent_MakeAvailable(sqlite3)

add_library(sqlite3 STATIC "${sqlite3_SOURCE_DIR}/sqlite3.c")
message("-- sqlite3 files is in ${sqlite3_SOURCE_DIR}")
target_include_directories(sqlite3 PUBLIC "${sqlite3_SOURCE_DIR}")

if(UNIX)
  find_package(Threads REQUIRED)
  target_link_libraries(sqlite3 PRIVATE Threads::Threads ${CMAKE_DL_LIBS})
endif()

# then allat shit 
find_package(OpenSSL REQUIRED) # OpenSSL::Crypto 
find_package(ZLIB REQUIRED) # ZLIB::ZLIB 
find_package(libgit2 REQUIRED) # libgit2::libgit2package 
find_package(CURL REQUIRED) # CURL::libcurl
find_package(LibArchive REQUIRED)  # LibArchive::LibArchive

# and then fetch online 

FetchContent_Declare(
  CLI11 
  GIT_REPOSITORY https://github.com/CLIUtils/CLI11
  GIT_TAG v2.7.2
)
FetchContent_MakeAvailable(CLI11) # CLI11::CLI11

FetchContent_Declare(
  PlatformFolders 
  GIT_REPOSITORY https://github.com/sago007/PlatformFolders
  GIT_TAG 4.3.0
)
FetchContent_MakeAvailable(PlatformFolders) # sago::platform_folders 

FetchContent_Declare(
    tomlplusplus
    GIT_REPOSITORY https://github.com/marzer/tomlplusplus.git
    GIT_TAG v3.5.1
)
FetchContent_MakeAvailable(tomlplusplus) # tomlplusplus::tomlplusplus

FetchContent_Declare(
  spdlog 
  GIT_REPOSITORY https://github.com/gabime/spdlog 
  GIT_TAG v1.17.0
)
FetchContent_MakeAvailable(spdlog)

# declare project files
set(SOURCES 
  src/main.cpp
  src/setup.cpp
  src/package_add.cpp
  src/pkgcompression.cpp
  src/make_project.cpp
  src/init_zpm.cpp
)

add_executable(zpm ${SOURCES})
target_include_directories(zpm PRIVATE incl/)
target_link_libraries(
  zpm PRIVATE
  OpenSSL::Crypto 
  OpenSSL::SSL 
  sqlite3 
  ZLIB::ZLIB 
  LibArchive::LibArchive
  libgit2::libgit2package 
  CURL::libcurl 
  CLI11::CLI11 
  sago::platform_folders
  tomlplusplus::tomlplusplus
  spdlog::spdlog
)
