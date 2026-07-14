# UnitTest.md — requirement.md 검증 테스트 계획

> 대상 요구사항: `docs/requirement.md`
> 대상 코드: `assemble.cpp` (`isValidCheck`, `runProducedCar`, `testProducedCar`)
> 테스트 프레임워크: 프로젝트에 이미 구성된 GoogleTest/GoogleMock (`packages.config`의 `gmock 1.11.0`, `assemble.cpp`의 `_DEBUG` 분기 `RUN_ALL_TESTS()`)

## 테스트 대상 함수와 상태

`stack[10]`은 `QuestionType` enum(`CarType_Q`, `Engine_Q`, `brakeSystem_Q`, `SteeringSystem_Q`)으로 인덱싱되며,
각 테스트는 이 배열을 직접 세팅한 뒤 `isValidCheck()` / `testProducedCar()`의 출력(반환값 또는 stdout)을 검증한다.

값 매핑:

| enum | 값 |
| --- | --- |
| CarType: SEDAN / SUV / TRUCK | 1 / 2 / 3 |
| Engine: GM / TOYOTA / WIA | 1 / 2 / 3 |
| brakeSystem: MANDO / CONTINENTAL / BOSCH_B | 1 / 2 / 3 |
| SteeringSystem: BOSCH_S / MOBIS | 1 / 2 |

> 현재 `isValidCheck`, `runProducedCar`, `testProducedCar`는 `stack`을 직접 읽는 전역 함수이며 반환값을 통한
> 단위 테스트가 어려운 구조다(요구사항 문서의 "유닛테스트가 없음" 지적과 동일한 문제). 테스트를 작성하기 위해서는
> 최소한 아래 함수들을 인자를 받는 순수 함수로 바꾸거나(예: `bool isValidCheck(int carType, int engine, int brake, int steering)`),
> stdout 캡처 방식(예: `freopen`/`testing::internal::CaptureStdout()`)으로 출력 문자열을 검증해야 한다. 아래 테스트 케이스는
> 두 방식 모두에 적용 가능하도록 "입력 조합 → 기대 결과"만 명시한다.

## 제조 순서 1) 자동차 타입 선택

- `CarType_SelectSedan_StoresSedan`: `answer=1(SEDAN)` 입력 시 `stack[CarType_Q] == SEDAN`, "Sedan을 선택" 메시지 출력
- `CarType_SelectSUV_StoresSUV`: `answer=2(SUV)` 입력 시 `stack[CarType_Q] == SUV`
- `CarType_SelectTruck_StoresTruck`: `answer=3(TRUCK)` 입력 시 `stack[CarType_Q] == TRUCK`

## 제조 순서 2) 자동차 조립 (부품 선택)

- `Engine_SelectGM/TOYOTA/WIA_StoresValue`: 각각 `answer=1/2/3` 입력 시 `stack[Engine_Q]`에 해당 값 저장
- `Brake_SelectMando/Continental/Bosch_StoresValue`: 각각 `answer=1/2/3` 입력 시 `stack[brakeSystem_Q]`에 해당 값 저장
- `Steering_SelectBosch/Mobis_StoresValue`: 각각 `answer=1/2` 입력 시 `stack[SteeringSystem_Q]`에 해당 값 저장

## 제조 순서 3) 완성 가능조합 확인

### 제한조건 1 — Bosch 제동장치는 Bosch 조향장치만 호환

- `Combo_BoschBrake_NonBoschSteering_IsInvalid`
  - 입력: `brakeSystem = BOSCH_B(3)`, `SteeringSystem = MOBIS(2)`
  - 기대: `isValidCheck() == false`, `testProducedCar()`는 "FAIL" + "Bosch제동장치에는 Bosch조향장치 이외 사용 불가" 출력
- `Combo_BoschBrake_BoschSteering_IsValid`
  - 입력: `CarType = SEDAN(1)`, `Engine = GM(1)`, `brakeSystem = BOSCH_B(3)`, `SteeringSystem = BOSCH_S(1)`
  - 기대: 다른 제한조건에 걸리지 않는 조합이므로 `isValidCheck() == true`, `testProducedCar()`는 "PASS" 출력

### 제한조건 2 — 타입별 부품 호환성

- `Combo_Sedan_Continental_IsInvalid`
  - 입력: `CarType = SEDAN(1)`, `brakeSystem = CONTINENTAL(2)`
  - 기대: `isValidCheck() == false`, "Sedan에는 Continental제동장치 사용 불가" 출력
- `Combo_SUV_Toyota_IsInvalid`
  - 입력: `CarType = SUV(2)`, `Engine = TOYOTA(2)`
  - 기대: `isValidCheck() == false`, "SUV에는 TOYOTA엔진 사용 불가" 출력
