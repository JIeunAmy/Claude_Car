#ifdef _DEBUG

#include "gmock/gmock.h"

#include "Car.h"

using ::testing::HasSubstr;

namespace
{

void ResetStack()
{
    for (int i = 0; i < 10; ++i)
    {
        stack[i] = 0;
    }
}

std::string CaptureTestProducedCar()
{
    testing::internal::CaptureStdout();
    testProducedCar();
    return testing::internal::GetCapturedStdout();
}

std::string CaptureRunProducedCar()
{
    testing::internal::CaptureStdout();
    runProducedCar();
    return testing::internal::GetCapturedStdout();
}

} // namespace

// 제조 순서 1) 자동차 타입 선택

TEST(CarTypeSelection, SelectSedan_StoresSedan)
{
    ResetStack();
    testing::internal::CaptureStdout();
    selectCarType(SEDAN);
    std::string output = testing::internal::GetCapturedStdout();

    EXPECT_EQ(stack[CarType_Q], SEDAN);
    EXPECT_THAT(output, HasSubstr("Sedan을 선택"));
}

TEST(CarTypeSelection, SelectSUV_StoresSUV)
{
    ResetStack();
    testing::internal::CaptureStdout();
    selectCarType(SUV);
    std::string output = testing::internal::GetCapturedStdout();

    EXPECT_EQ(stack[CarType_Q], SUV);
    EXPECT_THAT(output, HasSubstr("SUV을 선택"));
}

TEST(CarTypeSelection, SelectTruck_StoresTruck)
{
    ResetStack();
    testing::internal::CaptureStdout();
    selectCarType(TRUCK);
    std::string output = testing::internal::GetCapturedStdout();

    EXPECT_EQ(stack[CarType_Q], TRUCK);
    EXPECT_THAT(output, HasSubstr("Truck을 선택"));
}

// 제조 순서 2) 자동차 조립 (부품 선택)

TEST(PartsAssembly, SelectEngine_StoresValue)
{
    ResetStack();
    selectEngine(GM);
    EXPECT_EQ(stack[Engine_Q], GM);

    ResetStack();
    selectEngine(TOYOTA);
    EXPECT_EQ(stack[Engine_Q], TOYOTA);

    ResetStack();
    selectEngine(WIA);
    EXPECT_EQ(stack[Engine_Q], WIA);
}

TEST(PartsAssembly, SelectBrakeSystem_StoresValue)
{
    ResetStack();
    selectbrakeSystem(MANDO);
    EXPECT_EQ(stack[brakeSystem_Q], MANDO);

    ResetStack();
    selectbrakeSystem(CONTINENTAL);
    EXPECT_EQ(stack[brakeSystem_Q], CONTINENTAL);

    ResetStack();
    selectbrakeSystem(BOSCH_B);
    EXPECT_EQ(stack[brakeSystem_Q], BOSCH_B);
}

TEST(PartsAssembly, SelectSteeringSystem_StoresValue)
{
    ResetStack();
    selectSteeringSystem(BOSCH_S);
    EXPECT_EQ(stack[SteeringSystem_Q], BOSCH_S);

    ResetStack();
    selectSteeringSystem(MOBIS);
    EXPECT_EQ(stack[SteeringSystem_Q], MOBIS);
}

// 제조 순서 3) 완성 가능조합 확인 - 제한조건 1

TEST(CompatibilityRule1, BoschBrake_NonBoschSteering_IsInvalid)
{
    ResetStack();
    stack[brakeSystem_Q] = BOSCH_B;
    stack[SteeringSystem_Q] = MOBIS;

    EXPECT_FALSE(isValidCheck());

    std::string output = CaptureTestProducedCar();
    EXPECT_THAT(output, HasSubstr("FAIL"));
    EXPECT_THAT(output, HasSubstr("Bosch제동장치에는 Bosch조향장치 이외 사용 불가"));
}

TEST(CompatibilityRule1, BoschBrake_BoschSteering_IsValid)
{
    ResetStack();
    stack[CarType_Q] = SEDAN;
    stack[Engine_Q] = GM;
    stack[brakeSystem_Q] = BOSCH_B;
    stack[SteeringSystem_Q] = BOSCH_S;

    EXPECT_TRUE(isValidCheck());

    std::string output = CaptureTestProducedCar();
    EXPECT_THAT(output, HasSubstr("PASS"));
}

// 제조 순서 3) 완성 가능조합 확인 - 제한조건 2

