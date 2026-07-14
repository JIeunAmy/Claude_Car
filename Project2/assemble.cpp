#ifdef _DEBUG

#include "gmock/gmock.h"

int main()
{
    testing::InitGoogleMock();
    return RUN_ALL_TESTS();
}

#else

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "Car.h"

#define CLEAR_SCREEN "\033[H\033[2J"

// 입력 버퍼 크기
constexpr int INPUT_BUF_SIZE = 100;

// 각 상황별 딜레이 지속시간(ms)
constexpr int DELAY_SHORT_MS = 800;       // 검증 실패/에러 및 각 select 단계 전이 후 딜레이
constexpr int DELAY_TEST_START_MS = 1500; // Test 시작 전 딜레이
constexpr int DELAY_RUN_MS = 2000;        // RUN/Test 완료 후 딜레이

void delay(int ms);

// QuestionType 상의 첫 단계/마지막 단계를 이름으로 드러내기 위한 상수.
// "이전으로 돌아가기"/"처음으로 돌아가기" 판단이 QuestionType 선언 순서에
// 암묵적으로 의존하지 않도록 한다.
constexpr QuestionType FIRST_STEP = CarType_Q;
constexpr QuestionType LAST_STEP = Run_Test;

// step의 바로 이전 단계를 반환한다. FIRST_STEP에서는 호출하지 않는다는 전제.
QuestionType previousStep(QuestionType step);

QuestionType previousStep(QuestionType step)
{
    return static_cast<QuestionType>(step - 1);
}

void delay(int ms)
{
    volatile int sum = 0;
    for (int i = 0; i < 1000; i++)
    {
        for (int j = 0; j < 1000; j++)
        {
            for (int t = 0; t < ms; t++)
            {
                sum++;
            }
        }
    }
}

// step(QuestionType)별로 출력할 프롬프트/메뉴 문구 테이블.
// 배열의 인덱스는 QuestionType 값(CarType_Q, Engine_Q, brakeSystem_Q,
// SteeringSystem_Q, Run_Test)과 반드시 순서가 일치해야 한다.

static const char* const kCarTypePrompt[] = {
    "        ______________\n",
    "       /|            | \n",
    "  ____/_|_____________|____\n",
    " |                      O  |\n",
    " '-(@)----------------(@)--'\n",
    "===============================\n",
    "어떤 차량 타입을 선택할까요?\n",
    "1. Sedan\n",
    "2. SUV\n",
    "3. Truck\n",
};

static const char* const kEnginePrompt[] = {
    "어떤 엔진을 탑재할까요?\n",
    "0. 뒤로가기\n",
    "1. GM\n",
    "2. TOYOTA\n",
    "3. WIA\n",
    "4. 고장난 엔진\n",
};

static const char* const kBrakeSystemPrompt[] = {
    "어떤 제동장치를 선택할까요?\n",
    "0. 뒤로가기\n",
    "1. MANDO\n",
    "2. CONTINENTAL\n",
    "3. BOSCH\n",
};

static const char* const kSteeringSystemPrompt[] = {
    "어떤 조향장치를 선택할까요?\n",
    "0. 뒤로가기\n",
    "1. BOSCH\n",
    "2. MOBIS\n",
};

static const char* const kRunTestPrompt[] = {
    "멋진 차량이 완성되었습니다.\n",
    "어떤 동작을 할까요?\n",
    "0. 처음 화면으로 돌아가기\n",
    "1. RUN\n",
    "2. Test\n",
};

struct PromptTable
{
    const char* const* lines;
    size_t count;
};

#define PROMPT_TABLE_ENTRY(arr) { arr, sizeof(arr) / sizeof(arr[0]) }

// QuestionType(CarType_Q = 0, Engine_Q, brakeSystem_Q, SteeringSystem_Q, Run_Test) 순서와 동일해야 한다.
static const PromptTable kPrompts[] = {
    PROMPT_TABLE_ENTRY(kCarTypePrompt),
    PROMPT_TABLE_ENTRY(kEnginePrompt),
    PROMPT_TABLE_ENTRY(kBrakeSystemPrompt),
    PROMPT_TABLE_ENTRY(kSteeringSystemPrompt),
    PROMPT_TABLE_ENTRY(kRunTestPrompt),
};

#undef PROMPT_TABLE_ENTRY

// step(QuestionType)별 입력 검증 범위(min/max)와 실패 시 출력할 에러 메시지를 담는 테이블.
// 배열의 인덱스는 QuestionType 값(CarType_Q, Engine_Q, brakeSystem_Q,
// SteeringSystem_Q, Run_Test)과 반드시 순서가 일치해야 한다.
struct ValidationRule
{
    int min;
    int max;
    const char* errorMessage;
};

