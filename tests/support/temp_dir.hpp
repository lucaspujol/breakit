#pragma once

#include <filesystem>
#include <fstream>
#include <random>
#include <string>

namespace breakit::test {

/**
 * @brief A fresh directory under the system temp directory, removed with everything in it on destruction.
 */
class TempDir {
public:
    TempDir() {
        std::random_device random;
        _path = std::filesystem::temp_directory_path() / ("breakit-test-" + std::to_string(random()));
        std::filesystem::create_directories(_path);
    }

    ~TempDir() {
        std::error_code ec;
        std::filesystem::remove_all(_path, ec);
    }

    TempDir(const TempDir&) = delete;
    TempDir& operator=(const TempDir&) = delete;

    const std::filesystem::path& path() const { return _path; }

    /**
     * @brief Creates a file at relative (and its parent directories) holding content.
     * @return The file's full path.
     */
    std::filesystem::path file(const std::string& relative, const std::string& content = "") const {
        std::filesystem::path full = _path / relative;
        std::filesystem::create_directories(full.parent_path());
        std::ofstream(full) << content;
        return full;
    }

    /**
     * @brief Creates a directory at relative, with its parents.
     * @return The directory's full path.
     */
    std::filesystem::path dir(const std::string& relative) const {
        std::filesystem::path full = _path / relative;
        std::filesystem::create_directories(full);
        return full;
    }

private:
    std::filesystem::path _path;
};

} // namespace breakit::test
