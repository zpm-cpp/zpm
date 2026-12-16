#include <string> 
#include <filesystem>

std::string generate_cmake_list(const char* name_proj) ;

void create_project_dir(const char* name_proj) ;

void make_files(const char* name_proj);
void create_project(const char* name_proj);
