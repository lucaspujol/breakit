# 0010. One format library for config and store

**Status:** Accepted

## Context
- The config file is read with [cord](https://github.com/louisbgl/cord) (`v2`).
- The results store (`.breakit/`, used by `again`) also needs a format.
- Using JSON for the store would add a second parsing library for one internal file.
- The store is written and read by breakit only. No other tool reads it yet.
- cord v2 ([`v2.0.0`](https://github.com/louisbgl/cord/releases/tag/v2.0.0))
  answers the open question ([#1](https://github.com/lucaspujol/breakit/issues/1)):
  - it has a serializer (write API);
  - it can represent a list of tables, e.g. `findings = [ { ... }, { ... } ]`;
  - a round trip (write then read) gives back the same values.
- cord round-trips flat and nested data (bool, int, float, string, optional,
  vector, struct), but not pointers or maps.

## Decision
Use cord for the store too. The store is a versioned cord document (see 0009)
holding a list of findings, one table per failure point.

## Consequences
- One dependency, one syntax across the project.
- No maps: findings are stored as a list, each carrying its failure point
  identity (`{function, call index, occurrence}`, see 0003). `again` rebuilds
  any lookup table in memory after reading.
- The store syntax now follows cord's syntax. breakit pins a cord release tag
  and bumps it on purpose; a cord change that alters the written output is a
  store version bump (0009).
- If a JSON consumer appears later (CI mode, HTML report, v4), an export command
  can produce JSON without changing the store.

## Alternatives rejected
- **Plain line format** (one finding per line, like the event protocol, 0005):
  no library, but a hand-written parser, and awkward once a finding holds nested
  data. It was the fallback if cord could not write.
- **JSON everywhere:** would replace cord for the config too, losing a format
  designed to be short and student-friendly.
- **JSON for the store only:** two libraries for two small files.
