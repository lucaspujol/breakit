#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace breakit::config {

/**
 * @brief A `sources` entry that gave no file to compile.
 */
struct SourceError {
    enum class Kind {
        NoMatch,   ///< Nothing matches, or only files that are not `.c`.
        Recursive, ///< Uses `**`, not supported yet.
    };

    std::string pattern;
    Kind kind;
};

/**
 * @brief The `.c` files the `sources` entries match, and the entries that matched none.
 */
struct ExpandedSources {
    std::vector<std::filesystem::path> files; ///< Sorted, no duplicates.
    std::vector<SourceError> errors;          ///< In the order of the entries.
};

/**
 * @brief Expands `sources` entries (paths or globs) into existing `.c` files.
 *
 * Wildcards (`*`, `?`, `[...]`) work in any path segment and never match `/`. As in a shell, they
 * don't match names that start with a dot unless the pattern does. Relative entries are resolved
 * against base, absolute ones are kept as they are.
 *
 * Every entry is checked, so all the bad ones are reported at once.
 *
 * @param patterns The `sources` entries, as written in the config.
 * @param base The directory relative entries start from: the config file's directory.
 */
ExpandedSources expandSources(const std::vector<std::string>& patterns, const std::filesystem::path& base);

} // namespace breakit::config
