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

## Architecture: single file, dual entry point via `_DEBUG`

`assemble.cpp` contains **two entirely separate `main()` implementations** selected at compile time by `#ifdef _DEBUG`:

- **Debug build** (`_DEBUG` defined): compiles a minimal GoogleMock/GoogleTest runner (`testing::InitGoogleMock()`
  + `RUN_ALL_TESTS()`). No test cases are defined in this file currently — tests would need to be added elsewhere
  in the project for this path to do anything.
- **Release build** (`_DEBUG` not defined): compiles the actual interactive car-assembly CLI program.

Because of this split, **the interactive program only runs in Release builds**; running the Debug build just
invokes the (currently empty) gmock test runner.

### CLI program structure (Release path)

The program is a single state machine driven by an `enum QuestionType` (`CarType_Q → Engine_Q → brakeSystem_Q →
SteeringSystem_Q → Run_Test`) and a `step` variable in `main`'s loop:

- Each step prints a prompt (in Korean) and reads a line via `fgets`, strips the newline, and parses it as an
  integer with `strtol`.
- Answers are validated per-step (valid ranges differ per question) and stored into a global `int stack[10]`
  array indexed by the `QuestionType` enum value.
- Answering `0` navigates back a step (or restarts from `Run_Test` back to `CarType_Q`); typing `exit` quits the
  loop entirely.
- Once all four choices are made, `Run_Test` offers `RUN` (calls `runProducedCar()`) or `Test` (calls
  `testProducedCar()`).

### Compatibility rules (business logic)

Both `isValidCheck()`/`runProducedCar()` and `testProducedCar()` independently re-implement the same set of
incompatible part combinations (duplicated logic — if you change one, check the other):

- Sedan + Continental brakes → invalid
- SUV + Toyota engine → invalid
- Truck + WIA engine → invalid
- Truck + Mando brakes → invalid
- Bosch brakes + non-Bosch steering → invalid

`runProducedCar()` additionally treats engine choice `4` ("고장난 엔진" / broken engine) as a special case that
prevents the car from moving even when the combination is otherwise "valid".

## Notes for making changes

- All user-facing strings are Korean; keep new strings consistent with the existing tone/phrasing.
- `stack` is a fixed-size global array (`int stack[10]`) indexed by `QuestionType`; if adding new question types,
  ensure the array stays large enough.
- Input validation ranges (e.g. `answer >= 1 && answer <= 3`) are duplicated per step in the `main` loop — new
  question types need their own range check added in the same style.
