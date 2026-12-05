# Architecture Decision Records

Short records of *why* breakit is built the way it is. The code says how; these say why.

- One decision per file, numbered, never renumbered.
- An accepted ADR is not edited silently: write a new one that supersedes it and update both statuses.
- Status values: `Proposed`, `Accepted`, `Superseded by NNNN`, `Rejected`.

| #    | Title                                                            | Status   |
|------|------------------------------------------------------------------|----------|
| 0001 | [breakit builds the project itself](0001-breakit-builds-the-project.md) | Accepted |
| 0002 | [Interception via preprocessor redirection](0002-interception-via-preprocessor.md) | Accepted |
| 0003 | [Failure point identity](0003-failure-point-identity.md)          | Accepted |
| 0004 | [A project has a list of scenarios](0004-scenario-list.md)        | Accepted |
| 0005 | [Runner ↔ runtime protocol](0005-runtime-protocol.md)             | Accepted |
| 0006 | [Runtime delivery: embedded sources, compiled separately](0006-runtime-delivery-hybrid.md) | Accepted |
| 0007 | [Module boundaries](0007-module-boundaries.md)                    | Accepted |
| 0008 | [The judge is a list of checks](0008-judge-as-check-list.md)      | Accepted |
| 0009 | [Every on-disk format is versioned](0009-versioned-formats.md)    | Accepted |
| 0010 | [One format library for config and store](0010-single-format-library.md) | Proposed |
| 0011 | [Lore and voice](0011-lore-and-voice.md)                          | Proposed |

## Template

```markdown
# NNNN. Title

**Status:** Proposed

## Context
What forces are at play. Facts, constraints, what hurts.

## Decision
What we do. One or two sentences, then bullets if needed.

## Consequences
What becomes easier, what becomes harder, what we now must watch.

## Alternatives rejected
- Option: why not.
```
