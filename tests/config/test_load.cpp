#include <algorithm>

#include <catch2/catch_test_macros.hpp>

#include "config/config.hpp"
#include "support/temp_dir.hpp"

using breakit::config::load;
using breakit::config::Loaded;
using breakit::config::Problem;
using breakit::test::TempDir;

namespace {

bool hasError(const Loaded& loaded, const std::string& key) {
    return std::ranges::any_of(loaded.problems, [&](const Problem& p) {
        return p.severity == Problem::Severity::Error && p.key == key;
    });
}

std::size_t errorCount(const Loaded& loaded) {
    return std::ranges::count_if(loaded.problems, [](const Problem& p) {
        return p.severity == Problem::Severity::Error;
    });
}

} // namespace

TEST_CASE("a minimal config loads, with defaults for what it leaves out", "[config][load]") {
    TempDir dir;
    dir.file("src/main.c");
    auto file = dir.file("breakit.cord", R"(
        version = 1
        sources = ["src/*.c"]
        scenarios = [{ name = "no args" }]
    )");

    auto loaded = load(file);

    REQUIRE(loaded.config.has_value());
    CHECK(loaded.config->project.root == dir.path());
    CHECK(loaded.config->project.sources == std::vector{dir.path() / "src/main.c"});
    CHECK(loaded.config->project.includes.empty());
    CHECK(loaded.config->project.flags.empty());
    REQUIRE(loaded.config->scenarios.size() == 1);
    CHECK(loaded.config->scenarios[0].name == "no args");
    CHECK(loaded.config->scenarios[0].args.empty());
    CHECK_FALSE(loaded.config->scenarios[0].stdin_path.has_value());
    CHECK(loaded.config->scenarios[0].expect_exit == 84);
    CHECK(loaded.config->scenarios[0].timeout == 3.0);
}

TEST_CASE("every key of a full config is read", "[config][load]") {
    TempDir dir;
    dir.file("src/main.c");
    dir.dir("include");
    dir.file("in.txt");
    auto file = dir.file("breakit.cord", R"(
        version = 1
        sources = ["src/*.c"]
        includes = ["include"]
        flags = ["-Wall", "-Wextra"]
        scenarios = [
            { name = "long", args = ["-l", "tests/dir"], stdin = "in.txt", expect_exit = 1, timeout = 5 },
        ]
    )");

    auto loaded = load(file);

    REQUIRE(loaded.config.has_value());
    CHECK(loaded.config->project.includes == std::vector{dir.path() / "include"});
    CHECK(loaded.config->project.flags == std::vector<std::string>{"-Wall", "-Wextra"});
    const auto& scenario = loaded.config->scenarios.at(0);
    CHECK(scenario.args == std::vector<std::string>{"-l", "tests/dir"});
    CHECK(scenario.stdin_path == (dir.path() / "in.txt").string());
    CHECK(scenario.expect_exit == 1);
    CHECK(scenario.timeout == 5.0);
}

TEST_CASE("paths are resolved against the config file's directory", "[config][load]") {
    TempDir dir;
    dir.file("project/src/main.c");
    dir.dir("project/include");
    auto file = dir.file("project/breakit.cord", R"(
        version = 1
        sources = ["src/*.c"]
        includes = ["include"]
        scenarios = [{ name = "no args" }]
    )");

    // The tests run from the build directory, so a path resolved against it would not exist.
    auto loaded = load(file);

    REQUIRE(loaded.config.has_value());
    CHECK(loaded.config->project.root == dir.path() / "project");
    CHECK(loaded.config->project.sources == std::vector{dir.path() / "project/src/main.c"});
    CHECK(loaded.config->project.includes == std::vector{dir.path() / "project/include"});
}

TEST_CASE("an includes entry that is not an existing folder is an error naming it", "[config][load]") {
    TempDir dir;
    dir.file("src/main.c");
    dir.dir("include");
    dir.file("notes.txt");
    auto file = dir.file("breakit.cord", R"(
        version = 1
        sources = ["src/*.c"]
        includes = ["include", "missing", "notes.txt"]
        scenarios = [{ name = "no args" }]
    )");

    auto loaded = load(file);

    CHECK_FALSE(loaded.config.has_value());
    CHECK(errorCount(loaded) == 2);
    CHECK(hasError(loaded, "includes[1]"));
    CHECK(hasError(loaded, "includes[2]"));
}