- `Combo_Truck_WIA_IsInvalid`
  - 입력: `CarType = TRUCK(3)`, `Engine = WIA(3)`
  - 기대: `isValidCheck() == false`, "Truck에는 WIA엔진 사용 불가" 출력
- `Combo_Truck_Mando_IsInvalid`
  - 입력: `CarType = TRUCK(3)`, `brakeSystem = MANDO(1)`
  - 기대: `isValidCheck() == false`, "Truck에는 Mando제동장치 사용 불가" 출력

### 정상 조합(모든 제한조건 회피) — 회귀 방지용 PASS 케이스

- `Combo_Sedan_GM_Mando_Bosch_IsValid`
  - 입력: `CarType = SEDAN`, `Engine = GM`, `brakeSystem = MANDO`, `SteeringSystem = BOSCH_S`
  - 기대: `isValidCheck() == true`, `testProducedCar()` "PASS" 출력
- `Combo_SUV_WIA_Continental_Mobis_IsValid`
  - 입력: `CarType = SUV`, `Engine = WIA`, `brakeSystem = CONTINENTAL`, `SteeringSystem = MOBIS`
  - 기대: 어떤 제한조건에도 해당하지 않으므로 `isValidCheck() == true`, "PASS" 출력
- `Combo_Truck_GM_Continental_Mobis_IsValid`
  - 입력: `CarType = TRUCK`, `Engine = GM`, `brakeSystem = CONTINENTAL`, `SteeringSystem = MOBIS`
  - 기대: `isValidCheck() == true`, "PASS" 출력

## 코드 구현과 requirement.md 사이의 불일치 — 별도 확인 필요

아래 항목은 requirement.md에는 명시되지 않았지만 `assemble.cpp`에만 존재하는 동작으로, `isValidCheck`/`testProducedCar`와
`runProducedCar`가 서로 다른 로직을 갖고 있어 별도 테스트로 그 차이를 고정해야 한다.

- `RunProducedCar_BrokenEngine_ReportsEngineFailure_EvenIfCombinationValid`
  - 입력: `Engine = 4`("고장난 엔진", requirement.md에는 정의되지 않은 값), 나머지는 유효한 조합
  - 기대: `runProducedCar()`는 "엔진이 고장나있습니다" / "자동차가 움직이지 않습니다" 출력
  - 주의: 이 케이스는 `isValidCheck()`는 `true`를 반환하고 `testProducedCar()`는 "PASS"를 출력하므로,
    `runProducedCar()`와 `testProducedCar()`의 판정 결과가 달라질 수 있음을 검증하는 회귀 테스트다.

## 입력 검증(범위 체크) 관련 테스트 — `main()` 루프 대상

`main()`의 입력 파싱/검증 로직은 순수 함수로 분리되어 있지 않아 직접 단위 테스트하기 어렵다. 리팩터링 후에는
아래 케이스를 별도 함수(예: `isValidAnswerForStep(step, answer)`)에 대해 검증한다.

- `Input_NonNumeric_IsRejected`: 숫자가 아닌 입력(`buf`에 숫자 이외 문자 포함) → 에러 처리, `step` 변경 없음
- `Input_CarTypeOutOfRange_IsRejected`: `CarType_Q` 단계에서 `answer < 1` 또는 `answer > 3` → 에러 처리
- `Input_EngineOutOfRange_IsRejected`: `Engine_Q` 단계에서 `answer < 0` 또는 `answer > 4` → 에러 처리
- `Input_BrakeOutOfRange_IsRejected`: `brakeSystem_Q` 단계에서 `answer < 0` 또는 `answer > 3` → 에러 처리
- `Input_SteeringOutOfRange_IsRejected`: `SteeringSystem_Q` 단계에서 `answer < 0` 또는 `answer > 2` → 에러 처리
- `Input_Zero_NavigatesBack`: 각 단계에서 `answer == 0` → `step`이 이전 단계로 감소(단, `Run_Test`에서는 `CarType_Q`로 리셋)
- `Input_Exit_TerminatesLoop`: 입력값 `"exit"` → 루프 종료

## 실행 방법

`_DEBUG` 빌드(Debug|Win32 또는 Debug|x64)로 빌드하면 `assemble.cpp`의 `#ifdef _DEBUG` 분기가 활성화되어
`testing::InitGoogleMock()` + `RUN_ALL_TESTS()`가 실행된다. 위 테스트 케이스들을 `TEST(...)` 매크로로 구현해
같은 `.cpp` 또는 별도 테스트 소스 파일에 추가하면 Debug 빌드 실행 시 결과를 확인할 수 있다.
