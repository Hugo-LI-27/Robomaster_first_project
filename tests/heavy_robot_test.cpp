#include <iostream>
#include <cassert>
#include "HeavyRobot.h"

int main() {

    HeavyRobot heavy(Position{1, 1});

    Robot& robot = heavy;

    assert(robot.getRobotType() == "Heavy");
    assert(robot.getHp() == 180);
    assert(robot.getMaxHp() == 180);
    assert(robot.getAmmo() == 10);
    assert(robot.getAttackDamage() == 40);
    assert(robot.getMoveRange() == 1);
    assert(robot.getAttackRange() == 3);
    std::cout << "Heavy Robot test passed!" << std::endl;

    return 0;
}
