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

void delay(int ms);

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

int main()
{
    char buf[100];
    int step = CarType_Q;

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
            delay(800);
            continue;
        }

        if (step == CarType_Q && !(answer >= 1 && answer <= 3))
        {
            printf("ERROR :: 차량 타입은 1 ~ 3 범위만 선택 가능\n");
            delay(800);
            continue;
        }

        if (step == Engine_Q && !(answer >= 0 && answer <= 4))
        {
            printf("ERROR :: 엔진은 1 ~ 4 범위만 선택 가능\n");
            delay(800);
            continue;
        }

        if (step == brakeSystem_Q && !(answer >= 0 && answer <= 3))
        {
            printf("ERROR :: 제동장치는 1 ~ 3 범위만 선택 가능\n");
            delay(800);
            continue;
        }

        if (step == SteeringSystem_Q && !(answer >= 0 && answer <= 2))
        {
            printf("ERROR :: 조향장치는 1 ~ 2 범위만 선택 가능\n");
            delay(800);
            continue;
        }

        if (step == Run_Test && !(answer >= 0 && answer <= 2))
        {
            printf("ERROR :: Run 또는 Test 중 하나를 선택 필요\n");
            delay(800);
            continue;
        }

        // 처음으로 돌아가기
        if (answer == 0 && step == Run_Test)
        {
            step = CarType_Q;
            continue;
        }

        // 이전으로 돌아가기
        if (answer == 0 && step >= 1)
        {
            step -= 1;
            continue;
        }

        if (step == CarType_Q)
        {
            selectCarType(answer);
            delay(800);
            step = Engine_Q;
        }
        else if (step == Engine_Q)
        {
            selectEngine(answer);
            delay(800);
            step = brakeSystem_Q;
        }
        else if (step == brakeSystem_Q)
        {
            selectbrakeSystem(answer);
            delay(800);
            step = SteeringSystem_Q;
        }
        else if (step == SteeringSystem_Q)
        {
            selectSteeringSystem(answer);
            delay(800);
            step = Run_Test;
        }
        else if (step == Run_Test && answer == 1)
        {
            runProducedCar();
            delay(2000);
        }
        else if (step == Run_Test && answer == 2)
        {
            printf("Test...\n");
            delay(1500);
            testProducedCar();
            delay(2000);
        }
    }
}

#endif