TEST_CASE("stdin is resolved against the config file's directory", "[config][load]") {
    TempDir dir;
    dir.file("project/src/main.c");
    dir.file("project/tests/in.txt");
    auto file = dir.file("project/breakit.cord", R"(
        version = 1
        sources = ["src/*.c"]
        scenarios = [{ name = "piped", stdin = "tests/in.txt" }]
    )");

    auto loaded = load(file);

    REQUIRE(loaded.config.has_value());
    CHECK(loaded.config->scenarios[0].stdin_path == (dir.path() / "project/tests/in.txt").string());
}

TEST_CASE("a stdin that is not an existing file is an error naming the scenario and the path", "[config][load]") {
    TempDir dir;
    dir.file("src/main.c");
    dir.dir("tests");
    auto file = dir.file("breakit.cord", R"(
        version = 1
        sources = ["src/*.c"]
        scenarios = [
            { name = "ok" },
            { name = "missing", stdin = "nope.txt" },
            { name = "folder", stdin = "tests" },
        ]
    )");

    auto loaded = load(file);

    CHECK_FALSE(loaded.config.has_value());
    CHECK(errorCount(loaded) == 2);
    REQUIRE(hasError(loaded, "scenarios[1].stdin"));
    REQUIRE(hasError(loaded, "scenarios[2].stdin"));
    auto missing = std::ranges::find(loaded.problems, "scenarios[1].stdin", &Problem::key);
    CHECK(missing->message.find("missing") != std::string::npos);
    CHECK(missing->message.find("nope.txt") != std::string::npos);
}

TEST_CASE("a scenario name used twice is an error on the second one", "[config][load]") {
    TempDir dir;
    dir.file("src/main.c");
    auto file = dir.file("breakit.cord", R"(
        version = 1
        sources = ["src/*.c"]
        scenarios = [
            { name = "long" },
            { name = "short" },
            { name = "long" },
        ]
    )");

    auto loaded = load(file);

    CHECK_FALSE(loaded.config.has_value());
    CHECK(errorCount(loaded) == 1);
    REQUIRE(hasError(loaded, "scenarios[2].name"));
    auto duplicate = std::ranges::find(loaded.problems, "scenarios[2].name", &Problem::key);
    CHECK(duplicate->message.find("long") != std::string::npos);
}

TEST_CASE("a sources entry that matches nothing is an error, and other checks still run", "[config][load]") {
    TempDir dir;
    auto file = dir.file("breakit.cord", R"(
        version = 1
        sources = ["src/*.c"]
        includes = ["missing"]
        scenarios = [{ name = "no args" }]
    )");

    auto loaded = load(file);

    CHECK_FALSE(loaded.config.has_value());
    CHECK(hasError(loaded, "sources"));
    CHECK(hasError(loaded, "includes[0]"));
}

TEST_CASE("a wrong type is an error with its position", "[config][load]") {
    TempDir dir;
    dir.file("src/main.c");
    auto file = dir.file("breakit.cord",
                         "version = 1\n"
                         "sources = [\"src/*.c\"]\n"
                         "scenarios = [{ name = \"no args\", timeout = \"five\" }]\n");

    auto loaded = load(file);

    CHECK_FALSE(loaded.config.has_value());
    REQUIRE(hasError(loaded, "scenarios[0].timeout"));
    auto problem = std::ranges::find(loaded.problems, "scenarios[0].timeout", &Problem::key);
    CHECK(problem->line == 3);
}

TEST_CASE("warnings don't block the config", "[config][load]") {
    TempDir dir;
    dir.file("src/main.c");
    auto file = dir.file("breakit.cord", R"(
        version = 1
        sources = ["src/*.c"]
        sourcse = ["oops"]
        scenarios = [{ name = "no args" }]
    )");

    auto loaded = load(file);

    REQUIRE(loaded.config.has_value());
    CHECK(std::ranges::any_of(loaded.problems, [](const Problem& p) {
        return p.severity == Problem::Severity::Warning && p.key == "sourcse";
    }));
}

TEST_CASE("a config file that can't be opened is an error", "[config][load]") {
    TempDir dir;

    auto loaded = load(dir.path() / "breakit.cord");

    CHECK_FALSE(loaded.config.has_value());
    CHECK(errorCount(loaded) == 1);
}
