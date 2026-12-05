# 0005. Runner ↔ runtime protocol

**Status:** Accepted

## Context
- The runner (C++) must tell the runtime (C, inside the student's program) what
  to do, and receive back what happened.
- The student's program is untrusted and buggy by design: it may crash mid-write,
  close every fd, or `dup2` over low fds.
- Backends may change later (0002). The protocol must not depend on one.

## Decision
- **Runner → runtime:** environment variables: `BREAKIT_PROTOCOL` (version),
  `BREAKIT_MODE` (`record` | `inject`), `BREAKIT_TARGET` (failure point, see
  0003), `BREAKIT_FAULT` (which failure to inject).
- **Runtime → runner:** a log file whose path is in `BREAKIT_LOG`. Opened
  lazily with `O_APPEND | O_CLOEXEC`. One text line per event, written with a
  raw `write()`, never stdio.
- In inject mode the runtime emits an `injected` event when the fault fires.

## Consequences
- Students closing or reusing fds cannot break the channel: the runtime opens
  the file itself.
- Raw `write()` means no buffered event is lost when the program crashes.
- Text lines are easy to debug by hand (`cat` the log) and easy to version.
- No `injected` event means the target was never reached: the verdict is "not
  reached", not ✅. This catches non-deterministic programs.
- One file per run: the runner must create and clean them up.

## Alternatives rejected
- **Inherited fd (`BREAKIT_FD=3`):** fastest, but breaks when the student closes
  or `dup2`s fds. Common enough in Epitech projects.
- **Parse stderr:** mixes with the student's own output, which we also need intact.
- **Binary format:** faster, but harder to debug and version. Not a bottleneck.
