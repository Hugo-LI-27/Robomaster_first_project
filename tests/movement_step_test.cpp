#include "MovementStep.h"
#include <cassert>
#include <initializer_list>
#include <iostream>

namespace {
void assertPosition(const Position& actual, const Position& expected) {
    assert(actual.x == expected.x);
    assert(actual.y == expected.y);
    assert(actual.z == expected.z);
}

void testDirections() {
    const Position start{2000, 2000, 120};

    // 每步沿水平面上的移动方向前进 50 mm，地形高度由调用方另算。
    assertPosition(getNextMovementPosition(start, {2200, 2000, 900}), {2050, 2000, 120});
    assertPosition(getNextMovementPosition(start, {2000, 2200, 900}), {2000, 2050, 120});
    assertPosition(getNextMovementPosition(start, {1800, 2000, 900}), {1950, 2000, 120});

    // 3:4 方向的一步应分解为 30 mm 和 40 mm，反向移动时保留负号。
    assertPosition(getNextMovementPosition(start, {2060, 2080, 0}), {2030, 2040, 120});
    assertPosition(getNextMovementPosition(start, {1940, 1920, 0}), {1970, 1960, 120});
    // 45 度方向的分量约为 35.36 mm，按毫米取整。
    assertPosition(getNextMovementPosition(start, {2100, 1900, 0}), {2035, 1965, 120});
    // 负方向的 -44.72 mm 应舍入为 -45 mm。
    assertPosition(getNextMovementPosition(start, {1900, 2050, 0}), {1955, 2022, 120});
}

void testLastStep() {
    const Position start{2000, 2000, 120};

    // 剩余距离为 49、50 和 51 mm。到达目标的 XY 时仍保留当前位置的 z。
    assertPosition(getNextMovementPosition(start, {2049, 2000, 800}), {2049, 2000, 120});
    assertPosition(getNextMovementPosition(start, {2030, 2040, 800}), {2030, 2040, 120});
    assertPosition(getNextMovementPosition(start, {2051, 2000, 800}), {2050, 2000, 120});
    assertPosition(getNextMovementPosition(start, start), start);
    assertPosition(getNextMovementPosition(start, {2000, 2000, 800}), start);
}

void testSampleSequence() {
    Position current{2000, 2000, 0};
    const Position target{2101, 2000, 0};
    for (int expectedX : {2050, 2100, 2101}) {
        current = getNextMovementPosition(current, target);
        std::cout << "\tSample X = " << current.x << std::endl;
        assertPosition(current, {expectedX, 2000, 0});
    }
    assertPosition(getNextMovementPosition(current, target), target);
}
} // namespace

int main() {
    testDirections();
    testLastStep();
    testSampleSequence();
    std::cout << "\tMovement step test passed!" << std::endl;
    return 0;
}
