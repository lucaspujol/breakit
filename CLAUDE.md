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
- Users are beginners: they know valgrind basics, but have never used gdb,
  sanitizers or CI. **Assume no tooling knowledge** beyond that.
- Environment: Linux. Criterion for unit tests.

## Goal
A tool a 1st-year student can run with **one command** and come away with clear,
fixable, educational findings. The tool teaches; it does not grade.

## Decisions taken
The *why* of each decision lives in an ADR in [`docs/adr/`](docs/adr/README.md).
Accepted ADRs are never edited silently: write a new one that supersedes them.

- **breakit builds the project itself** ([0001](docs/adr/0001-breakit-builds-the-project.md)). Student Makefiles are not reliable
  enough to depend on (missing `-g`, inconsistent flags, broken rules). breakit
  compiles the sources with its own flags, which also lets it add its injection
  layer at build time.
- **Build config file:** the project describes its sources (and later args,
  stdin, expected exit code) in a small config file, parsed with
  [cord](https://github.com/louisbgl/cord) (`v2`, pinned to a release tag). Aim for a file
  so short that a sensible default can be generated for the student.
  A scenario's `args` is a list, one argument per item
  (`args = ["-l", "tests/dir"]`): no shell-style splitting, no quoting rules.
- **Only the student's own calls are failed.** Calls made inside libc or other
  third-party code (e.g. `printf` allocating internally) must never be failed or
  reported. Enforced by preprocessor redirection: `-include breakit.h` maps each
  fallible call to a wrapper that gets `__FILE__`, `__LINE__`, `__func__`
  ([0002](docs/adr/0002-interception-via-preprocessor.md)).
- **Failure point identity:** `{function, call index in function, occurrence}`;
  `file:line` is display only ([0003](docs/adr/0003-failure-point-identity.md)).
- **Scenario list:** the config holds one project (sources, flags) and a list of
  scenarios (args, stdin, expected exit, timeout)
  ([0004](docs/adr/0004-scenario-list.md)).
- **Protocol:** env vars runner → runtime; a log file (`BREAKIT_LOG`, raw
  `write()`, one event per line) runtime → runner; an `injected` event proves the
  target was reached ([0005](docs/adr/0005-runtime-protocol.md)).
- **Runtime delivery:** runtime sources embedded in the binary, written to
  `.breakit/runtime/`, `breakit.c` compiled separately with breakit's flags
  ([0006](docs/adr/0006-runtime-delivery-hybrid.md)).
- **Module boundaries:** see Architecture below
  ([0007](docs/adr/0007-module-boundaries.md)).
- **Judge = ordered list of checks,** not one switch
  ([0008](docs/adr/0008-judge-as-check-list.md)).
- **Every format is versioned:** config, protocol, store
  ([0009](docs/adr/0009-versioned-formats.md)).
- **Leaks are first-class findings.** At Epitech a leak counts as a defect even
  on the error path just before `exit(84)`. 💧 is reported with the same weight as
  the other verdicts.
- **Results store:** a cord document under `.breakit/`, same library as the
  config: a versioned list of findings
  ([0010](docs/adr/0010-single-format-library.md)).
- **Front end:** C++20 + CMake. CLI parsing with the vendored `clap.hpp`.

## Core concepts
- **Failure point:** a call that can fail, identified by function, call index
  within it, and occurrence. Never by a global "Nth call" counter.
- **Pipeline:** `build (once) → per scenario: record → plan → inject → judge → store → report`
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
- **Runner ↔ injection layer protocol:** dumb and backend-agnostic: env vars in,
  one event per line out to a log file (see 0005).
- Fault models are declarative data, not hardcoded logic, so that any library
  can be described later.
- Modules: `cli`, `config`, `build`, `runtime/` (C), `protocol`, `process`,
  `faults`, `planner`, `judge`, `store`, `report`. Stages exchange plain types
  (`Project`, `Scenario`, `CallSite`, `FailurePoint`, `Fault`, `RunResult`,
  `Finding`).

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

1. **Which frame to blame.** With wrappers like `my_strdup`, the direct caller is
   the wrapper. Report the wrapper, the caller, or both (needs the user-code
   stack)?
2. **Short reads/writes and `EINTR`.** These are not errors: correct code
   retries and exits 0 with unchanged output. They need an "output unchanged"
   check instead of the exit-84 rule (the mechanism is settled by 0008).
3. **Number of runs.** A call site in a loop can produce thousands of
   occurrences. v0 candidate: fail only the first occurrence of each call site.
4. **Leak detection mechanism.** Own allocation tracking in the runtime (every
   libc allocator like `strdup`/`getline` must then be wrapped), valgrind
   (students already read its output), or LeakSanitizer (ignores memory still
   reachable at exit)?
5. **Config file details:** exact key names and defaults; how much of it
   `breakit init` can generate.
6. **`breakit ./my_program args` without a config:** find the sources
   automatically, or require a config?
7. **Lore and voice:** poison vocabulary or plain words
   ([0011](docs/adr/0011-lore-and-voice.md), Proposed).
8. **Score vs counts.** Show "41/52 handled" or only counts?
9. **Legitimate failures,** e.g. failing at startup then exiting 84 must count
   as ✅.
10. **Binary, Criterion tests, or both** as the v1 target.

## Project tracking and workflow
- Board: [GitHub project "breakit"](https://github.com/users/lucaspujol/projects/5).
  Milestones `v0`, `v1`. Epics (label `epic`) parent the sub-issues for one module.
- Labels: `area:<module>` for the module, `epic`, `decision` (an open question
  that ends in an ADR). Issue types (Feature / Task / Bug) give the kind.
- Work happens on a branch created from an issue (`gh issue develop <n> --checkout`).
- `main` is protected: no direct pushes. PRs are squash-merged only, and the
  branch is deleted on merge.

## Working with me (Lucas)
- I want to **learn while building**. Explain the reasoning and walk me through
  steps; don't dump large blocks of code.
- Before any non-trivial design decision, propose 2–3 options with trade-offs and
  let me choose.
- Keep the code clean and object-oriented with clear module boundaries.
- Keep answers dense and direct, with no filler.
