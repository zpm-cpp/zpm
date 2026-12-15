// hi lol
#include <CLI/CLI.hpp>
#include <print>
#include "setup.hpp"

struct package_details { 
  std::string package_name; 
  std::string git_repo_url; 
  std::string git_repo_tag;
  std::string hash; 
};

int main(int argc, char** argv) {
  if(!create_sqlite_db()) {
    std::println("database creation failed btw");
  }
  std::println("hi lol");
  CLI::App app{"ZPM - A New Package manager for git!"};
  app.require_subcommand(1);

  bool verbose = false; 
  app.add_flag("-v,--verbose", verbose, "Enables verbose options globallyt");

  // Now we go to main shit. 
  // Requited flags: 
  auto* package = app.add_subcommand("package", "Modify packages");
  package_details p;
  package->add_option("-p,--package_name", p.package_name, "Package name to modify");
  package->require_subcommand(1); 

  auto* package_create = package->add_subcommand("create", "Adds/Creates a package."); 
  auto* package_delete = package->add_subcommand("delete", "Deletes a package"); 
  
  // project related 
  auto* new_proj = app.add_subcommand("create", "Create a project"); 
  bool lib = false;
  std::string proj_create_name;
  new_proj->add_option("name", proj_create_name);
  new_proj->add_flag("--library", lib, "Make this project as a library"); 

  CLI11_PARSE(app, argc, argv);

  if(*package) { 
    if(*package_create) {
      std::println("Create package... {}", p.package_name); 
    }
    else if(*package_delete) {
      std::println("Are you sure to delete {}?", p.package_name); 
      char i;
      std::cin >> i;
    }
  }
}
