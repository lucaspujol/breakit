#include <catch2/catch_test_macros.hpp>

#include "config/sources.hpp"
#include "support/temp_dir.hpp"

using breakit::config::expandSources;
using breakit::config::SourceError;
using breakit::test::TempDir;

TEST_CASE("a glob expands to every .c file in the directory, sorted", "[config][sources]") {
    TempDir dir;
    dir.file("src/main.c");
    dir.file("src/b.c");
    dir.file("src/a.c");
    dir.file("src/a.h");

    auto result = expandSources({"src/*.c"}, dir.path());

    REQUIRE(result.errors.empty());
    REQUIRE(result.files == std::vector{dir.path() / "src/a.c", dir.path() / "src/b.c", dir.path() / "src/main.c"});
}

TEST_CASE("a plain path is kept when the file exists", "[config][sources]") {
    TempDir dir;
    dir.file("main.c");

    auto result = expandSources({"main.c"}, dir.path());

    REQUIRE(result.errors.empty());
    REQUIRE(result.files == std::vector{dir.path() / "main.c"});
}

TEST_CASE("relative entries start from base, not from the current directory", "[config][sources]") {
    TempDir dir;
    dir.file("project/src/a.c");

    auto result = expandSources({"src/*.c"}, dir.path() / "project");

    REQUIRE(result.errors.empty());
    REQUIRE(result.files == std::vector{dir.path() / "project/src/a.c"});
}

TEST_CASE("absolute entries are kept as they are", "[config][sources]") {
    TempDir dir;
    dir.file("lib/a.c");
    TempDir other;

    auto result = expandSources({(dir.path() / "lib/*.c").string()}, other.path());

    REQUIRE(result.errors.empty());
    REQUIRE(result.files == std::vector{dir.path() / "lib/a.c"});
}

TEST_CASE("wildcards work in directory segments", "[config][sources]") {
    TempDir dir;
    dir.file("src/io/read.c");
    dir.file("src/str/dup.c");
    dir.file("src/top.c");

    auto result = expandSources({"src/*/*.c"}, dir.path());

    REQUIRE(result.errors.empty());
    REQUIRE(result.files == std::vector{dir.path() / "src/io/read.c", dir.path() / "src/str/dup.c"});
}

TEST_CASE("files matched by several entries appear once", "[config][sources]") {
    TempDir dir;
    dir.file("src/a.c");
    dir.file("src/b.c");

    auto result = expandSources({"src/*.c", "src/a.c", "./src/a.c"}, dir.path());

    REQUIRE(result.errors.empty());
    REQUIRE(result.files == std::vector{dir.path() / "src/a.c", dir.path() / "src/b.c"});
}

TEST_CASE("hidden files are not matched by a wildcard", "[config][sources]") {
    TempDir dir;
    dir.file("src/.hidden.c");
    dir.file("src/a.c");

    auto result = expandSources({"src/*.c"}, dir.path());

    REQUIRE(result.files == std::vector{dir.path() / "src/a.c"});
}

TEST_CASE("an entry that matches nothing is an error naming it", "[config][sources]") {
    TempDir dir;
    dir.file("src/a.c");

    auto result = expandSources({"src/*.c", "lib/*.c", "missing.c"}, dir.path());

    REQUIRE(result.files == std::vector{dir.path() / "src/a.c"});
    REQUIRE(result.errors.size() == 2);
    CHECK(result.errors[0].pattern == "lib/*.c");
    CHECK(result.errors[0].kind == SourceError::Kind::NoMatch);
    CHECK(result.errors[1].pattern == "missing.c");
    CHECK(result.errors[1].kind == SourceError::Kind::NoMatch);
}

TEST_CASE("an entry that matches only non-.c files is an error", "[config][sources]") {
    TempDir dir;
    dir.file("include/a.h");
    dir.dir("src/sub.c");

    auto result = expandSources({"include/*", "src/*"}, dir.path());

    REQUIRE(result.files.empty());
    REQUIRE(result.errors.size() == 2);
}

TEST_CASE("** is reported as not supported yet", "[config][sources]") {
    TempDir dir;
    dir.file("src/deep/a.c");

    auto result = expandSources({"src/**/*.c"}, dir.path());

    REQUIRE(result.files.empty());
    REQUIRE(result.errors.size() == 1);
    CHECK(result.errors[0].kind == SourceError::Kind::Recursive);
}

TEST_CASE("an empty list gives no files and no errors", "[config][sources]") {
    TempDir dir;

    auto result = expandSources({}, dir.path());

    REQUIRE(result.files.empty());
    REQUIRE(result.errors.empty());
}
