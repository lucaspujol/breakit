#include "config/sources.hpp"

#include <fnmatch.h>
#include <set>
#include <system_error>

namespace fs = std::filesystem;

namespace breakit::config {

namespace {

bool hasWildcard(const std::string& segment) {
    return segment.find_first_of("*?[") != std::string::npos;
}

/**
 * @brief The paths under each of dirs that match one pattern segment.
 *
 * Errors (missing or unreadable directory) mean no match: the caller reports the entry as a whole.
 */
std::vector<fs::path> matchSegment(const std::vector<fs::path>& dirs, const std::string& segment) {
    std::vector<fs::path> matches;
    std::error_code ec;

    for (const fs::path& dir : dirs) {
        if (!hasWildcard(segment)) {
            fs::path candidate = dir / segment;
            if (fs::exists(candidate, ec))
                matches.push_back(candidate);
            continue;
        }
        if (!fs::is_directory(dir, ec))
            continue;
        for (const fs::directory_entry& entry : fs::directory_iterator(dir, ec)) {
            std::string name = entry.path().filename().string();
            if (fnmatch(segment.c_str(), name.c_str(), FNM_PERIOD) == 0)
                matches.push_back(entry.path());
        }
    }
    return matches;
}

bool isCSource(const fs::path& path) {
    std::error_code ec;
    return path.extension() == ".c" && fs::is_regular_file(path, ec);
}

} // namespace

ExpandedSources expandSources(const std::vector<std::string>& patterns, const fs::path& base) {
    ExpandedSources result;
    std::set<fs::path> files;

    for (const std::string& pattern : patterns) {
        fs::path path(pattern);
        std::vector<fs::path> current = {path.is_absolute() ? path.root_path() : base};
        bool recursive = false;

        for (const fs::path& part : path.relative_path()) {
            std::string segment = part.string();
            if (segment.empty())
                continue; // trailing slash
            if (segment == "**") {
                recursive = true;
                break;
            }
            current = matchSegment(current, segment);
        }

        if (recursive) {
            result.errors.push_back({pattern, SourceError::Kind::Recursive});
            continue;
        }

        bool matched = false;
        for (const fs::path& match : current) {
            if (isCSource(match)) {
                files.insert(match.lexically_normal());
                matched = true;
            }
        }
        if (!matched)
            result.errors.push_back({pattern, SourceError::Kind::NoMatch});
    }

    result.files.assign(files.begin(), files.end());
    return result;
}

} // namespace breakit::config
