# CLAUDE.md — breakit (working name)

> Baseline document. Expected to change.
> If code and this file disagree, ask before "fixing" either one.

## Pitch
**gcovr tells you your code ran. breakit tells you your code survives.**

breakit is a fault-injection tool for C (and later C++) programs. It systematically
makes things fail (`malloc` returns NULL, `open` fails, `read` returns fewer bytes
than expected...), then checks that the program handles each failure properly:
no crash, no silent success, no leak, and the expected exit code.

## Problem
- Coverage numbers are easy to game, and AI-generated tests make that worse: high
  coverage, zero real checks.
- Students almost never test their error paths, even though Epitech requires
  handling failing syscalls and exiting with 84.
- Existing tools (Mull, libfiu, `strace -e inject`) are powerful but built for
  experienced engineers: heavy setup, raw output, jargon.

## Target
- **Primary:** Epitech 1st and 2nd year students working on C projects.
- **In scope now:** non-interactive, terminal programs (my_ls, get_next_line-style
  code, small CLI tools). Input comes from argv, files, or a redirected stdin.
- **Out of scope for now:** interactive programs (minishell) and graphical ones
  (CSFML). Revisit after v1.
- Users are beginners: they have never used gdb, valgrind, sanitizers or CI.
  **Assume no tooling knowledge.**
- Environment: Linux. Criterion for unit tests.

## Goal
A tool a 1st-year student can run with **one command** and come away with clear,
fixable, educational findings. The tool teaches; it does not grade.

## Decisions taken
- **breakit builds the project itself.** Student Makefiles are not reliable
  enough to depend on (missing `-g`, inconsistent flags, broken rules). breakit
  compiles the sources with its own flags, which also lets it add its injection
  layer at build time.
