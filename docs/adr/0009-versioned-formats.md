# 0009. Every on-disk format is versioned

**Status:** Accepted

## Context
- Three formats cross a boundary: the config file (student ↔ breakit), the event
  protocol (runtime ↔ runner, see 0005), and the results store (breakit today ↔
  breakit later, used by `again`).
- Students update breakit between two runs of `again`. Old results and old
  configs will meet new code.

## Decision
Each format carries an explicit version from its first release:
- config: `version = 1`
- protocol: `BREAKIT_PROTOCOL=1`
- store: `version = 1`

## Consequences
- breakit can detect an old format and either migrate it or say clearly what to
  do, instead of failing on a parse error.
- Bumping a version is a conscious act, tied to a changelog line.
- One extra key per file. The generated default config includes it.

## Alternatives rejected
- **Add versions when the first breaking change comes:** by then, unversioned
  files exist in the wild and must be guessed at.
