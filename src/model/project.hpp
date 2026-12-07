#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace breakit {

/**
 * @brief What to build: the student's sources and how to compile them.
 *
 * Paths are already resolved: absolute, or relative to the directory breakit runs in.
 */
struct Project {
    std::filesystem::path root;                  ///< Directory holding the config file.
    std::vector<std::filesystem::path> sources;  ///< `.c` files, sorted, no duplicates.
    std::vector<std::filesystem::path> includes; ///< Directories passed as `-I`.
    std::vector<std::string> flags;              ///< Extra compiler flags, after breakit's own.
};

} // namespace breakit
