# 0010. One format library for config and store

**Status:** Proposed

## Context
- The config file is read with [cord-cpp](https://github.com/louisbgl/cord-cpp) (`v2`).
- The results store (`.breakit/`, used by `again`) also needs a format.
- Using JSON for the store would add a second parsing library for one internal file.
- The store is written and read by breakit only. No other tool reads it yet.

## Decision (proposed)
Use cord for the store too, if cord v2 can **write** (serialize) documents and
represent a list of records (one finding per failure point).
Fallback if it cannot: a plain line-based format, one finding per line, like the
event protocol (0005). No library needed.

## Open question
Does cord v2 support serialization and lists of tables?

## Consequences
- One dependency, one syntax across the project.
- If a JSON consumer appears later (CI mode, HTML report, v4), an export command
  can produce JSON without changing the store.

## Alternatives
- **JSON everywhere:** would replace cord for the config too, losing a format
  designed to be short and student-friendly.
- **JSON for the store only:** two libraries for two small files.
