# 0011. Lore and voice

**Status:** Proposed (exploration, nothing decided)

## Context
- Other mutation testing tools I've found have some kind of lore to it: mutmut
  creates "little mutants" trying to survive your code; Cosmic Ray is (likely)
  named after the famous story of the Super Mario 64 "upwarp", caused by a cosmic
  ray flipping a bit in memory.
- breakit does something close to *poisoning*: the call still happens, but it
  returns something bad, and we watch how the program reacts.
- `breakit` is a good name, and `breakit again` reads very well.

## Direction explored
Poison / toxicology vocabulary for verdicts and commands. Here is an example
output (not a final decision) of what it *could* look like:

```
tox report: 52 exposure sites

 ✅ 41  immune
 💥  6  lethal    (crash)
 🤐  3  carrier   (error ignored)
 💧  2  residue   (leak on error)

patient zero: my_strdup()
5 lethal cases come from it
-> breakit autopsy 1
```

## Tensions to resolve before accepting
- **Plain language is non-negotiable.** "Carrier" and "residue" don't explain
  themselves to a first-year student. The plain meaning must always sit next to
  the lore term, as "(crash)" does above.
- **Calm, no-shame tone.** "Lethal" and "autopsy" are dramatic. Fine as flavour;
  a problem if they read as judging the student.
- **Name vs theme.** "breakit" is about breaking, not poisoning. Either the lore
  covers verbs and verdicts only, or the tool gets renamed. Undecided.
- "Immune" and "patient zero" fit well: patient zero is exactly root-cause grouping.

## Consequences (if accepted)
- All verdict labels and subcommand names live in one glossary, so the theme can
  change without touching logic.

## Alternatives
- Plain vocabulary only (handled / crash / ignored / leak).
- Another theme. Still open.

## Additional info
A story I found particularly fitting is the one of Mithridates VI, king of Pontus,
who was said to have built up an immunity to poisons by taking small doses of them
over time. However, the word "mithridate" or "mithri" is not widely known, and doesn't
sound particularly great or memorable. Would also be hard for French students to pronounce
the "th" too xD.