- **Build config file:** the project describes its sources (and later args,
  stdin, expected exit code) in a small config file, parsed with
  [cord-cpp](https://github.com/louisbgl/cord-cpp) (branch `v2`). Aim for a file
  so short that a sensible default can be generated for the student.
- **Only the student's own calls are failed.** Calls made inside libc or other
  third-party code (e.g. `printf` allocating internally) must never be failed or
  reported. How to enforce this is open (see below).
- **Leaks are first-class findings.** At Epitech a leak counts as a defect even
  on the error path just before `exit(84)`. 💧 is reported with the same weight as
  the other verdicts.
- **Front end:** C++20 + CMake. CLI parsing with the vendored `clap.hpp`.

## Core concepts
- **Failure point:** a call that can fail, identified by its call site plus an
  occurrence index. It is never identified by a global "Nth call" counter.
- **Pipeline:** `build → record → plan → inject → judge`
  1. **Build:** compile the student's sources with breakit's flags and injection
     layer.
  2. **Record:** run once normally and log every fallible call and where it happens.
  3. **Plan:** for each failure point, choose realistic failures to inject.
  4. **Inject:** rerun, failing one point at a time.
  5. **Judge:** classify the outcome.
- **Verdicts:**
  - ✅ handled: clean exit with the expected code (84 by default)
  - 💥 crash: signal such as SIGSEGV or SIGABRT
  - 🤐 ignored: exit 0 despite the failure
  - 💧 leak: memory or file descriptors not released, error path included
  - ⏳ hang: timeout
- **Root-cause grouping:** findings that come from the same function or wrapper
  are grouped together, e.g. "fix `my_strdup()` once".

## Architecture shape (not final)
- **Front end:** a C++ CLI that builds the target, drives the runs, stores
  results and renders reports.
- **Injection layer:** small C code linked into or loaded by the target. It must
  expose a C ABI and stay minimal.
- **Runner ↔ injection layer protocol:** keep it dumb and backend-agnostic, e.g.
  the injection layer reads which point to fail from an env var and writes
  events (one per line) to a file descriptor given by the runner.
- Fault models are declarative data, not hardcoded logic, so that any library
  can be described later.
- Module boundaries: CLI / config / build / runner / injection / judge / report.

## UX principles (non-negotiable)
- One command: `breakit` in the project root (reads the config file), or
  `breakit ./my_program args` once the binary exists.
- Plain language by default: say "memory ran out", not `ENOMEM`. Raw details go
  behind `--details`.
- Every finding answers: **what we broke, what happened, where, why it matters,
  how to recheck it**.
- Findings are shown like compiler errors: the source snippet plus a caret.
- Show only the user's code; hide libc and third-party frames.
- Give hints, not fixes. Never generate the fix for the student.
- Show a progress bar, not a wall of logs. The summary fits on one screen.
- Fast feedback loop: `breakit again` reruns only what failed and shows what got
  fixed.
- Tone is calm and honest: no shame, no blocking.

### Target output (sketch)
```
52 failure points tested
 ✅ 41  handled correctly
 💥  6  crash
 🤐  3  error ignored (exit 0)
 💧  2  leak on error
Top fix: my_strdup() — 5 crashes come from it.
→ breakit show 1
```

## Roadmap (rough)
- **PoC:** compile `examples/test01.c` with the injection layer, run it once
  normally and once with its `malloc` failing, print the two outcomes.
- **v0:** `malloc` family only; build from config; record → inject → judge;
  crash and exit-84 verdicts; basic terminal report.
- **v1:** more of libc (`open`, `read`, `write` including short reads/writes,
  `close`); leak and fd tracking; root-cause grouping; `show` / `check` /
  `again`.
- **v2:** Criterion mode (run per test), "error-path coverage" metric,
  deterministic replay.
- **v3:** declarative fault specs for any library; fork-based exploration in a
  single run.
- **v4:** C++ mode (`operator new` throws `bad_alloc`, exception-safety checks);
  HTML report; CI mode; interactive/graphical programs.

## Non-goals (for now)
- Competing with Mull on source-level mutation testing.
- Windows/macOS support.
- Generating tests or fixes automatically.
- Any AI features.

## Open decisions
Keep this list current. Move an item to "Decisions taken" once settled.

1. **How to intercept only the student's calls.** Candidates:
   - **A. Preprocessor redirection:** compile with `-include breakit.h`, where
     the header maps `malloc(...)` to `breakit_malloc(..., __FILE__, __LINE__)`.
     This is the "text replace" idea done by the compiler instead of rewriting
     files. Exact call site for free, libc untouched. Misses `&malloc` used as a
     function pointer and code not compiled by breakit.
   - **B. Linker wrapping:** `-Wl,--wrap=malloc`. Only references from the
     student's object files are redirected, libc's internal calls are not.
     Call site needs `__builtin_return_address` plus debug info (`-g`).
   - **C. `LD_PRELOAD` shim:** catches everything, so it must filter by caller
     address using debug info. Most general, most work (`dlsym` bootstrap,
     filtering).
2. **Failure point identity stable across edits.** `file:line` shifts when the
   student edits code above it, which breaks `again`. Candidate: function name +
   call index within the function, with `file:line` for display only.
3. **Which frame to blame.** With wrappers like `my_strdup`, the direct caller is
   the wrapper. Report the wrapper, the caller, or both (needs the user-code
   stack)?
4. **Short reads/writes and `EINTR`.** These are not errors: correct code
   retries and exits 0 with unchanged output. They need an "output unchanged"
   check instead of the exit-84 rule.
5. **Number of runs.** A call site in a loop can produce thousands of
   occurrences. v0 candidate: fail only the first occurrence of each call site.
6. **Leak detection mechanism.** Own allocation tracking in the injection layer,
   or run under valgrind / LeakSanitizer?
7. **Config file contents and defaults:** sources, include dirs, flags, args,
   stdin, expected exit code, timeout.
8. **Score vs counts.** Show "41/52 handled" or only counts?
9. **Legitimate failures,** e.g. failing at startup then exiting 84 must count
   as ✅.
10. **Binary, Criterion tests, or both** as the v1 target.

## Working with me (Lucas)
- I want to **learn while building**. Explain the reasoning and walk me through
  steps; don't dump large blocks of code.
- Before any non-trivial design decision, propose 2–3 options with trade-offs and
  let me choose.
- Keep the code clean and object-oriented with clear module boundaries.
- Keep answers dense and direct, with no filler.
