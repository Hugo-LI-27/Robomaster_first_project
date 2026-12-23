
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

    // 创建蓝队第一台机器人，负责与红队机器人碰撞
    blueTeam.addRobot(
        std::make_unique<Robot>(
            Position{2000, 2000, 0}, 100, 50
        )
    );

    // 创建蓝队第二台机器人，负责测试碰撞是否影响其他机器人
    blueTeam.addRobot(
        std::make_unique<Robot>(
            Position{1000, 6000, 0}, 100, 50
        )
    );

    // 创建红队机器人，负责与蓝队第一台机器人碰撞
    redTeam.addRobot(
        std::make_unique<Robot>(
            Position{4000, 2000, 0}, 100, 50
        )
    );

    // 创建战斗
    Battle battle(blueTeam, redTeam, battlefield);

    // 获取三台机器人的引用
    Robot& blue = blueTeam.getRobot(0);
    Robot& third = blueTeam.getRobot(1);
    Robot& red = redTeam.getRobot(0);

    std::string message;

    // 蓝队第一台机器人向右移动
    Position blueTarget{3000, 2000, 0};

    // 红队机器人向左移动
    Position redTarget{3000, 2000, 0};

    // 蓝队第三台机器人独立移动
    Position thirdTarget{2000, 6000, 0};

    // 提交蓝队第一台机器人的移动指令
    assert(battle.submitMove(blue, blueTarget, message));

    // 提交红队机器人的移动指令
    assert(battle.submitMove(red, redTarget, message));

    // 提交第三台机器人的移动指令
    assert(battle.submitMove(third, thirdTarget, message));

    // 检查提交指令后真实位置没有改变
    assert(blue.getPosition().x == 2000);
    assert(red.getPosition().x == 4000);
    assert(third.getPosition().x == 1000);

    // 统一结算本回合
    battle.resolveRound();

    // 输出三台机器人的最终位置
    std::cout << "Blue final X: "
              << blue.getPosition().x << std::endl;

    std::cout << "Red final X: "
              << red.getPosition().x << std::endl;

    std::cout << "Third robot final X: "
              << third.getPosition().x << std::endl;

    // 检查蓝队和红队机器人都向碰撞位置移动过
    assert(blue.getPosition().x > 2000);
    assert(red.getPosition().x < 4000);

    // 检查两台机器人没有穿过彼此
    assert(blue.getPosition().x < 3000);
    assert(red.getPosition().x > 3000);

    // 基础Robot长度为600mm，检查最终碰撞箱没有重叠
    int separation =
        red.getPosition().x - blue.getPosition().x;

    assert(separation >= 600);

    // 检查第三台机器人不受碰撞影响，成功到达目标
    assert(third.getPosition().x == 2000);

    // 检查三台机器人的行动状态已经重置
    assert(blue.getActionState() == ActionState::Ready);
    assert(red.getActionState() == ActionState::Ready);
    assert(third.getActionState() == ActionState::Ready);

    // 检查回合数
    assert(battle.getRoundNumber() == 2);

    std::cout << "Robot collision test passed!" << std::endl;

    return 0;
}
