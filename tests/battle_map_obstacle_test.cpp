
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

    // 创建一道墙壁
    // AABB参数顺序：minX, maxX, minY, maxY, minZ, maxZ
    AABB wall{2500, 3000, 1500, 2500, 0, 1000};

    // 将墙壁添加到地图
    assert(battlefield.addObstacle(wall));

    // 创建蓝队和红队
    Team blueTeam(Position{1000, 4000, 0}, 100);
    Team redTeam(Position{11000, 4000, 0}, 100);

    // 创建蓝队机器人
    blueTeam.addRobot(
        std::make_unique<Robot>(
            Position{2000, 2000, 0}, 100, 50
        )
    );

    // 创建红队机器人，放在远离墙壁的位置
    redTeam.addRobot(
        std::make_unique<Robot>(
            Position{7000, 6000, 0}, 100, 50
        )
    );

    // 创建战斗
    Battle battle(blueTeam, redTeam, battlefield);

    // 获取机器人引用
    Robot& blue = blueTeam.getRobot(0);
    Robot& red = redTeam.getRobot(0);

    std::string message;

    // 蓝队机器人尝试穿过墙壁
    Position blueTarget{3000, 2000, 0};

    // 提交移动指令
    assert(battle.submitMove(blue, blueTarget, message));

    // 检查提交指令后真实位置没有改变
    assert(blue.getPosition().x == 2000);

    // 检查目标位置对应的碰撞箱无法通过
    AABB targetBox = blue.getCollisionBoxAt(blueTarget);
    assert(!battlefield.canRobotStandAt(targetBox));

    // 统一结算本回合
    battle.resolveRound();

    // 输出最终位置
    std::cout << "Blue final X: "
              << blue.getPosition().x << std::endl;

    std::cout << "Red final X: "
              << red.getPosition().x << std::endl;

    // 检查蓝队机器人确实移动过
    assert(blue.getPosition().x > 2000);

    // 检查蓝队机器人没有穿过墙壁
    assert(blue.getPosition().x < 3000);

    // 检查最终碰撞箱仍然可以合法站立
    assert(battlefield.canRobotStandAt(
        blue.getCollisionBox()
    ));

    // 检查红队机器人没有受到影响
    assert(red.getPosition().x == 7000);

    // 检查行动状态
    assert(blue.getActionState() == ActionState::Ready);
    assert(red.getActionState() == ActionState::Ready);

    // 检查回合数
    assert(battle.getRoundNumber() == 2);

    std::cout << "Battle map obstacle test passed!"
              << std::endl;

    return 0;
}