// QuestionType(CarType_Q = 0, Engine_Q, brakeSystem_Q, SteeringSystem_Q, Run_Test) 순서와 동일해야 한다.
static const ValidationRule kValidationRules[] = {
    { 1, 3, "ERROR :: 차량 타입은 1 ~ 3 범위만 선택 가능\n" },
    { 0, 4, "ERROR :: 엔진은 1 ~ 4 범위만 선택 가능\n" },
    { 0, 3, "ERROR :: 제동장치는 1 ~ 3 범위만 선택 가능\n" },
    { 0, 2, "ERROR :: 조향장치는 1 ~ 2 범위만 선택 가능\n" },
    { 0, 2, "ERROR :: Run 또는 Test 중 하나를 선택 필요\n" },
};

// CarType_Q ~ SteeringSystem_Q 4단계는 "select 함수(answer) 호출 → delay(800) →
// 다음 step으로 전이" 패턴이 동일하므로, (select 함수 포인터, 다음 step) 매핑
// 테이블로 표현한다. 배열 인덱스는 QuestionType 값(CarType_Q, Engine_Q,
// brakeSystem_Q, SteeringSystem_Q)과 반드시 순서가 일치해야 한다. Run_Test는
// RUN/Test에 따라 분기하는 특수 케이스라 이 테이블에 포함하지 않는다.
typedef void (*SelectFn)(int);

struct TransitionRule
{
    SelectFn select;
    QuestionType nextStep;
};

// QuestionType(CarType_Q = 0, Engine_Q, brakeSystem_Q, SteeringSystem_Q) 순서와 동일해야 한다.
static const TransitionRule kTransitions[] = {
    { selectCarType, Engine_Q },
    { selectEngine, brakeSystem_Q },
    { selectbrakeSystem, SteeringSystem_Q },
    { selectSteeringSystem, Run_Test },
};

// 현재 step에 해당하는 검증 규칙으로 answer의 범위를 확인한다.
// 범위를 벗어나면 에러 메시지를 출력하고 delay 후 true(재입력 필요)를 반환한다.
bool validateAnswer(int step, int answer)
{
    const ValidationRule& rule = kValidationRules[step];
    if (!(answer >= rule.min && answer <= rule.max))
    {
        printf("%s", rule.errorMessage);
        delay(DELAY_SHORT_MS);
        return true;
    }
    return false;
}

int main()
{
    char buf[INPUT_BUF_SIZE];
    QuestionType step = CarType_Q;

    while (1)
    {

        printf(CLEAR_SCREEN);
        const PromptTable& prompt = kPrompts[step];
        for (size_t i = 0; i < prompt.count; i++)
        {
            printf("%s", prompt.lines[i]);
        }
        printf("===============================\n");

        printf("INPUT > ");
        fgets(buf, sizeof(buf), stdin);

        // 엔터 개행문자 제거
        char* context = nullptr;
        strtok_s(buf, "\r", &context);
        strtok_s(buf, "\n", &context);

        if (!strcmp(buf, "exit"))
        {
            printf("바이바이\n");
            break;
        }

        // 숫자로 된 대답인지 확인
        char* checkNumber;
        int answer = strtol(buf, &checkNumber, 10); // 문자열을 10진수로 변환

        // 입력받은 문자가 숫자가 아니라면
        if (*checkNumber != '\0')
        {
            printf("ERROR :: 숫자만 입력 가능\n");
            delay(DELAY_SHORT_MS);
            continue;
        }

        if (validateAnswer(step, answer))
        {
            continue;
        }

        // 처음으로 돌아가기
        if (answer == 0 && step == LAST_STEP)
        {
            step = FIRST_STEP;
            continue;
        }

        // 이전으로 돌아가기
        if (answer == 0 && step != FIRST_STEP)
        {
            step = previousStep(step);
            continue;
        }

        if (step >= CarType_Q && step <= SteeringSystem_Q)
        {
            const TransitionRule& rule = kTransitions[step];
            rule.select(answer);
            delay(DELAY_SHORT_MS);
            step = rule.nextStep;
        }
        else if (step == Run_Test && answer == 1)
        {
            runProducedCar();
            delay(DELAY_RUN_MS);
        }
        else if (step == Run_Test && answer == 2)
        {
            printf("Test...\n");
            delay(DELAY_TEST_START_MS);
            testProducedCar();
            delay(DELAY_RUN_MS);
        }
    }
}

#endif
