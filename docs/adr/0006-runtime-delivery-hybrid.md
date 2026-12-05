# 0006. Runtime delivery: embedded sources, compiled separately

**Status:** Accepted

## Context
- The runtime (`breakit.h` + `breakit.c`) must be compiled and linked into the
  student's binary. Two questions: *when* it is compiled, and *with which flags*.
- `breakit.h` must exist on disk anyway, for `-include` (0002). So "find runtime
  files on disk" has to be solved whatever we pick.
- Student flags (`-Werror`, `-Wpedantic`, odd `-std=`) must never break
  breakit's own code, and students must not see warnings for code they didn't write.

## Decision
- `breakit.h` and `breakit.c` are embedded as strings inside the breakit binary.
- At build time they are written to `.breakit/runtime/`.
- `breakit.c` is compiled in its own compiler call, with breakit's fixed flags,
  into `runtime.o`, then linked with the student's objects.

## Consequences
- No install layout, no path lookup: the binary is self-contained and can be moved.
- The runtime always matches the student's compiler and architecture.
- Student flags never touch `breakit.c`. They still apply to `breakit.h`, since it
  is included in their files: the header must stay warning-free under strict flags.
- One extra small compile per build. Cacheable.
- The CMake build needs a step that turns the runtime sources into a C++ string.

## Alternatives rejected
- **Prebuilt `libbreakit_rt.a`:** fixed flags, but the `.a` must be found at run
  time (install prefix or path next to the executable). Moving the binary breaks it.
- **Compile `breakit.c` in the same command as student sources (PoC style):**
  simplest, but student flags apply and their `-Werror` can fail on our code.
