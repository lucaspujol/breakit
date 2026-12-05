# 0007. Module boundaries

**Status:** Accepted

## Context
- The roadmap adds libc families, Criterion mode, other backends and HTML
  reports. Each should land in one module, not ripple through all of them.
- Two people work on the code in parallel: modules need clear ownership lines.

## Decision
Pipeline: `build (once) → per scenario: record → plan → inject → judge → store → report`.
Stages exchange plain data types: `Project`, `Scenario`, `CallSite`,
`FailurePoint`, `Fault`, `RunResult`, `Finding`.

| Module      | Responsibility                                        | May know about       |
|-------------|-------------------------------------------------------|----------------------|
| `cli`       | parse commands, wire the pipeline                     | all modules          |
| `config`    | file → `Project` + `Scenario[]`, defaults, validation | cord-cpp             |
| `build`     | `Project` → binary in `.breakit/build/`               | interception backend |
| `runtime/`  | C injection layer linked into the target              | `protocol` only      |
| `protocol`  | event format, env var names (shared C / C++)          | nothing              |
| `process`   | spawn, env, stdin, capture, timeout, wait             | POSIX only           |
| `faults`    | table of fallible functions and failure modes         | nothing              |
| `planner`   | record events → `FailurePoint[]`                      | `faults`             |
| `judge`     | `RunResult` → verdict                                 | nothing              |
| `store`     | findings ↔ `.breakit/`                                | data types           |
| `report`    | findings → terminal                                   | data types           |

## Consequences
- A new libc family touches `faults` and `runtime/` only.
- A new backend (0002 alternatives) touches `build` and `runtime/` only.
- A new output format touches `report` only.
- No `Interceptor` interface yet: only `build` knows the backend, so it can be
  extracted when a second backend actually exists.

## Alternatives rejected
- **Fewer, bigger modules (e.g. one "engine"):** faster to start, but every
  roadmap step would reopen the same file.
- **Plugin system:** no second implementation of anything exists yet.
