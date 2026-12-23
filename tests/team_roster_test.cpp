#include <iostream>
#include <cassert>
#include <memory>
#include "Team.h"
#include "HeavyRobot.h"
#include "InfantryRobot.h"
#include "SentryRobot.h"

int main(){

    Team blueTeam(Position{1000, 4000, 0}, 100);
    Team redTeam(Position{11000, 4000, 0}, 100);

    // 创建蓝队三种机器人
    blueTeam.addRobot(std::make_unique<HeavyRobot>(Position{1,1}));
    blueTeam.addRobot(std::make_unique<InfantryRobot>(Position{1,3}));
    blueTeam.addRobot(std::make_unique<SentryRobot>(Position{1,5}));

    // 创建红队三种机器人
    redTeam.addRobot(std::make_unique<HeavyRobot>(Position{10,1}));
    redTeam.addRobot(std::make_unique<InfantryRobot>(Position{10,3}));
    redTeam.addRobot(std::make_unique<SentryRobot>(Position{10,5}));

    // 检查双方机器人数量
    assert(blueTeam.getRobotCount() == 3);
    assert(redTeam.getRobotCount() == 3);

    // 检查蓝队机器人类型
    assert(blueTeam.getRobot(0).getRobotType() == "Heavy");
    assert(blueTeam.getRobot(1).getRobotType() == "Infantry");
    assert(blueTeam.getRobot(2).getRobotType() == "Sentry");

    // 检查红队机器人类型
    assert(redTeam.getRobot(0).getRobotType() == "Heavy");
    assert(redTeam.getRobot(1).getRobotType() == "Infantry");
    assert(redTeam.getRobot(2).getRobotType() == "Sentry");

    // 检查多态是否正常工作
    assert(blueTeam.getRobot(0).getAttackDamage() == 40);
    assert(blueTeam.getRobot(1).getAttackDamage() == 20);
    assert(blueTeam.getRobot(2).getAttackDamage() == 15);

    std::cout << "3v3 Team roster test passed!" << std::endl;

    return 0;
}