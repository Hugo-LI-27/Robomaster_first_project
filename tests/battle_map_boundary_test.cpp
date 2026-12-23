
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

    // 创建蓝队机器人
    blueTeam.addRobot(
        std::make_unique<Robot>(
            Position{1000, 4000, 0}, 100, 50
        )
    );

    // 创建红队机器人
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

    // 蓝队机器人尝试向地图左边界移动
    Position blueTarget{0, 4000, 0};

    // 提交移动指令
    assert(battle.submitMove(blue, blueTarget, message));

    // 检查目标中心虽然在地图内，但机器人身体超出了地图
    AABB targetBox = blue.getCollisionBoxAt(blueTarget);

    assert(!battlefield.canRobotStandAt(targetBox));

    // 检查机器人在X=300时，碰撞箱刚好接触地图左边界
    AABB boundaryBox =
        blue.getCollisionBoxAt(Position{300, 4000, 0});

    assert(battlefield.canRobotStandAt(boundaryBox));

    // 统一结算本回合
    battle.resolveRound();

    // 输出最终位置
    std::cout << "Blue final X: "
              << blue.getPosition().x << std::endl;

    std::cout << "Red final X: "
              << red.getPosition().x << std::endl;

    // 检查蓝队机器人停在地图边界内
    assert(blue.getPosition().x == 300);

    // 检查最终碰撞箱没有超出地图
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

    std::cout << "Battle map boundary test passed!"
              << std::endl;

    return 0;
}
