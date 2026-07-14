# Code Architecture

> Kept in sync with the actual code by [[RULES.md]] — whenever a refactor changes `Car.h`/`Car.cpp`/`assemble.cpp`,
> this document must be updated in the same change so it never drifts from reality.

## Architecture: dual entry point via `_DEBUG`, logic split into `Car.h`/`Car.cpp`

`assemble.cpp` contains **two entirely separate `main()` implementations** selected at compile time by `#ifdef _DEBUG`:

- **Debug build** (`_DEBUG` defined): compiles a GoogleMock/GoogleTest runner (`testing::InitGoogleMock()` +
  `RUN_ALL_TESTS()`). The test cases live in `CarTest.cpp` (also `#ifdef _DEBUG`-guarded).
- **Release build** (`_DEBUG` not defined): compiles the actual interactive car-assembly CLI program.

Because of this split, **the interactive program only runs in Release builds**; the Debug build runs the gtest
suite instead and never shows the CLI menu.

The car-assembly business logic (`selectCarType`, `selectEngine`, `selectbrakeSystem`, `selectSteeringSystem`,
`isValidCheck`, `runProducedCar`, `testProducedCar`, plus the `QuestionType`/`CarType`/`Engine`/`brakeSystem`/
`SteeringSystem` enums and the global `int stack[10]`) lives in `Car.h`/`Car.cpp`, compiled unconditionally so
both the Debug (test) and Release (CLI) `main()` in `assemble.cpp` can use it via `#include "Car.h"`.

### CLI program structure (Release path)

The program is a single state machine driven by an `enum QuestionType` (`CarType_Q → Engine_Q → brakeSystem_Q →
SteeringSystem_Q → Run_Test`) and a `QuestionType step` variable in `main`'s loop (previously typed as plain
`int`; now type-safe). Two `constexpr QuestionType` constants, `FIRST_STEP` (= `CarType_Q`) and `LAST_STEP`
(= `Run_Test`), name the boundary steps explicitly instead of relying on the enum's declaration order via magic
comparisons like `step >= 1`; a `previousStep(QuestionType step)` helper (`static_cast<QuestionType>(step - 1)`,
since `QuestionType` is an unscoped enum and arithmetic on it yields an `int`) computes the "go back one step" case:

- Each step's prompt/menu text (in Korean) is looked up from a `kPrompts[]` table indexed by `QuestionType`
  instead of an if-else chain: each entry is a `PromptTable { const char* const* lines; size_t count; }` pointing
  at a per-step array of string literals (`kCarTypePrompt`, `kEnginePrompt`, `kBrakeSystemPrompt`,
  `kSteeringSystemPrompt`, `kRunTestPrompt`), built via the `PROMPT_TABLE_ENTRY` helper macro. The `CarType_Q`
  entry's array also holds the ASCII-art car drawing as its first lines, so printing a step is a single loop
  (`for line in kPrompts[step].lines: printf("%s", line)`) with no per-step branching. Adding a new `QuestionType`
  only requires adding a new prompt array and a new `kPrompts[]` entry in the same position as the enum value.
- The loop then reads a line via `fgets`, strips the newline, and parses it as an integer with `strtol`.
- Answers are validated per-step through a `kValidationRules[]` table indexed by `QuestionType`, instead of an
  if-else chain: each entry is a `ValidationRule { int min; int max; const char* errorMessage; }`. A single
  `validateAnswer(step, answer)` helper looks up the rule for the current step, checks `answer` is within
  `[min, max]`, and on failure prints the step's error message, delays 800ms, and returns `true` so the caller can
  `continue` the loop. Adding a new `QuestionType` only requires adding a new `kValidationRules[]` entry in the
  same position as the enum value. (Note: the `Engine_Q` entry's message text says "1 ~ 4" but its actual range is
  `0`–`4`; this is a preexisting message/range mismatch preserved as-is from before this refactor.)
- Validated answers are stored into a global `int stack[10]` array indexed by the `QuestionType` enum value.
- Answering `0` navigates back a step via `previousStep(step)` (or, when `step == LAST_STEP`, restarts from
  `Run_Test` back to `FIRST_STEP`/`CarType_Q`); typing `exit` quits the loop entirely.
- The four steps `CarType_Q → Engine_Q → brakeSystem_Q → SteeringSystem_Q` all follow the same pattern (call the
  step's `select*` function with `answer`, `delay(800)`, advance `step`), so instead of an if-else chain they are
  driven by a `kTransitions[]` table indexed by `QuestionType`: each entry is a `TransitionRule { SelectFn select;
  QuestionType nextStep; }` (`SelectFn` = `void(*)(int)`) pointing at `selectCarType`/`selectEngine`/`selectbrakeSystem`/
  `selectSteeringSystem` and the next step. The single `if (step >= CarType_Q && step <= SteeringSystem_Q)` branch
  looks up `kTransitions[step]`, calls `rule.select(answer)`, delays, and sets `step = rule.nextStep`. Adding a new
  `QuestionType` in this range only requires adding a new `kTransitions[]` entry in the same position as the enum
  value.
- `Run_Test` is handled as a separate special case outside the transition table (its behavior branches on `answer`
  itself — `RUN` calls `runProducedCar()`, `Test` calls `testProducedCar()` — rather than always calling one
  function and moving to a fixed next step), so it remains its own `else if (step == Run_Test && answer == ...)`
  branches.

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
