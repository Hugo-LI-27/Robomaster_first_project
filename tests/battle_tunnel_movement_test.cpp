
#include "Battle.h"
#include "Robot.h"
#include "Team.h"
#include "Map.h"
#include "Terrain.h"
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
            Position{1500, 2000, 0}, 100, 50
        )
    );

    // 创建红队机器人
    redTeam.addRobot(
        std::make_unique<Robot>(
            Position{1500, 5000, 0}, 100, 50
        )
    );

    // 获取机器人引用
    Robot& blue = blueTeam.getRobot(0);
    Robot& red = redTeam.getRobot(0);

    // 根据碰撞箱计算机器人的实际高度
    AABB robotBox = blue.getCollisionBox();

    int robotHeight = robotBox.maxZ - robotBox.minZ;

    assert(robotHeight > 1);

    // 创建蓝队可以通过的隧道
    TerrainRegion safeTunnel;

    safeTunnel.type = TerrainType::Tunnel;

    safeTunnel.minX = 2000;
    safeTunnel.maxX = 2500;

    safeTunnel.minY = 1500;
    safeTunnel.maxY = 2500;

    safeTunnel.startHeight = 0;
    safeTunnel.ceilingHeight = robotHeight + 100;

    // 创建红队无法通过的隧道
    TerrainRegion lowTunnel;

    lowTunnel.type = TerrainType::Tunnel;

    lowTunnel.minX = 2000;
    lowTunnel.maxX = 2500;

    lowTunnel.minY = 4500;
    lowTunnel.maxY = 5500;

    lowTunnel.startHeight = 0;
    lowTunnel.ceilingHeight = robotHeight - 1;

    // 将两个隧道添加到地图
    assert(battlefield.getTerrain().addRegion(safeTunnel));
    assert(battlefield.getTerrain().addRegion(lowTunnel));

    // 检查蓝队机器人能够通过隧道
    assert(
        battlefield.getTerrain().canStandAt(
            Position{2000, 2000, 0},
            robotHeight
        )
    );

    // 检查红队机器人无法通过低矮隧道
    assert(
        !battlefield.getTerrain().canStandAt(
            Position{2000, 5000, 0},
            robotHeight
        )
    );

    // 创建战斗
    Battle battle(blueTeam, redTeam, battlefield);

    std::string message;

    // 设置两台机器人的目标位置
    Position blueTarget{2000, 2000, 0};
    Position redTarget{2000, 5000, 0};

    // 提交蓝队移动指令
    assert(battle.submitMove(blue, blueTarget, message));

    // 提交红队移动指令
    assert(battle.submitMove(red, redTarget, message));

    // 检查提交指令后真实位置没有改变
    assert(blue.getPosition().x == 1500);
    assert(red.getPosition().x == 1500);

    // 统一结算本回合
    battle.resolveRound();

    // 输出最终位置
    std::cout << "Blue final position: ("
              << blue.getPosition().x << ", "
              << blue.getPosition().y << ", "
              << blue.getPosition().z << ")"
              << std::endl;

    std::cout << "Red final position: ("
              << red.getPosition().x << ", "
              << red.getPosition().y << ", "
              << red.getPosition().z << ")"
              << std::endl;

    // 检查蓝队机器人成功通过隧道
    assert(blue.getPosition().x == 2000);

    // 检查红队机器人没有进入低矮隧道
    assert(red.getPosition().x == 1700);

    // 检查两台机器人高度没有发生异常变化
    assert(blue.getPosition().z == 0);
    assert(red.getPosition().z == 0);

    // 检查行动状态
    assert(blue.getActionState() == ActionState::Ready);
    assert(red.getActionState() == ActionState::Ready);

    // 检查回合数
    assert(battle.getRoundNumber() == 2);

    std::cout << "Battle tunnel movement test passed!"
              << std::endl;

    return 0;
}
