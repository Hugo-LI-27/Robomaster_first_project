#include "Battle.h"
#include "Robot.h"
#include "Map.h"
#include "OBB.h"
#include <iostream>
#include <cassert>
#include <memory>
#include <cmath>

int main(){

    // 创建地图
    Map battlefield(12000, 8000);

    // 创建红蓝队
    Team blueTeam(Position{1000, 4000, 0}, 100);
    Team redTeam(Position{11000, 4000, 0}, 100);

    // 创建两台机器人
    blueTeam.addRobot(
        std::make_unique<Robot>(
            Position{5000, 3000, 0}, 100, 50
        )
    );

    redTeam.addRobot(
        std::make_unique<Robot>(
            Position{4500, 3500, 0}, 100, 50
        )
    );

    // 获取机器人引用
    Robot& blue = blueTeam.getRobot(0);
    Robot& red = redTeam.getRobot(0);

    // 设置相同的45度水平旋转
    RobotOrientation orientation;

    orientation.yaw = std::acos(-1.0) / 4.0;

    blue.setOrientation(orientation);
    red.setOrientation(orientation);

    // 创建战斗
    Battle battle(blueTeam, redTeam, battlefield);

    // 获取初始OBB
    OBB boxA = blue.getCollisionOBB();
    OBB boxB = red.getCollisionOBB();

    // 检查两个OBB的外接AABB是否重叠
    assert(
        isAABBOverlap(
            getAABBFromOBB(boxA),
            getAABBFromOBB(boxB)
        )
    );

    // 检查两个OBB实际上没有碰撞
    assert(!isOBBOverlap(boxA, boxB));

    std::cout << "Initial OBB separation test passed!"
              << std::endl;

    // 设置蓝队目标位置
    Position targetPosition{4293, 3707, 0};

    std::string message;

    // 提交蓝队移动指令
    assert(
        battle.submitMove(blue, targetPosition, message)
    );

    // 统一结算
    battle.resolveRound();

    // 获取蓝队最终位置
    Position blueFinal = blue.getPosition();

    std::cout << "Blue final position: ("
              << blueFinal.x << ", "
              << blueFinal.y << ", "
              << blueFinal.z << ")"
              << std::endl;

    // 蓝队应该在真正发生碰撞之前停止
    assert(blueFinal.x == 4930);
    assert(blueFinal.y == 3070);

    // 红队没有移动
    assert(red.getPosition().x == 4500);
    assert(red.getPosition().y == 3500);

    // 检查最终机器人之间没有真正重叠
    assert(
        !isOBBOverlap(
            blue.getCollisionOBB(),
            red.getCollisionOBB()
        )
    );

    std::cout << "Battle OBB collision test passed!"
              << std::endl;

    return 0;
}