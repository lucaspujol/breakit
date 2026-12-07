#pragma once

#include <optional>
#include <string>
#include <vector>

namespace breakit {

/**
 * @brief One way to run the program. Each scenario is recorded, planned, injected and judged on its own.
 *
 * The initializers are the config defaults (ADR 0004).
 */
struct Scenario {
    std::string name;                      ///< Shown in reports, unique in a project.
    std::vector<std::string> args;         ///< Command-line arguments, without the program name.
    std::optional<std::string> stdin_path; ///< File fed as stdin, resolved by config. Not named `stdin`: that is a macro.
    int expect_exit = 84;                  ///< Exit code expected when a call fails.
    double timeout = 3.0;                  ///< Seconds before a run counts as a hang.
};

} // namespace breakit
