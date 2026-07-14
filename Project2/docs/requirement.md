# 자동차 조립 시스템 요구사항

> 출처: `docs/[CRA_AI] Day2_1_Agentic Engineering.pdf` p.20~24

## 차량 제조 순서

1. 자동차 타입을 선택한다.
   - 세단, SUV(에스-유-브이), 트럭
2. 자동차에 들어갈 부품을 선택한다.
   - 엔진, 제동장치, 조향장치
3. 완성된 차량을 테스트한다.
   - 선택한 부품이 자동차 타입에 사용 가능한지 검사

## 제조 순서 1) 자동차 타입 선택

차량의 종류를 선택한다. 총 세 가지 타입을 제작할 수 있으며, 향후에 타입이 더 추가될 수 있다.

- CAR Type: Sedan / SUV / Truck

## 제조 순서 2) 자동차 조립

엔진, 제동장치, 조향장치를 각각 선택한다.

| 구분 | 선택 가능한 부품 |
| --- | --- |
| Engine | GM, TOYOTA, WIA |
| brake System | MANDO, Continental, Bosch |
| SteeringSystem | Bosch, Mobis |

## 제조 순서 3) 자동차 완성 가능조합 확인

### 제한조건 1

- 제동장치에 Bosch 제품을 사용했다면, 조향장치도 Bosch 제품을 사용해야 한다. (타사 제품과 호환되지 않는다.)

### 제한조건 2

- Continental은 Sedan용 제동장치를 만들지 않는다. (→ 세단에 Continental 제품 사용 불가)
- 도요타는 SUV용 엔진을 만들지 않는다. (→ SUV에 TOYOTA 엔진 사용 불가)
- WIA는 Truck용 엔진을 만들지 않는다. (→ Truck에 WIA 엔진 사용 불가)
- Mando는 Truck용 제동장치(brake System)를 만들지 않는다. (→ Truck에 MANDO 제동장치 사용 불가)

> \* 위 제한조건은 실제와 사실이 다릅니다. (가상의 시나리오)

## Legacy System (제공되는 소스코드)

이미 제작된 소스코드가 존재한다.

- 절차지향식으로 구현된 소스코드
- 참고: https://github.com/mincoding-ai/assemblyCar

### 기존에 사용중인 시스템의 아쉬운 점

- 절차지향식 코드로, 유지보수가 어려운 구조
- 안전하지 않은 문법들이 사용
- 확장성이 고려되지 않음
- 유닛테스트가 없음
