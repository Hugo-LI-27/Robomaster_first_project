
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

    // 创建高地区域
    TerrainRegion highland;

    highland.type = TerrainType::Highland;

    highland.minX = 2000;
    highland.maxX = 4000;

    highland.minY = 1500;
    highland.maxY = 2500;

    highland.startHeight = 500;

    // 将高地添加到地图
    assert(battlefield.getTerrain().addRegion(highland));

    // 检查普通地面高度
    assert(
        battlefield.getTerrain().getSurfaceHeight(
            Position{1500, 2000, 0}
        ) == 0
    );

    // 检查高地高度
    assert(
        battlefield.getTerrain().getSurfaceHeight(
            Position{3000, 2000, 0}
        ) == 500
    );

    // 创建双方队伍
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

    // 蓝队机器人移动到高地区域
    Position targetPosition{2000, 2000, 0};

    // 提交移动指令
    // 提交移动指令，并保存提交结果
    bool moveSubmitted = battle.submitMove(blue, targetPosition, message);

    // 输出移动指令提交结果
    std::cout << "Submit move result: "
          << (moveSubmitted ? "Success" : "Failed")
          << std::endl;

    // 输出提交失败的具体原因
    std::cout << "Submit move message: "
          << message << std::endl;

    // 输出目标位置的地形高度
    std::cout << "Target terrain height: "
          << battlefield.getTerrain().getSurfaceHeight(targetPosition)
          << std::endl;

    // 如果提交失败，就停止测试
    if(!moveSubmitted){
        return 1;
    }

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

    // 检查机器人已经到达高地
    assert(blue.getPosition().x == 2000);
    assert(blue.getPosition().y == 2000);

    // 检查Z轴自动更新到高地高度
    assert(blue.getPosition().z == 500);

    // 检查机器人能够在高地合法站立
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

    std::cout << "Battle highland movement test passed!"
              << std::endl;

    return 0;
}
