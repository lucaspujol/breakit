# 0001. breakit builds the project itself

**Status:** Accepted

## Context
- breakit needs specific compiler flags on every student source: `-g` for locations,
  `-include breakit.h` for interception.
- Student Makefiles are unreliable: missing `-g`, inconsistent flags, broken or
  missing rules, `-Werror` in odd places, inconsistent variable naming, etc.
- Users are beginners. Asking them to edit their Makefile for a tool is a wall.

## Decision
breakit compiles the student's sources itself, from the file list in a tool-specific config
file, with its own flags. The student's Makefile is never used.

## Consequences
- One command works on any project, regardless of the state of its Makefile.
- breakit controls every flag, so the injection layer can be added at build time.
- breakit must know the sources, include dirs and extra flags: the config file
  has to carry them, ideally with generated defaults.
- Projects needing unusual build steps (generated code, extra libs) need config
  support or are out of scope.

## Alternatives rejected
- **Run the student's `make` with injected `CFLAGS`:** many Makefiles ignore or
  override `CFLAGS`. Failures would look like breakit bugs. And as mentionned earlier,
  student's Makefiles are inconsistent and unreliable.
- **Work on a prebuilt binary only:** no control over `-g` or interception;
  forces a runtime-only approach (`LD_PRELOAD` as an alternative).
