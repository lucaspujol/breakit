# 0004. A project has a list of scenarios

**Status:** Accepted

## Context
- The record run only finds the fallible calls that the run actually reaches.
- `./my_ls` doesn't reach the `opendir` call, whereas `./my_ls -l dir` does.
  A single run caps the number of failure points breakit can test.
- Each run needs its own args, stdin, expected exit code and timeout.

## Decision
The config separates the **project** (sources, include dirs, flags: built once)
from a **list of scenarios** (how to run it). Each scenario goes through
record → plan → inject → judge on its own.

In cord v2:

```
scenarios = [
    { name = "no args", args = "" },
    { name = "long", args = "-l tests/dir" },
]
```

## Consequences
- Coverage of error paths grows with the scenarios the student writes. This
  mirrors how they already think about tests.
- Findings carry the scenario they come from. The same failure point reached by
  two scenarios is reported once, with both scenarios listed.
- Run count grows with scenarios × failure points: budget and progress bar must
  account for it.
- A generated default config holds one scenario with no args.

## Alternatives rejected
- **Single run per project for v0, list later:** the runner loop, the store and
  the report all assume "one run" and would need rewriting. A list of one costs
  nothing now.
