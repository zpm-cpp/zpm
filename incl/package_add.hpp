#pragma once

#include <sqlite3.h>
#include <git2.h>

#include <cstdint>
#include <cstdlib>
#include <format>
#include <memory>
#include <print>
#include <stdexcept>
#include <string>

#include "pkgcompression.hpp"
#include "platform_folders.h"

struct package_details { 
  std::string package_name; 
  std::string git_repo_url; 
  std::string git_repo_tag;
  std::string hash; 
};

sqlite3* db_load();

int add_record(const package_details& pkg, sqlite3** db);

void shallow_clone_tag(const std::string& repo_url, 
                       const std::string& local_path, 
                       const std::string& tag_name, 
                       int depth = 1); 

int clone_git_to_cache(const std::string& repo_url, const std::string& tag, const std::string& package_name);

int add_package_to_stor(package_details& pkg, sqlite3** db);
