# RULES.md

Rules that apply to every change in this repository, human or agent-authored.

## Keep `docs/CodeArchitecture.md` in sync with the code

Whenever a refactor changes `Car.h`, `Car.cpp`, or `assemble.cpp` — new/removed functions, changed responsibilities,
a different entry-point split, changed compatibility rules, etc. — **update `docs/CodeArchitecture.md` in the same
change** so it always describes the code exactly as it currently is. Do not defer this to a follow-up change.

This applies in particular to `refactoring-agent` (see `.claude/agents/refactoring-agent.md`): every refactoring
task must end with `docs/CodeArchitecture.md` reflecting the new structure, not the pre-refactor one.

**Why:** `docs/CodeArchitecture.md` is the architecture reference `CLAUDE.md` points future work at. A stale
architecture doc is worse than no doc — it actively misleads whoever reads it next.

**How to apply:** before finishing any refactor, diff what changed against `docs/CodeArchitecture.md` and update
every section that's now inaccurate (file/function names, responsibilities, diagrams, compatibility rules). If a
refactor doesn't touch `Car.h`/`Car.cpp`/`assemble.cpp` structure (e.g. a pure test-only change), this rule doesn't
apply.
