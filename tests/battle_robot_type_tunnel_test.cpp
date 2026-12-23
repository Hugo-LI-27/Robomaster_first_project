
#include "Battle.h"
#include "Robot.h"
#include "Team.h"
#include "Map.h"
#include "Terrain.h"
#include "HeavyRobot.h"
#include "InfantryRobot.h"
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

    // 创建蓝队 Infantry
    blueTeam.addRobot(
        std::make_unique<InfantryRobot>(
            Position{1500, 2000, 0}
        )
    );

    // 创建红队 Heavy
    redTeam.addRobot(
        std::make_unique<HeavyRobot>(
            Position{1500, 5000, 0}
        )
    );

    // 获取机器人引用
    Robot& infantry = blueTeam.getRobot(0);
    Robot& heavy = redTeam.getRobot(0);

    // 获取两台机器人的实际碰撞箱
    AABB infantryBox = infantry.getCollisionBox();
    AABB heavyBox = heavy.getCollisionBox();

    // 根据碰撞箱计算机器人高度
    int infantryHeight = infantryBox.maxZ - infantryBox.minZ;
    int heavyHeight = heavyBox.maxZ - heavyBox.minZ;

    // 检查两种机器人的高度差异
    assert(infantryHeight == 600);
    assert(heavyHeight == 700);

    // 设置统一的隧道顶部高度
    const int tunnelCeiling = 650;

    // 创建 Infantry 所在的隧道
    TerrainRegion infantryTunnel;

    infantryTunnel.type = TerrainType::Tunnel;
    infantryTunnel.minX = 2000;
    infantryTunnel.maxX = 3000;
    infantryTunnel.minY = 1500;
    infantryTunnel.maxY = 2500;
    infantryTunnel.startHeight = 0;
    infantryTunnel.ceilingHeight = tunnelCeiling;

    // 创建 Heavy 所在的隧道
    TerrainRegion heavyTunnel;

    heavyTunnel.type = TerrainType::Tunnel;
    heavyTunnel.minX = 2000;
    heavyTunnel.maxX = 3000;
    heavyTunnel.minY = 4500;
    heavyTunnel.maxY = 5500;
    heavyTunnel.startHeight = 0;
    heavyTunnel.ceilingHeight = tunnelCeiling;

    // 将两个隧道添加到地图
    assert(battlefield.getTerrain().addRegion(infantryTunnel));
    assert(battlefield.getTerrain().addRegion(heavyTunnel));

    // 设置两台机器人的目标位置
    Position infantryTarget{2000, 2000, 0};
    Position heavyTarget{2000, 5000, 0};

    // 获取目标位置对应的碰撞箱
    AABB infantryTargetBox = infantry.getCollisionBoxAt(infantryTarget);
    AABB heavyTargetBox = heavy.getCollisionBoxAt(heavyTarget);

    // 检查 Infantry 能够通过隧道
    assert(
        battlefield.canRobotStandAt(infantryTargetBox)
    );

    // 检查 Heavy 无法通过隧道
    assert(
        !battlefield.canRobotStandAt(heavyTargetBox)
    );

    // 创建战斗
    Battle battle(blueTeam, redTeam, battlefield);

    std::string message;

    // 提交 Infantry 的移动指令
    bool infantrySubmitted = battle.submitMove(
        infantry, infantryTarget, message
    );

    std::cout << "Infantry submit: "
              << (infantrySubmitted ? "Success" : "Failed")
              << " | " << message << std::endl;

    assert(infantrySubmitted);

    // 提交 Heavy 的移动指令
    bool heavySubmitted = battle.submitMove(
        heavy, heavyTarget, message
    );

    std::cout << "Heavy submit: "
              << (heavySubmitted ? "Success" : "Failed")
              << " | " << message << std::endl;

    assert(heavySubmitted);

    // 统一结算本回合
    battle.resolveRound();

    // 输出两台机器人的最终位置
    std::cout << "Infantry final position: ("
              << infantry.getPosition().x << ", "
              << infantry.getPosition().y << ", "
              << infantry.getPosition().z << ")"
              << std::endl;

    std::cout << "Heavy final position: ("
              << heavy.getPosition().x << ", "
              << heavy.getPosition().y << ", "
              << heavy.getPosition().z << ")"
              << std::endl;

    // 检查 Infantry 成功通过隧道
    assert(infantry.getPosition().x == 2000);

    // 检查 Heavy 在身体进入隧道之前停止
    assert(heavy.getPosition().x == 1550);

    // 检查两台机器人的高度
    assert(infantry.getPosition().z == 0);
    assert(heavy.getPosition().z == 0);

    // 检查 Infantry 的碰撞箱已经进入隧道
    assert(
        infantry.getCollisionBox().maxX > infantryTunnel.minX
    );

    // 检查 Heavy 的碰撞箱没有进入隧道
    assert(
        heavy.getCollisionBox().maxX == heavyTunnel.minX
    );

    // 检查两台机器人最终都能合法站立
    assert(
        battlefield.canRobotStandAt(infantry.getCollisionBox())
    );

    assert(
        battlefield.canRobotStandAt(heavy.getCollisionBox())
    );

    // 检查行动状态
    assert(infantry.getActionState() == ActionState::Ready);
    assert(heavy.getActionState() == ActionState::Ready);

    // 检查回合数
    assert(battle.getRoundNumber() == 2);

    std::cout << "Robot type tunnel collision test passed!"
              << std::endl;

    return 0;
}
