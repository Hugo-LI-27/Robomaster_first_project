
#include "Battle.h"
#include "Robot.h"
#include "Team.h"
#include "Map.h"
#include <iostream>
#include <cassert>
#include <memory>
#include <string>

int main(){

    // 创建地图
    Map battlefield(12000, 8000);

    // 创建蓝队和红队
    Team blueTeam(Position{1000, 4000, 0}, 100);
    Team redTeam(Position{11000, 4000, 0}, 100);

    // 创建蓝队机器人，初始位置为(2000, 2000, 0)
    blueTeam.addRobot(
        std::make_unique<Robot>(
            Position{2000, 2000, 0}, 100, 50
        )
    );

    // 创建红队机器人，初始位置为(3500, 2000, 0)
    redTeam.addRobot(
        std::make_unique<Robot>(
            Position{3500, 2000, 0}, 100, 50
        )
    );

    // 创建战斗
    Battle battle(blueTeam, redTeam, battlefield);

    // 获取机器人引用
    Robot& blue = blueTeam.getRobot(0);
    Robot& red = redTeam.getRobot(0);

    std::string message;

    // 蓝队机器人向右移动
    Position blueTarget{3000, 2000, 0};

    // 只给蓝队机器人提交移动指令
    assert(battle.submitMove(blue, blueTarget, message));

    // 检查提交指令后真实位置没有改变
    assert(blue.getPosition().x == 2000);
    assert(red.getPosition().x == 3500);

    // 红队机器人没有移动指令，保持静止

    // 统一结算本回合
    battle.resolveRound();

    // 输出最终位置
    std::cout << "Blue final X: "
              << blue.getPosition().x << std::endl;

    std::cout << "Red final X: "
              << red.getPosition().x << std::endl;

    // 检查蓝队机器人确实移动过
    assert(blue.getPosition().x > 2000);

    // 检查蓝队机器人没有到达目标位置
    assert(blue.getPosition().x < 3000);

    // 检查红队机器人始终保持原位
    assert(red.getPosition().x == 3500);

    // 检查两台机器人的中心距离不小于600mm
    int separation =
        red.getPosition().x - blue.getPosition().x;

    assert(separation >= 600);

    // 检查行动状态已经重置
    assert(blue.getActionState() == ActionState::Ready);
    assert(red.getActionState() == ActionState::Ready);

    // 检查回合数
    assert(battle.getRoundNumber() == 2);

    std::cout << "Static robot collision test passed!" << std::endl;

    return 0;
}
