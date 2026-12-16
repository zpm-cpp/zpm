// package add
#include "package_add.hpp"

#include <filesystem>

sqlite3* db_load() {
  // one time function to load database 
  sqlite3* db = nullptr; 

  const std::filesystem::path db_path =
      std::filesystem::path(sago::getConfigHome()) / "zpm-cpp" / "package_db.sqlite";

  int rc = sqlite3_open(db_path.string().c_str(), &db);
  if (rc != SQLITE_OK) {
    std::string err = db ? sqlite3_errmsg(db) : "unknown error";
    if (db) {
      sqlite3_close(db);
    }
    throw std::runtime_error("Unable to open SQLite database: " + err);
  }
  return db;
}

int add_record(const package_details& pkg, sqlite3** db) {
  if (db == nullptr || *db == nullptr) {
    std::println("SQLite error: database handle is null");
    return -1;
  }

  const char* sql =
      "INSERT INTO packages(hash, package_name, git_repo_url, tag) VALUES(?, ?, ?, ?);";
  sqlite3_stmt* stmt = nullptr;

  int rc = sqlite3_prepare_v2(*db, sql, -1, &stmt, nullptr);
  if (rc != SQLITE_OK) {
    std::println("SQLite prepare error: {}", sqlite3_errmsg(*db));
    return -1;
  }

  sqlite3_bind_text(stmt, 1, pkg.hash.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 2, pkg.package_name.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 3, pkg.git_repo_url.c_str(), -1, SQLITE_TRANSIENT);
  sqlite3_bind_text(stmt, 4, pkg.git_repo_tag.c_str(), -1, SQLITE_TRANSIENT);

  rc = sqlite3_step(stmt);
  if (rc != SQLITE_DONE) {
    std::println("SQLite insert error: {}", sqlite3_errmsg(*db));
    sqlite3_finalize(stmt);
    return -1;
  }

  sqlite3_finalize(stmt);
  return 0;
}

void shallow_clone_tag(const std::string& repo_url, 
                       const std::string& local_path, 
                       const std::string& tag_name, 
                       int depth) {
    auto check = [](int error, const char* msg) {
        if (error < 0) {
            const git_error* e = git_error_last();
            throw std::runtime_error(std::string(msg) + ": " + (e ? e->message : "unknown error"));
        }
    };

    // 1. Initialize empty repository
    git_repository* raw_repo = nullptr;
    check(git_repository_init(&raw_repo, local_path.c_str(), 0), "Failed to init repo");
    std::unique_ptr<git_repository, decltype(&git_repository_free)> repo(raw_repo, git_repository_free);

    // 2. Create remote
    git_remote* raw_remote = nullptr;
    check(git_remote_create(&raw_remote, repo.get(), "origin", repo_url.c_str()), "Failed to create remote");
    std::unique_ptr<git_remote, decltype(&git_remote_free)> remote(raw_remote, git_remote_free);

    // 3. Configure shallow fetch options
    git_fetch_options fetch_opts = GIT_FETCH_OPTIONS_INIT;
    fetch_opts.depth = depth;
    fetch_opts.download_tags = GIT_REMOTE_DOWNLOAD_TAGS_NONE;

    // 4. Fetch only the target tag
    std::string refspec = "refs/tags/" + tag_name + ":refs/tags/" + tag_name;
    char* refspec_cstr = const_cast<char*>(refspec.c_str());
    git_strarray refspecs = { &refspec_cstr, 1 };

    check(git_remote_fetch(remote.get(), &refspecs, &fetch_opts, nullptr), "Failed to fetch tag");

    // 5. Resolve tag to target commit
    git_object* raw_target = nullptr;
    std::string full_tag_ref = "refs/tags/" + tag_name;
    check(git_revparse_single(&raw_target, repo.get(), full_tag_ref.c_str()), "Failed to resolve tag");
    std::unique_ptr<git_object, decltype(&git_object_free)> target(raw_target, git_object_free);

    // 6. Checkout tree
    git_checkout_options checkout_opts = GIT_CHECKOUT_OPTIONS_INIT;
    checkout_opts.checkout_strategy = GIT_CHECKOUT_FORCE;
    check(git_checkout_tree(repo.get(), target.get(), &checkout_opts), "Failed to checkout tree");

    // 7. Detach HEAD at the tag's commit
    check(git_repository_set_head_detached(repo.get(), git_object_id(target.get())), "Failed to detach HEAD");
}

int clone_git_to_cache(const std::string& repo_url, const std::string& tag, const std::string& package_name) {
  try {
    const std::filesystem::path dest = std::filesystem::path(sago::getCacheDir()) / package_name;
    std::error_code ec;
    std::filesystem::remove_all(dest, ec);
    std::filesystem::create_directories(dest.parent_path(), ec);

    shallow_clone_tag(repo_url, dest.string(), tag);
  }
  catch (const std::exception& ex) {
    std::println("Unexpected error while cloning: {}", ex.what()); 
    return -1;
  }

  return 0;
}

int add_package_to_stor(package_details& pkg, sqlite3** db) {
  try {
    auto fold = folder_to_tar_buffer(std::string(sago::getCacheDir() + "/" + pkg.package_name));
    auto compressed = compress_to_gz(fold);
    std::string sha256 = compute_sha256_hex(compressed);

    const std::filesystem::path packages_dir =
        std::filesystem::path(sago::getConfigHome()) / "zpm-cpp" / "packages";
    std::filesystem::create_directories(packages_dir);

    writeBytesToFile((packages_dir / (sha256 + ".tar.gz")).string(), compressed);

    pkg.hash = sha256;

    add_record(pkg, db);
  }
  catch (const std::runtime_error& t) {
    std::println("Error occured: {}. Stopping now!...", t.what());
    return -1;
  }
  return 0;
}
