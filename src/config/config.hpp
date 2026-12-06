#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "model/project.hpp"
#include "model/scenario.hpp"

namespace breakit::config {

inline constexpr int config_version = 1;

/**
 * @brief Something wrong (or worth a look) in the config, whatever found it: cord, a glob, a check.
 */
struct Problem {
    enum class Severity { Error, Warning };

    Severity severity = Severity::Error;
    std::size_t line = 0;   ///< 0 when there is no position.
    std::size_t column = 0;
    std::string key;        ///< Path of the key, e.g. `scenarios[1].timeout`. Empty for syntax errors.
    std::string message;
};

/**
 * @brief Everything the config file describes.
 */
struct Config {
    Project project;
    std::vector<Scenario> scenarios;
};

/**
 * @brief The result of loading a config: the config if it is valid, and every problem found.
 */
struct Loaded {
    std::optional<Config> config; ///< Empty if any problem is an error.
    std::vector<Problem> problems;
};

/**
 * @brief Reads, checks and resolves a config file.
 *
 * Relative paths in the file are resolved against the file's directory.
 */
Loaded load(const std::filesystem::path& file);

} // namespace breakit::config
