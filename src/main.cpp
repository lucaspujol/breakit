#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>
#include "clap.hpp"

// How a child process ended, as seen by the runner.
// NotRun means breakit itself failed (fork, exec...): it says nothing about the program.
struct Outcome {
    enum class Kind { Exited, Signaled, NotRun };

    Kind kind = Kind::NotRun;
    int exit_code = 0; // valid when kind == Exited
    int signal = 0;    // valid when kind == Signaled
    int error = 0;     // errno, valid when kind == NotRun
};

static Outcome run(std::vector<std::string> args, bool inject) {
    // The child reports an exec failure through this pipe. O_CLOEXEC closes it
    // on a successful exec, so the parent then reads 0 bytes.
    int pipefd[2];
    if (pipe2(pipefd, O_CLOEXEC) == -1)
        return {.kind = Outcome::Kind::NotRun, .error = errno};

    pid_t pid = fork();
    if (pid == -1) {
        int err = errno;
        close(pipefd[0]);
        close(pipefd[1]);
        return {.kind = Outcome::Kind::NotRun, .error = err};
    }

    if (pid == 0) {
        close(pipefd[0]);
        if (inject)
            setenv("BREAKIT_FAIL", "1", 1);
        else
            unsetenv("BREAKIT_FAIL"); // in case the user's shell has it set

        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        argv.push_back(nullptr);

        execvp(argv[0], argv.data());
        // Only reached if exec failed.
        int err = errno;
        write(pipefd[1], &err, sizeof(err));
        _exit(127);
    }

    close(pipefd[1]);
    int exec_err = 0;
    ssize_t n = read(pipefd[0], &exec_err, sizeof(exec_err));
    close(pipefd[0]);

    int status = 0;
    waitpid(pid, &status, 0);

    if (n == sizeof(exec_err))
        return {.kind = Outcome::Kind::NotRun, .error = exec_err};
    if (WIFSIGNALED(status))
        return {.kind = Outcome::Kind::Signaled, .signal = WTERMSIG(status)};
    return {.kind = Outcome::Kind::Exited, .exit_code = WEXITSTATUS(status)};
}

static std::string describe(const Outcome &outcome) {
    switch (outcome.kind) {
        case Outcome::Kind::Exited:
            return "exited with code " + std::to_string(outcome.exit_code);
        case Outcome::Kind::Signaled:
            return std::string("crashed (") + strsignal(outcome.signal) + ")";
        case Outcome::Kind::NotRun:
            return std::string("could not run: ") + std::strerror(outcome.error);
        }
    return "";
}

int main(int argc, char **argv) {
    clap::App app("breakit", "description");

    auto& help = app.flag("-h,--help", "Show this help message.");

    bool ok = app.parse(argc, argv);
    if (help) { std::cout << app.help();  return 0; }
    if (!ok)  { std::cerr << app.error(); return 1; }

    // command breakdown:
    // COMPILER -include BREAKIT_H SOURCE_FILES.C -o OUTPUT_BINARY
    Outcome build = run({"gcc", "-include", "include/breakit.h", "examples/test01.c", "include/breakit.c", "-o", "test01"}, false);
    if (build.kind != Outcome::Kind::Exited || build.exit_code != 0) {
        std::cerr << "build failed: " << describe(build) << "\n";
        return 1;
    }

    Outcome normal = run({"./test01"}, false);
    Outcome injected = run({"./test01"}, true);

    std::cout << "normal run:  " << describe(normal) << "\n";
    std::cout << "malloc fail: " << describe(injected) << "\n";

    return 0;
}
