# 0008. The judge is a list of checks

**Status:** Accepted

## Context
- v0 verdicts only need the exit status: signal → 💥, timeout → ⏳, exit 0 → 🤐,
  expected code → ✅.
- Later verdicts need other evidence: leaks (allocation tracking or valgrind),
  short reads / `EINTR` (output must be *unchanged*, exit 0 is correct there),
  "not reached" (missing `injected` event, see 0005).
- A single `switch` on the exit status cannot express "exit 0 is right here".

## Decision
The judge runs an ordered list of independent checks over a `RunResult`. Each
check either returns a verdict with its evidence or passes. Which checks apply
depends on the injected fault.

## Consequences
- New verdicts land as new checks, not as a rewrite of the judge.
- Faults that are not errors (short reads) choose different checks, e.g.
  "output unchanged" instead of "exit code 84".
- Check order matters (a crash outranks a leak): it is explicit and tested.
- Each verdict carries the evidence the report needs to explain it.

## Alternatives rejected
- **One `switch` on exit status:** fine for v0, but the first non-error fault
  (short read) would force a redesign.
