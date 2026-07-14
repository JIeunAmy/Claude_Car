# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project overview

A Windows console application built with MSVC (Visual Studio project, no CMake/Makefile). It is an interactive
CLI ("자동차 조립 시뮬레이터" / car-assembly simulator) that walks the user through choosing a car type, engine,
brake system, and steering system, then validates whether the resulting combination is a legal build.

## Build system

This is a Visual Studio `.vcxproj` project (`Project2.vcxproj`), not CMake/Makefile-based. Build with MSBuild or
Visual Studio itself:

```powershell
msbuild Project2.vcxproj /p:Configuration=Debug /p:Platform=x64
msbuild Project2.vcxproj /p:Configuration=Release /p:Platform=x64
```

Configurations exist for `Debug`/`Release` × `Win32`/`x64`. Platform toolset is `v145`, language standard is
`stdcpp20`.

NuGet package restore is required before building — the project depends on `gmock` 1.11.0 (`packages.config`),
and MSBuild will fail the `EnsureNuGetPackageBuildImports` target if `..\packages\gmock.1.11.0\build\native\gmock.targets`
is missing:

```powershell
nuget restore Project2.sln
```

## Code architecture

See `docs/CodeArchitecture.md` for the `_DEBUG` dual-entry-point structure, the `Car.h`/`Car.cpp` business logic
split, the CLI state machine, and the part-compatibility rules. **`RULES.md` requires that file to be updated
whenever a refactor changes this structure** — read it before and after refactoring `Car.h`/`Car.cpp`/`assemble.cpp`.

## Testing

`CarTest.cpp` holds gtest/gmock cases exercising `Car.h`/`Car.cpp` directly (no console I/O involved), following
the plan in `docs/UnitTest.md` and the source-of-truth spec in `docs/requirement.md`. Tests reset the global
`stack` per case (`ResetStack()`) and capture stdout via `testing::internal::CaptureStdout()`/`GetCapturedStdout()`
with `testing::HasSubstr(...)` assertions, matching the existing style in the file.

Run tests by building `Debug|x64` and executing the resulting exe — see Build system above; the Debug `main()`
runs `RUN_ALL_TESTS()` and prints gtest's `[ RUN ]`/`[ OK ]`/`PASSED` output to the console.

**Encoding gotcha**: files containing Korean string literals (`assemble.cpp`, `Car.cpp`, `Car.h`, `CarTest.cpp`)
must be saved as UTF-8 **with BOM**. Without a BOM, MSVC misinterprets the file as codepage 949 and can fail with
`C2001`/`C1057` errors on multi-byte sequences that happen to look like escape characters. If a build fails this
way after editing one of these files, re-save it with a UTF-8 BOM.

## Subagents (`.claude/agents/`)

This repo defines three subagents for coordinating refactor/test work:

- **`orchestrator`**: delegates to `refactoring-agent` and `unittest-agent`, decides ordering, and verifies the
  result by building and running the test suite itself. Use it for multi-step requests that span both refactoring
  and test changes.
- **`refactoring-agent`**: restructures `Car.h`/`Car.cpp`/`assemble.cpp` (e.g. reducing reliance on the global
  `stack` array, cleaning up magic numbers, improving extensibility) without changing behavior. Does not write
  tests itself.
- **`unittest-agent`**: writes/maintains gtest cases in `CarTest.cpp` against `docs/requirement.md` and
  `docs/UnitTest.md`, and updates test call sites when `refactoring-agent` changes function signatures.

## Notes for making changes

- All user-facing strings are Korean; keep new strings consistent with the existing tone/phrasing.
- `stack` is a fixed-size global array (`int stack[10]`) indexed by `QuestionType`; if adding new question types,
  ensure the array stays large enough.
- Input validation ranges (e.g. `answer >= 1 && answer <= 3`) are duplicated per step in the `main` loop — new
  question types need their own range check added in the same style.
- If you add/remove `.cpp`/`.h` files, register them in both `Project2.vcxproj` (`ClCompile`/`ClInclude`) and
  `Project2.vcxproj.filters` — MSBuild won't pick them up otherwise.
