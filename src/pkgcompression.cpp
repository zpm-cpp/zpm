// hi there
#include "pkgcompression.hpp"


// Compression. We'll add libarchive with only core features
// now that libarchive is added, we then form the tar

// Callback invoked by libarchive whenever a chunk of archive data is ready
static la_ssize_t memory_write_callback(struct archive * /*a*/,
                                        void *client_data, const void *buff,
                                        size_t n) {
  auto *out_buffer = static_cast<std::vector<std::uint8_t> *>(client_data);
  const auto *bytes = static_cast<const std::uint8_t *>(buff);
  out_buffer->insert(out_buffer->end(), bytes, bytes + n);
  return static_cast<la_ssize_t>(n);
}

std::vector<std::uint8_t>
folder_to_tar_buffer(const std::filesystem::path &folder_path) {
  if (!std::filesystem::exists(folder_path) ||
      !std::filesystem::is_directory(folder_path)) {
    throw std::runtime_error("Invalid directory path.");
  }

  std::vector<std::uint8_t> tar_data;
  struct archive *a = archive_write_new();
  if (!a) {
    throw std::runtime_error("Failed to create archive object.");
  }

  // Configure standard PAX-restricted TAR format (supports long filenames &
  // UTF-8)
  archive_write_set_format_pax_restricted(a);

  // Optional: Add compression (e.g., gzip)
  // archive_write_add_filter_gzip(a);

  // Disable padding on the last block since we are writing to memory, not a
  // tape drive
  archive_write_set_bytes_in_last_block(a, 1);

  // Open the archive using our custom vector-appending callback
  if (archive_write_open(a, &tar_data, nullptr, memory_write_callback,
                         nullptr) != ARCHIVE_OK) {
    std::string err = archive_error_string(a);
    archive_write_free(a);
    throw std::runtime_error("archive_write_open failed: " + err);
  }

  struct archive_entry *entry = archive_entry_new();
  std::vector<char> file_read_buf(65536); // 64KB chunk buffer

  try {
    for (const auto &dir_entry :
         std::filesystem::recursive_directory_iterator(folder_path)) {
      const std::filesystem::path &current_path = dir_entry.path();

      // Calculate relative path inside the archive (using generic '/'
      // separators)
      std::filesystem::path rel_path =
          std::filesystem::relative(current_path, folder_path);
      std::string entry_name = rel_path.generic_string();

      archive_entry_clear(entry);
      archive_entry_set_pathname(entry, entry_name.c_str());

      if (std::filesystem::is_directory(current_path)) {
        archive_entry_set_filetype(entry, AE_IFDIR);
        archive_entry_set_perm(entry, 0755);
        archive_entry_set_size(entry, 0);
        archive_write_header(a, entry);
      } else if (std::filesystem::is_regular_file(current_path)) {
        archive_entry_set_filetype(entry, AE_IFREG);
        archive_entry_set_perm(entry, 0644);
        archive_entry_set_size(
            entry,
            static_cast<la_int64_t>(std::filesystem::file_size(current_path)));

        archive_write_header(a, entry);

        // Stream file contents into the archive
        std::ifstream file(current_path, std::ios::binary);
        while (file) {
          file.read(file_read_buf.data(), file_read_buf.size());
          std::streamsize bytes_read = file.gcount();
          if (bytes_read > 0) {
            archive_write_data(a, file_read_buf.data(),
                               static_cast<size_t>(bytes_read));
          }
        }
      }
      // Note: Symlinks can be handled here with fs::is_symlink() + AE_IFLNK if
      // needed
    }
  } catch (...) {
    archive_entry_free(entry);
    archive_write_free(a);
    throw;
  }

  archive_entry_free(entry);
  archive_write_close(a);
  archive_write_free(a);

  return tar_data;
}

typedef std::vector<std::uint8_t> zpm_bin;

zpm_bin compress_to_gz(const zpm_bin &input) {
  int level = Z_DEFAULT_COMPRESSION;
  z_stream zs{};

  // windowBits = 15 (max window size) + 16 (enable gzip header/trailer)
  if (deflateInit2(&zs, level, Z_DEFLATED, 15 + 16, 8, Z_DEFAULT_STRATEGY) !=
      Z_OK) {
    throw std::runtime_error("deflateInit2 failed while compressing.");
  }

  zs.next_in =
      const_cast<Bytef *>(reinterpret_cast<const Bytef *>(input.data()));
  zs.avail_in = static_cast<uInt>(input.size());

  // Allocate an upper-bound buffer to compress in a single pass
  uLong bound = deflateBound(&zs, zs.avail_in);
  std::vector<std::uint8_t> output(bound);

  zs.next_out = reinterpret_cast<Bytef *>(output.data());
  zs.avail_out = static_cast<uInt>(output.size());

  int ret = deflate(&zs, Z_FINISH);
  if (ret != Z_STREAM_END) {
    deflateEnd(&zs);
    throw std::runtime_error("deflate failed with error code: " +
                             std::to_string(ret));
  }

  // Resize output to the actual compressed byte count
  output.resize(zs.total_out);
  deflateEnd(&zs);

  return output;
} 

void writeBytesToFile(const std::string& filename, const std::vector<std::uint8_t>& data) {
    // Open the file in binary mode
    std::ofstream file(filename, std::ios::binary);
    
    if (!file) {
        throw std::runtime_error("Failed to open file for writing: " + filename);
    }

    // Write the raw bytes if the vector is not empty
    if (!data.empty()) {
        file.write(reinterpret_cast<const char*>(data.data()), data.size());
        
        if (!file) {
            throw std::runtime_error("Failed while writing data to file: " + filename);
        }
    }
}
// Returns the 32-byte raw SHA-256 hash
std::array<std::uint8_t, EVP_MAX_MD_SIZE> compute_sha256_raw(
    const std::vector<std::uint8_t>& data, unsigned int& out_len) {
    
    std::array<std::uint8_t, EVP_MAX_MD_SIZE> hash{};
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    
    if (!ctx) {
        throw std::runtime_error("Failed to create EVP_MD_CTX");
    }

    // RAII cleanup to prevent memory leaks on exceptions
    struct ContextDeleter {
        void operator()(EVP_MD_CTX* c) const { EVP_MD_CTX_free(c); }
    };
    std::unique_ptr<EVP_MD_CTX, ContextDeleter> ctx_guard(ctx);

    if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1 ||
        EVP_DigestUpdate(ctx, data.data(), data.size()) != 1 ||
        EVP_DigestFinal_ex(ctx, hash.data(), &out_len) != 1) {
        throw std::runtime_error("OpenSSL SHA-256 computation failed");
    }

    return hash;
}

// Helper to convert the raw hash to a lowercase hex string
std::string compute_sha256_hex(const std::vector<std::uint8_t>& data) {
    unsigned int hash_len = 0;
    auto raw_hash = compute_sha256_raw(data, hash_len);

    std::ostringstream oss;
    oss << std::hex << std::setfill('0');
    for (unsigned int i = 0; i < hash_len; ++i) {
        oss << std::setw(2) << static_cast<int>(raw_hash[i]);
    }
    return oss.str();
}