TEST(CompatibilityRule2, Sedan_Continental_IsInvalid)
{
    ResetStack();
    stack[CarType_Q] = SEDAN;
    stack[brakeSystem_Q] = CONTINENTAL;

    EXPECT_FALSE(isValidCheck());

    std::string output = CaptureTestProducedCar();
    EXPECT_THAT(output, HasSubstr("FAIL"));
    EXPECT_THAT(output, HasSubstr("Sedan에는 Continental제동장치 사용 불가"));
}

TEST(CompatibilityRule2, SUV_Toyota_IsInvalid)
{
    ResetStack();
    stack[CarType_Q] = SUV;
    stack[Engine_Q] = TOYOTA;

    EXPECT_FALSE(isValidCheck());

    std::string output = CaptureTestProducedCar();
    EXPECT_THAT(output, HasSubstr("FAIL"));
    EXPECT_THAT(output, HasSubstr("SUV에는 TOYOTA엔진 사용 불가"));
}

TEST(CompatibilityRule2, Truck_WIA_IsInvalid)
{
    ResetStack();
    stack[CarType_Q] = TRUCK;
    stack[Engine_Q] = WIA;

    EXPECT_FALSE(isValidCheck());

    std::string output = CaptureTestProducedCar();
    EXPECT_THAT(output, HasSubstr("FAIL"));
    EXPECT_THAT(output, HasSubstr("Truck에는 WIA엔진 사용 불가"));
}

TEST(CompatibilityRule2, Truck_Mando_IsInvalid)
{
    ResetStack();
    stack[CarType_Q] = TRUCK;
    stack[brakeSystem_Q] = MANDO;

    EXPECT_FALSE(isValidCheck());

    std::string output = CaptureTestProducedCar();
    EXPECT_THAT(output, HasSubstr("FAIL"));
    EXPECT_THAT(output, HasSubstr("Truck에는 Mando제동장치 사용 불가"));
}

// 정상 조합(모든 제한조건 회피) - 회귀 방지용 PASS 케이스

TEST(ValidCombinations, Sedan_GM_Mando_Bosch_IsValid)
{
    ResetStack();
    stack[CarType_Q] = SEDAN;
    stack[Engine_Q] = GM;
    stack[brakeSystem_Q] = MANDO;
    stack[SteeringSystem_Q] = BOSCH_S;

    EXPECT_TRUE(isValidCheck());
    EXPECT_THAT(CaptureTestProducedCar(), HasSubstr("PASS"));
}

TEST(ValidCombinations, SUV_WIA_Continental_Mobis_IsValid)
{
    ResetStack();
    stack[CarType_Q] = SUV;
    stack[Engine_Q] = WIA;
    stack[brakeSystem_Q] = CONTINENTAL;
    stack[SteeringSystem_Q] = MOBIS;

    EXPECT_TRUE(isValidCheck());
    EXPECT_THAT(CaptureTestProducedCar(), HasSubstr("PASS"));
}

TEST(ValidCombinations, Truck_GM_Continental_Mobis_IsValid)
{
    ResetStack();
    stack[CarType_Q] = TRUCK;
    stack[Engine_Q] = GM;
    stack[brakeSystem_Q] = CONTINENTAL;
    stack[SteeringSystem_Q] = MOBIS;

    EXPECT_TRUE(isValidCheck());
    EXPECT_THAT(CaptureTestProducedCar(), HasSubstr("PASS"));
}

// 코드 구현과 requirement.md 사이의 불일치 확인용 회귀 테스트

TEST(EngineFailureRegression, BrokenEngine_ReportsFailure_EvenIfCombinationValid)
{
    ResetStack();
    stack[CarType_Q] = SEDAN;
    stack[Engine_Q] = 4; // "고장난 엔진" - requirement.md에는 정의되지 않은 값
    stack[brakeSystem_Q] = MANDO;
    stack[SteeringSystem_Q] = BOSCH_S;

    // isValidCheck()/testProducedCar()는 조합 자체는 유효하다고 판단한다.
    EXPECT_TRUE(isValidCheck());
    EXPECT_THAT(CaptureTestProducedCar(), HasSubstr("PASS"));

    // 그러나 runProducedCar()는 고장난 엔진을 별도로 걸러내어 다른 결과를 낸다.
    std::string output = CaptureRunProducedCar();
    EXPECT_THAT(output, HasSubstr("엔진이 고장나있습니다"));
    EXPECT_THAT(output, HasSubstr("자동차가 움직이지 않습니다"));
}

#endif
