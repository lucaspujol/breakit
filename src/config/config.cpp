#include "config/config.hpp"

#include "config/sources.hpp"
#include "cord.hpp"
#include "model/scenario.hpp"
#include <unordered_set>

namespace fs = std::filesystem;

// cord finds describe() by ADL: it must live in the namespace of the struct it describes.
namespace breakit {

// TODO(cord v2.1) marks every modifier to add then: grep for it.
// .defaulted() keeps the member's initializer, so the defaults stay in model/scenario.hpp only.

void describe(cord::Struct<Scenario>& s) {
    s.add("name", &Scenario::name);               // TODO(cord v2.1): .required().min(1)
    s.add("args", &Scenario::args);               // TODO(cord v2.1): .defaulted()
    s.add("stdin", &Scenario::stdin_path);        // optional: already silent when absent
    s.add("expect_exit", &Scenario::expect_exit); // TODO(cord v2.1): .defaulted().min(0).max(255)
    s.add("timeout", &Scenario::timeout);         // TODO(cord v2.1): .defaulted().min(1)
}

} // namespace breakit

namespace breakit::config {

/**
 * @brief The config file as written: globs and relative paths, not resolved yet.
 */
struct ConfigFile {
    int version = config_version;
    std::vector<std::string> sources;
    std::vector<std::string> includes;
    std::vector<std::string> flags;
    std::vector<Scenario> scenarios;
};

void describe(cord::Struct<ConfigFile>& s) {
    s.add("version", &ConfigFile::version);     // TODO(cord v2.1): .required().oneOf({config_version})
    s.add("sources", &ConfigFile::sources);     // TODO(cord v2.1): .required().min(1)
    s.add("includes", &ConfigFile::includes);   // TODO(cord v2.1): .defaulted()
    s.add("flags", &ConfigFile::flags);         // TODO(cord v2.1): .defaulted()
    s.add("scenarios", &ConfigFile::scenarios); // TODO(cord v2.1): .required().min(1)
}

Problem toProblem(const cord::Diagnostic& diagnostic) {
    return {
        .severity = diagnostic.severity == cord::Severity::Error ? Problem::Severity::Error : Problem::Severity::Warning,
        .line = diagnostic.line,
        .column = diagnostic.column,
        .key = diagnostic.path,
        .message = diagnostic.message,
    };
}

// No line: cord v2 gives positions in diagnostics only, not for values that parsed fine.
Problem toProblem(const SourceError& error) {
    std::string message;
    switch (error.kind) {
        case SourceError::Kind::NoMatch:
            message = "`" + error.pattern + "` matches no .c file";
            break;
        case SourceError::Kind::Recursive:
            message = "`" + error.pattern + "` uses `**`, which is not supported yet: list each folder instead, "
                      "e.g. \"src/*.c\", \"src/*/*.c\"";
            break;
    }
    return {.severity = Problem::Severity::Error, .key = "sources", .message = message};
}

/**
 * @brief Resolves `includes` entries against root. An entry that isn't an existing directory adds a problem.
 */
std::vector<fs::path> resolveIncludes(const std::vector<std::string>& entries, const fs::path& root,
                                      std::vector<Problem>& problems) {
    std::vector<fs::path> dirs;
    for (std::size_t i = 0; i < entries.size(); i++) {
        fs::path dir = (root / entries[i]).lexically_normal();
        std::error_code ec;
        std::string key = "includes[" + std::to_string(i) + "]";

        if (fs::is_directory(dir, ec))
            dirs.push_back(dir);
        else if (fs::exists(dir, ec))
            problems.push_back({.key = key, .message = "`" + entries[i] + "` is a file, not a folder"});
        else
            problems.push_back({.key = key, .message = "folder `" + entries[i] + "` does not exist"});
    }
    return dirs;
}

/**
 * @brief Resolves each scenario's `stdin` against root, in place. A path that isn't an existing file adds a problem.
 */
void resolveStdin(std::vector<Scenario>& scenarios, const fs::path& root, std::vector<Problem>& problems) {
    for (std::size_t i = 0; i < scenarios.size(); i++) {
        Scenario& scenario = scenarios[i];
        if (!scenario.stdin_path)
            continue;

        const std::string written = *scenario.stdin_path;
        fs::path path = (root / written).lexically_normal();
        std::error_code ec;
        std::string key = "scenarios[" + std::to_string(i) + "].stdin";
        std::string where = "scenario `" + scenario.name + "`: ";

        if (fs::is_regular_file(path, ec))
            scenario.stdin_path = path.string();
        else if (fs::is_directory(path, ec))
            problems.push_back({.key = key, .message = where + "stdin `" + written + "` is a folder, not a file"});
        else
            problems.push_back({.key = key, .message = where + "stdin file `" + written + "` does not exist"});
    }
}

/**
 * @brief Adds a problem for each scenario whose name an earlier scenario already uses.
 */
void ensureUniqueScenarioNames(const std::vector<Scenario>& scenarios, std::vector<Problem>& problems) {
    std::unordered_set<std::string> seen{};
    for (std::size_t i = 0; i < scenarios.size(); i++) {
        if (!seen.insert(scenarios[i].name).second)
            problems.push_back({
                .key = "scenarios[" + std::to_string(i) + "].name",
                .message = "two scenarios are named `" + scenarios[i].name + "`: each name must be unique",
            });
    }
}

Loaded load(const fs::path& file) {
    Loaded loaded{};

    auto result = cord::parseFile<ConfigFile>(file.string());
    for (const auto& d : result.diagnostics)
        loaded.problems.push_back(toProblem(d));
        
    ConfigFile cfg{};
    if (!result.get(cfg)) return loaded;
    
    // TODO(#10): check `version`
    // ensure cfg.version == config_version
    // empty loaded.problems and error out the version mismatch if needed then return

    const fs::path root = fs::absolute(file).parent_path();
    ExpandedSources expandedSources = expandSources(cfg.sources, root);
    for (const auto& e : expandedSources.errors)
        loaded.problems.push_back(toProblem(e));

    std::vector<fs::path> includes = resolveIncludes(cfg.includes, root, loaded.problems);
    resolveStdin(cfg.scenarios, root, loaded.problems);
    ensureUniqueScenarioNames(cfg.scenarios, loaded.problems);

    for (const auto& p : loaded.problems) {
        if (p.severity == Problem::Severity::Error)
            return loaded;
    }
    
    Project project{
        .root = root,
        .sources = expandedSources.files,
        .includes = includes,
        .flags = cfg.flags,
    };
    loaded.config = Config {
        .project = project,
        .scenarios = cfg.scenarios,
    };
    return loaded;
}

} // namespace breakit::config
