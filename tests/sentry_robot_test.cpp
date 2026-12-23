#include <iostream>
#include <cassert>
#include "SentryRobot.h"

int main() {

    SentryRobot sentry(Position{3, 3});

    Robot& robot = sentry;

    assert(robot.getRobotType() == "Sentry");
    assert(robot.getHp() == 150);
    assert(robot.getMaxHp() == 150);
    assert(robot.getAmmo() == 24);
    assert(robot.getAttackDamage() == 15);
    assert(robot.getMoveRange() == 1);
    assert(robot.getAttackRange() == 5);

    std::cout << "Sentry Robot test passed!" << std::endl;

    return 0;
}