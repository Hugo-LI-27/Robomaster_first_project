#include "Robot.h"
#include <cassert>
#include <iostream>
#include <limits>

namespace {
constexpr Position start{2000, 2000, 0};

void testRecoveryAndCaps() {
    Robot robot(start, 100, 20);
    robot.takeDamage(60);
    const bool spent = robot.consumeAmmo(13);
    assert(spent);
    assert(robot.getHp() == 40 && robot.getAmmo() == 7);

    // 两个接口独立恢复各自的资源，恢复量由参数决定。
    robot.heal(15);
    assert(robot.getHp() == 55 && robot.getAmmo() == 7);
    robot.restoreAmmo(4);
    assert(robot.getHp() == 55 && robot.getAmmo() == 11);
    robot.heal(45);
    robot.restoreAmmo(9);
    assert(robot.getHp() == 100 && robot.getAmmo() == 20);

    // 超量恢复和极大正数都应停在上限，防止先相加导致整数溢出。
    robot.takeDamage(1);
    const bool used = robot.consumeAmmo(1);
    assert(used);
    robot.heal(std::numeric_limits<int>::max());
    robot.restoreAmmo(std::numeric_limits<int>::max());
    assert(robot.getHp() == 100 && robot.getMaxHp() == 100);
    assert(robot.getAmmo() == 20 && robot.getMaxAmmo() == 20);
    robot.heal(10);
    robot.restoreAmmo(10);
    assert(robot.getHp() == 100 && robot.getAmmo() == 20);
}

void testNonPositiveAmounts() {
    Robot robot(start, 100, 20);
    robot.takeDamage(40);
    const bool used = robot.consumeAmmo(8);
    assert(used);
    // 在两种资源都未满且非零时检查，避免上限或下限掩盖错误。
    const int invalid[] = {0, -1, -50};
    for (int amount : invalid) {
        robot.heal(amount);
        assert(robot.getHp() == 60 && robot.getAmmo() == 12);
        robot.restoreAmmo(amount);
        assert(robot.getHp() == 60 && robot.getAmmo() == 12);
    }
}

void testDestroyedRobot() {
    Robot robot(start, 100, 20);
    const bool used = robot.consumeAmmo(16);
    assert(used);
    robot.takeDamage(100);
    assert(robot.getHp() == 0 && robot.getAmmo() == 4);
    robot.heal(30);
    assert(robot.getHp() == 0 && robot.getAmmo() == 4);
    robot.restoreAmmo(5);
    assert(robot.getHp() == 0 && robot.getAmmo() == 4);
}
} // namespace

int main() {
    testRecoveryAndCaps();
    testNonPositiveAmounts();
    testDestroyedRobot();
    std::cout << "\tRobot supply tests passed!" << std::endl;
    return 0;
}
