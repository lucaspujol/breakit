# 0003. Failure point identity

**Status:** Accepted

## Context
- A failure point is "this call, the Nth time it runs". It needs an identity
  that the record run and the inject run agree on.
- `breakit again` reruns only what failed last time. Between the two, the student
  edits code. Lines above a call shift, so `file:line` changes.
- A global "Nth fallible call" counter breaks as soon as any earlier call is
  added or removed.

## Decision
A failure point is identified by `{function name, call index within that
function, occurrence}`. `file:line` is kept for display only.

## Consequences
- Edits outside a function, or below a call inside it, keep its identity stable,
  so `again` can still match old findings to new runs.
- Adding a call *before* another one in the same function shifts its index. That
  is accepted: `again` then reports it as new, not as wrongly fixed.
- The runtime must count calls per function. `__func__` (see 0002) makes that cheap.
- Two functions with the same name (`static` in two files) need the file name as
  a tiebreaker.

## Alternatives rejected
- **`file:line`:** shifts on any edit above it.
- **Global call counter:** shifts on any change anywhere before it.
- **Hash of the call's source text:** survives moves, but breaks on trivial edits
  of the line and is hard to explain to a student.
