#include <iostream>
#include <cassert>
#include "InfantryRobot.h"

int main() {

    InfantryRobot infantry(Position{2, 2});

    Robot& robot = infantry;

    assert(robot.getRobotType() == "Infantry");
    assert(robot.getHp() == 140);
    assert(robot.getMaxHp() == 140);
    assert(robot.getAmmo() == 20);
    assert(robot.getAttackDamage() == 20);
    assert(robot.getMoveRange() == 2);
    assert(robot.getAttackRange() == 3);

    std::cout << "Infantry Robot test passed!" << std::endl;

    return 0;
}