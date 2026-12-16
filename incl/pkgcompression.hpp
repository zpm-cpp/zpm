#include <archive.h>
#include <archive_entry.h>
#include <openssl/evp.h>
#include <zlib.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

std::vector<std::uint8_t> folder_to_tar_buffer(const std::filesystem::path& folder_path);

typedef std::vector<std::uint8_t> zpm_bin;

zpm_bin compress_to_gz(const zpm_bin& input);

void writeBytesToFile(const std::string& filename, const zpm_bin& data);

std::array<std::uint8_t, EVP_MAX_MD_SIZE> compute_sha256_raw(const zpm_bin& data, unsigned int& outlen); 

std::string compute_sha256_hex(const zpm_bin& data);
