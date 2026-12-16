// setup for the first time ig... 
#include "setup.hpp"

#include <filesystem>
#include <platform_folders.h>
#include <print>
#include <sqlite3.h>
#include <string>

bool create_sqlite_db() { 
  namespace fs = std::filesystem;

  const fs::path config_dir = fs::path(sago::getConfigHome()) / "zpm-cpp";
  std::error_code ec;
  fs::create_directories(config_dir, ec);
  if (ec) {
    std::println("Failed to create config directory '{}': {}", config_dir.string(), ec.message());
    return false;
  }

  const fs::path db_path = config_dir / "package_db.sqlite";

  sqlite3* db = nullptr;
  char* err_msg = nullptr; // sure do love nullptr 
  int rc = sqlite3_open(db_path.string().c_str(), &db);
  if (rc != SQLITE_OK) {
    std::println("SQLite open error: {}", db ? sqlite3_errmsg(db) : "unknown error");
    if (db) {
      sqlite3_close(db);
    }
    return false;
  }

  const char* sql = 
    "CREATE TABLE IF NOT EXISTS packages(hash VARCHAR(48) PRIMARY KEY, package_name TEXT NOT NULL, git_repo_url TEXT, tag VARCHAR(10));"; // IF NOT EXISTS and not IF NOT EXIST. idfk why it is 
                                                                                                                                        // fucking up... 
  rc = sqlite3_exec(db, sql, nullptr, nullptr, &err_msg); 
  if (rc != SQLITE_OK) {
    std::println("SQLite error creating table: {}", err_msg ? err_msg : "unknown error");
    sqlite3_free(err_msg);
    sqlite3_close(db);
    return false;
  }

  sqlite3_close(db);
  return true;
}
