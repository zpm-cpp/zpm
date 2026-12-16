// make project. 
#include <filesystem> 
#include <format>
#include <stdexcept>
#include <string> 
#include <fstream>
#include <sstream>
#include "make_project.hpp"

std::string generate_cmake_list(const char* name_proj) {
  std::string cmake_contents = std::format(R"md(
#[[
   May you do good and not evil.
   May you find forgiveness for yourself and forgive others.
   May you share freely, never taking more than you give.
     -Richard Hipp (Maintainer of SQLite).
]]
cmake_minimum_required(VERSION 3.26)
project({0} VERSION 1.0.0 LANGUAGES C CXX) 

set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(SOURCES 
  src/main.cpp
)

add_executable({0} $${{SOURCES}})
  )md", name_proj);
  return cmake_contents;
}

void create_project_dir(const char* name_proj) {
  std::filesystem::create_directory(std::format("./{}", name_proj));
  std::filesystem::create_directory(std::format("./{}/src", name_proj));
}

void make_files(const char* name_proj) {
  std::ofstream gitignore(std::format("./{}/.gitignore", name_proj));

  if(!gitignore.is_open()) 
    throw std::runtime_error("unable to open project files!");

  gitignore << "build/";
  gitignore.close(); 

  std::ofstream cmakelist(std::format("./{}/CMakeLists.txt", name_proj));
  if(!cmakelist.is_open())
    throw std::runtime_error("unable to open project files! (cmakelists)");

  cmakelist << generate_cmake_list(name_proj);
  cmakelist.close();

  std::ofstream maincpp(std::format("./{}/src/main.cpp", name_proj));
  if(!maincpp.is_open())
    throw std::runtime_error("unable to open project files!");
  std::string i = R"md(
/* Tere Kabje me hai ye nijam-e-jahan, tu jo chahe to sehra bane gulsita. 
 * Har najar pe teri phul khilte rahe, Har ishare pe mausam badalta rahe. 
 *                                  - Saba Afghani. Sung by Chitra Singh 
 *                                  in their Song "Tuzhko Dariya Dili ki 
 *                                  kasam sakhiya." 
 * (delete this if you want)
 **/
#include <iostream> 
#include <print>

int main() {
    std::println("hi lol");
    return 0;
}
  )md";
  cmakelist << i;
  cmakelist.close();
}

void create_project(const char* name_proj) {
  create_project_dir(name_proj);
  make_files(name_proj); 
}

