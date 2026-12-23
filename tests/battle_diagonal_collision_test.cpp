
#include "Battle.h"
#include "Robot.h"
#include "Team.h"
#include "Map.h"
#include "AABB.h"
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

    // 创建红队机器人，初始位置为(3000, 2000, 0)
    redTeam.addRobot(
        std::make_unique<Robot>(
            Position{3000, 2000, 0}, 100, 50
        )
    );

    // 创建战斗
    Battle battle(blueTeam, redTeam, battlefield);

    // 获取机器人引用
    Robot& blue = blueTeam.getRobot(0);
    Robot& red = redTeam.getRobot(0);

    std::string message;

    // 蓝队机器人向右上方斜向移动
    Position blueTarget{2600, 2600, 0};

    // 红队机器人向左上方斜向移动
    Position redTarget{2400, 2600, 0};

    // 提交蓝队移动指令
    assert(battle.submitMove(blue, blueTarget, message));

    // 提交红队移动指令
    assert(battle.submitMove(red, redTarget, message));

    // 检查提交指令后真实位置没有改变
    assert(blue.getPosition().x == 2000);
    assert(blue.getPosition().y == 2000);

    assert(red.getPosition().x == 3000);
    assert(red.getPosition().y == 2000);

    // 统一结算本回合
    battle.resolveRound();

    // 输出两台机器人的最终位置
    std::cout << "Blue final position: ("
              << blue.getPosition().x << ", "
              << blue.getPosition().y << ")"
              << std::endl;

    std::cout << "Red final position: ("
              << red.getPosition().x << ", "
              << red.getPosition().y << ")"
              << std::endl;

    // 检查蓝队机器人确实向右上方移动
    assert(blue.getPosition().x > 2000);
    assert(blue.getPosition().y > 2000);

    // 检查红队机器人确实向左上方移动
    assert(red.getPosition().x < 3000);
    assert(red.getPosition().y > 2000);

    // 检查两台机器人都没有抵达目标位置
    assert(blue.getPosition().x < 2600);
    assert(red.getPosition().x > 2400);

    // 计算两台机器人的X轴中心距离
    int separationX =
        red.getPosition().x - blue.getPosition().x;

    // 检查两台机器人在X轴方向没有发生碰撞
    assert(separationX >= 600);

    // 获取两台机器人最终的三维碰撞箱
    AABB blueBox = blue.getCollisionBox();
    AABB redBox = red.getCollisionBox();

    // 检查最终碰撞箱没有重叠
    assert(!isAABBOverlap(blueBox, redBox));

    // 检查行动状态已经重置
    assert(blue.getActionState() == ActionState::Ready);
    assert(red.getActionState() == ActionState::Ready);

    // 检查回合数
    assert(battle.getRoundNumber() == 2);

    std::cout << "Diagonal robot collision test passed!"
              << std::endl;

    return 0;
}
