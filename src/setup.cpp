// setup for the first time ig... 
#include <exception>
#include <sqlite3.h>
#include <platform_folders.h>
#include <stdexcept>
#include <print>

bool create_sqlite_db() { 
 sqlite3* db = nullptr;
 char* err_msg = nullptr; // sure do love nullptr 
 int rc = sqlite3_open(std::string(sago::getConfigHome() + "/zpm-cpp/package_db.sqlite").c_str(), &db);
 if(rc != SQLITE_OK) {
   sqlite3_close(db);
   throw std::runtime_error("Unable to create package database!");
 }

 const char* sql = 
   "CREATE TABLE IF NOT EXIST packages(hash VARCHAR(48) PRIMARY KEY, package_name TEXT NOT NULL, git_repo_url TEXT, tag VARCHAR(10));";
 rc = sqlite3_exec(db, sql, nullptr, nullptr, &err_msg); 
 if(rc != SQLITE_OK) {
   std::println("SQLite Error. Cant create table. check code again!");
   return 1;
 }

 sqlite3_close(db);
 return 0;
}
