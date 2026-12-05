# 0002. Interception via preprocessor redirection

**Status:** Accepted

## Context
- Only the student's own calls may be failed. Calls made inside libc (for example, `printf`
  allocating memory internally) must never be failed or reported.
- Each failure needs an exact call site to show like a compiler error.
- breakit already builds the project (0001), so it controls compilation.

## Decision
Compile every student source with `-include breakit.h`. The header maps each
fallible function to a wrapper that also receives the call site:
`malloc(n)` becomes `breakit_malloc(n, __FILE__, __LINE__, __func__)`.

As of v0, only malloc is poisoned. This will be expanded in the future, see other
decision files.

## Consequences
- Exact `file`, `line` and `function` for free, no debug-info parsing.
- libc is never touched: its internal calls are not redirected.
- Only code compiled by breakit is covered. Prebuilt libs are not.
- `&malloc` used as a function pointer is missed. Rare in student code.
- **Risk: system headers.** A header included after `breakit.h` that redeclares
  `malloc` (e.g. `<malloc.h>`) gets the macro expanded and fails to compile.
  `breakit.h` must include the relevant system headers *before* its `#define`s.
- **Risk: libc allocators.** `strdup`, `getline`, `asprintf` allocate inside libc.
  They are failure points themselves and must be wrapped too, or allocation
  tracking sees frees of unknown pointers.

## Alternatives rejected
- **Linker wrapping (`-Wl,--wrap=malloc`):** also student-only, catches function
  pointers, but the call site needs `__builtin_return_address` plus `-g` and
  address-to-line resolution. More machinery for v0.
- **`LD_PRELOAD` shim:** catches everything, so every call must be filtered by
  caller address using debug info, plus a `dlsym` bootstrap. Most general, most
  work. Kept as a possible later backend for prebuilt binaries.
