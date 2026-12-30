#pragma once
// Native Arduino library manager for Dolphin CLI.
//
// Replaces `arduino-cli lib ...` by using the public Arduino Library Index
// directly (downloaded as library_index.tar.bz2), with an on-disk JSON cache.
// Installed libraries go to the standard Arduino user libraries directory
// (override with DOLPHIN_LIBRARY_DIR), which the direct MCU compiler already
// scans for headers and sources.

#include <cstdint>
#include <string>
#include <vector>

namespace dolphin_lib {

struct LibraryInfo {
    std::string name;
    std::string version;
    std::string author;
    std::string sentence;
    std::string paragraph;
    std::string website;
    std::string category;
    std::string url;
    std::string archive_file_name;
    std::string checksum;
    uint64_t size = 0;
    std::vector<std::string> architectures;
    std::vector<std::string> dependencies;
};

struct InstalledLibrary {
    std::string name;
    std::string version;
    std::string author;
    std::string path;
};

std::string library_install_dir();
std::string library_index_cache_path();
std::string library_index_url();

bool update_library_index(std::string& error, bool verbose = false);
bool ensure_library_index(std::string& error, bool verbose = false);

bool parse_library_index_file(const std::string& path,
                              std::vector<LibraryInfo>& out,
                              std::string& error);
bool search_library_index_file(const std::string& path,
                               const std::string& query,
                               std::vector<LibraryInfo>& results,
                               size_t limit, std::string& error);
bool search_libraries(const std::string& query,
                      std::vector<LibraryInfo>& results,
                      size_t limit, std::string& error,
                      bool verbose = false);
bool resolve_library(const std::string& query, LibraryInfo& out,
                     std::vector<std::string>& ambiguous,
                     std::string& error, bool verbose = false);
bool install_library(const std::string& query, LibraryInfo& installed,
                     std::string& error, bool verbose = false);
std::vector<InstalledLibrary> list_installed_libraries();
bool remove_library(const std::string& name, std::string& error);

} // namespace dolphin_lib
