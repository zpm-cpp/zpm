// hi lol
#include <CLI/CLI.hpp>
#include <complex>
#include <print>
#include "setup.hpp"
#include "package_add.hpp"
#include "sqlite3.h"
#include "make_project.hpp"

int main(int argc, char** argv) {
  if(!create_sqlite_db()) {
    std::println("database creation failed btw");
  }
  sqlite3* db = db_load();
  std::println("hi lol");
  CLI::App app{"ZPM - A New Package manager for git!"};
  app.require_subcommand(1);

  bool verbose = false; 
  app.add_flag("-v,--verbose", verbose, "Enables verbose output.");

  // Now we go to main shit. 
  // Requited flags: 
  auto* package = app.add_subcommand("package", "Modify packages");
  package_details p;
  package->add_option("-p,--package_name", p.package_name, "Package name to modify");
  package->require_subcommand(1); 

  auto* package_create = package->add_subcommand("create", "Adds/Creates a package."); 
  auto* package_delete = package->add_subcommand("delete", "Deletes a package");

  package_create->add_option("-t,--tag", p.git_repo_tag, "Version of package");
  package_create->add_option("-u,--url", p.git_repo_url, "URL for package"); 
  
  // project related 
  auto* new_proj = app.add_subcommand("create", "Create a project"); 
  bool lib = false;
  std::string proj_create_name;
  new_proj->add_option("name", proj_create_name);
  new_proj->add_flag("--library", lib, "Make this project as a library");

  // use zpm 
  auto* zpm_use = app.add_subcommand("init", "Initialize zpm into project"); 
  zpm_use->add_option("name", proj_create_name);

  // add a dependency

  CLI11_PARSE(app, argc, argv);

  if(*package) { 
    if(*package_create) {
      std::println("Create package... {}", p.package_name);

      git_libgit2_init();
      if (clone_git_to_cache(p.git_repo_url, p.git_repo_tag, p.package_name) != 0) {
        git_libgit2_shutdown();
        sqlite3_close(db);
        return 1;
      }

      add_package_to_stor(p, &db);

      git_libgit2_shutdown();
      std::println("package created with hash {}", p.hash);
    }
    else if(*package_delete) {
      std::println("Are you sure to delete {}?", p.package_name); 
      char i;
      std::cin >> i;
    }
  }
  else if (*new_proj) {
    if(lib == true)
      std::println("Not supported library creation");

    create_project(proj_create_name.c_str()); // cause c-strings are tastier than std::strings :P 
  }

  sqlite3_close(db);

  return 0;
}
