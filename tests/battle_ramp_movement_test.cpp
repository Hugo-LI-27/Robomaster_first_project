
#include "Battle.h"
#include "Robot.h"
#include "Team.h"
#include "Map.h"
#include "Terrain.h"
#include <iostream>
#include <cassert>
#include <memory>
#include <string>

int main(){

    // 创建地图
    Map battlefield(12000, 8000);

    // 创建一个沿X轴延伸的斜坡
    TerrainRegion ramp;

    ramp.type = TerrainType::Ramp;

    ramp.minX = 2000;
    ramp.maxX = 3000;

    ramp.minY = 1500;
    ramp.maxY = 2500;

    ramp.startHeight = 0;
    ramp.endHeight = 500;

    ramp.rampDirection = RampDirection::AlongX;

    // 将斜坡添加到地图
    assert(battlefield.getTerrain().addRegion(ramp));

    // 检查斜坡不同位置的高度
    assert(
        battlefield.getTerrain().getSurfaceHeight(
            Position{2000, 2000, 0}
        ) == 0
    );

    assert(
        battlefield.getTerrain().getSurfaceHeight(
            Position{2500, 2000, 0}
        ) == 250
    );

    assert(
        battlefield.getTerrain().getSurfaceHeight(
            Position{3000, 2000, 0}
        ) == 500
    );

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
            Position{7000, 6000, 0}, 100, 50
        )
    );

    // 创建战斗
    Battle battle(blueTeam, redTeam, battlefield);

    // 获取机器人引用
    Robot& blue = blueTeam.getRobot(0);
    Robot& red = redTeam.getRobot(0);

    std::string message;

    // 蓝队机器人沿X轴进入斜坡
    Position targetPosition{2500, 2000, 0};

    // 提交移动指令
    assert(battle.submitMove(blue, targetPosition, message));

    // 检查提交指令后真实位置没有改变
    assert(blue.getPosition().x == 1500);
    assert(blue.getPosition().z == 0);

    // 统一结算本回合
    battle.resolveRound();

    // 输出最终三维坐标
    std::cout << "Blue final position: ("
              << blue.getPosition().x << ", "
              << blue.getPosition().y << ", "
              << blue.getPosition().z << ")"
              << std::endl;

    // 检查X轴位置
    assert(blue.getPosition().x == 2500);

    // 检查Y轴位置
    assert(blue.getPosition().y == 2000);

    // 检查Z轴高度
    assert(blue.getPosition().z == 250);

    // 检查机器人最终碰撞箱可以合法站立
    assert(
        battlefield.canRobotStandAt(
            blue.getCollisionBox()
        )
    );

    // 检查红队机器人没有移动
    assert(red.getPosition().x == 7000);
    assert(red.getPosition().z == 0);

    // 检查行动状态
    assert(blue.getActionState() == ActionState::Ready);
    assert(red.getActionState() == ActionState::Ready);

    // 检查回合数
    assert(battle.getRoundNumber() == 2);

    std::cout << "Battle ramp movement test passed!"
              << std::endl;

    return 0;
}
