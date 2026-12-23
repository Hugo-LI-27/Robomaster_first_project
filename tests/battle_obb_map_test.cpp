#include "Battle.h"
#include "Team.h"
#include "Robot.h"
#include "Map.h"
#include "Terrain.h"
#include <iostream>
#include <cassert>
#include <cmath>
#include <memory>

// 设置机器人水平朝向为45度
void setYaw45(Robot& robot){
    RobotOrientation orientation = robot.getOrientation();
    orientation.yaw = std::atan2(1.0, 1.0);
    robot.setOrientation(orientation);
}

// 测试一：AABB误判碰撞，但OBB允许正常通行
void testFalseCollision(){
    Map battlefield(12000, 8000);

    Team blueTeam(Position{1000, 4000, 0}, 100);
    Team redTeam(Position{11000, 4000, 0}, 100);

    // 创建双方机器人，由Team独占管理
    blueTeam.addRobot(std::make_unique<Robot>(
        Position{2000, 2000, 0}, 100, 50));

    redTeam.addRobot(std::make_unique<Robot>(
        Position{7000, 7000, 0}, 100, 50));

    Robot& robot = blueTeam.getRobot(0);
    setYaw45(robot);

    // 设置会造成传统AABB误判的障碍物
    AABB obstacle{2750, 2780, 2250, 2280, 0, 700};
    assert(battlefield.addObstacle(obstacle));

    Position targetPosition{2500, 2000, 0};

    // 验证传统AABB认为发生碰撞
    AABB terrainBox = robot.getCollisionBoxAt(targetPosition);
    assert(battlefield.isObstacle(terrainBox));

    // 验证旋转后的OBB实际上没有发生碰撞
    OBB robotBox = robot.getCollisionOBBAt(
        targetPosition, robot.getOrientation());

    assert(!battlefield.isObstacle(robotBox));

    // 验证新版联合通行接口允许通过
    assert(battlefield.canRobotStandAt(robotBox, terrainBox));

    Battle battle(blueTeam, redTeam, battlefield);
    std::string message;

    assert(battle.submitMove(robot, targetPosition, message));

    battle.resolveRound();

    // 验证机器人成功到达目标位置
    assert(robot.getPosition().x == 2500);
    assert(robot.getPosition().y == 2000);
    assert(robot.getPosition().z == 0);
    assert(battle.getRoundNumber() == 2);

    // 验证移动没有改变水平朝向
    assert(std::abs(robot.getOrientation().yaw -
                    std::atan2(1.0, 1.0)) < 1e-6);

    std::cout << "\tOBB false collision test passed!" << std::endl;
}

// 测试二：OBB真实碰撞，机器人停在最后安全位置
void testActualCollision(){
    Map battlefield(12000, 8000);

    Team blueTeam(Position{1000, 4000, 0}, 100);
    Team redTeam(Position{11000, 4000, 0}, 100);

    blueTeam.addRobot(std::make_unique<Robot>(
        Position{2000, 2000, 0}, 100, 50));

    redTeam.addRobot(std::make_unique<Robot>(
        Position{7000, 7000, 0}, 100, 50));

    Robot& robot = blueTeam.getRobot(0);
    setYaw45(robot);

    // 在机器人移动路径前方设置真实障碍物
    AABB obstacle{2700, 2730, 1980, 2020, 0, 700};
    assert(battlefield.addObstacle(obstacle));

    Position targetPosition{2500, 2000, 0};

    Battle battle(blueTeam, redTeam, battlefield);
    std::string message;

    assert(battle.submitMove(robot, targetPosition, message));

    battle.resolveRound();

    // 机器人应在发生碰撞前停止
    assert(robot.getPosition().x == 2250);

    // 验证最终位置没有发生碰撞
    assert(!battlefield.isObstacle(robot.getCollisionOBB()));

    assert(battle.getRoundNumber() == 2);

    std::cout << "\tFinal X: "
              << robot.getPosition().x << std::endl;
    std::cout << "\tOBB actual collision test passed!" << std::endl;
}

// 测试三：旋转后的机器人不能超出地图边界
void testMapBoundary(){
    Map battlefield(12000, 8000);

    Team blueTeam(Position{1000, 4000, 0}, 100);
    Team redTeam(Position{11000, 4000, 0}, 100);

    blueTeam.addRobot(std::make_unique<Robot>(
        Position{1000, 2000, 0}, 100, 50));

    redTeam.addRobot(std::make_unique<Robot>(
        Position{7000, 7000, 0}, 100, 50));

    Robot& robot = blueTeam.getRobot(0);
    setYaw45(robot);

    Position targetPosition{300, 2000, 0};

    Battle battle(blueTeam, redTeam, battlefield);
    std::string message;

    assert(battle.submitMove(robot, targetPosition, message));

    battle.resolveRound();

    // 旋转后车体的水平半径约为424mm
    // 因此机器人应停在x=450，而不能继续移动到400
    assert(robot.getPosition().x == 450);

    // 验证最终旋转车体没有超出地图
    AABB boundingBox = getAABBFromOBB(robot.getCollisionOBB());

    assert(boundingBox.minX >= 0);

    std::cout << "\tFinal X: "
              << robot.getPosition().x << std::endl;
    std::cout << "\tOBB map boundary test passed!" << std::endl;
}

// 添加沿X轴向上的测试坡道
void addTestRamp(Map& battlefield){
    TerrainRegion ramp;

    ramp.type = TerrainType::Ramp;

    // 坡道水平长度1000mm
    ramp.minX = 2000;
    ramp.maxX = 3000;

    ramp.minY = 1000;
    ramp.maxY = 3000;

    // 坡道高度从0mm上升至500mm
    ramp.startHeight = 0;
    ramp.endHeight = 500;

    ramp.rampDirection = RampDirection::AlongX;

    assert(battlefield.getTerrain().addRegion(ramp));
}

// 测试四：上坡姿态写回、yaw保留以及离坡姿态恢复
void testRampOrientation(){
    Map battlefield(12000, 8000);

    addTestRamp(battlefield);

    // 在坡道末端添加高度为500mm的高地
    TerrainRegion highland;

    highland.type = TerrainType::Highland;
    highland.minX = 3001;
    highland.maxX = 5000;
    highland.minY = 1000;
    highland.maxY = 3000;
    highland.startHeight = 500;
    highland.endHeight = 500;

    assert(battlefield.getTerrain().addRegion(highland));

    Team blueTeam(Position{1000, 4000, 0}, 100);
    Team redTeam(Position{11000, 4000, 0}, 100);

    blueTeam.addRobot(std::make_unique<Robot>(
        Position{1500, 2000, 0}, 100, 50));

    redTeam.addRobot(std::make_unique<Robot>(
        Position{7000, 7000, 0}, 100, 50));

    Robot& robot = blueTeam.getRobot(0);

    // 设置非零yaw，验证坡面姿态更新不会覆盖yaw
    RobotOrientation initialOrientation;
    initialOrientation.yaw = 0.2;
    robot.setOrientation(initialOrientation);

    Battle battle(blueTeam, redTeam, battlefield);
    std::string message;

    // 第一回合：移动至坡道中间
    assert(battle.submitMove(
        robot, Position{2500, 2000, 0}, message));

    battle.resolveRound();

    // 验证位置和地面高度
    assert(robot.getPosition().x == 2500);
    assert(robot.getPosition().z == 250);

    RobotOrientation actual = robot.getOrientation();

    // 理论坡角为atan2(高度差, 水平长度)
    double expectedPitch = std::atan2(500.0, 1000.0);

    // 验证坡面姿态正确写回
    assert(std::abs(actual.pitch - expectedPitch) < 1e-6);
    assert(std::abs(actual.roll) < 1e-6);
    assert(std::abs(actual.yaw - 0.2) < 1e-6);

    std::cout << "\tRamp height: "
              << robot.getPosition().z << std::endl;
    std::cout << "\tRamp pitch: "
              << actual.pitch << " rad" << std::endl;
    std::cout << "\tRamp orientation test passed!" << std::endl;

    // 第二回合：离开坡道并进入高地
    assert(battle.submitMove(
        robot, Position{3500, 2000, 0}, message));

    battle.resolveRound();

    actual = robot.getOrientation();

    // 验证机器人进入高地
    assert(robot.getPosition().x == 3500);
    assert(robot.getPosition().z == 500);

    // 验证离开坡道后车体恢复水平，yaw保持不变
    assert(std::abs(actual.pitch) < 1e-6);
    assert(std::abs(actual.roll) < 1e-6);
    assert(std::abs(actual.yaw - 0.2) < 1e-6);

    assert(battle.getRoundNumber() == 3);

    std::cout << "\tRamp exit orientation test passed!" << std::endl;
}

// 测试五：坡脚处OBB最低点为负数时仍然允许通行
void testRampEntrance(){
    Map battlefield(12000, 8000);

    addTestRamp(battlefield);

    Robot robot(Position{1500, 2000, 0}, 100, 50);

    // 获取坡脚位置及对应的地形姿态
    Position samplePosition{2000, 2000, 0};

    RobotOrientation sampleOrientation =
        battlefield.getTerrain().getOrientationAt(samplePosition);

    AABB terrainBox = robot.getCollisionBoxAt(samplePosition);

    OBB robotBox = robot.getCollisionOBBAt(
        samplePosition, sampleOrientation);

    AABB boundingBox = getAABBFromOBB(robotBox);

    // 验证倾斜后旋转车体的最低点确实小于0
    assert(boundingBox.minZ < 0);

    // 原有完整三维边界检测会拒绝该位置
    assert(!battlefield.isInside(robotBox));

    // 新版联合通行检测允许简化模型中的坡脚通行
    assert(battlefield.canRobotStandAt(robotBox, terrainBox));

    std::cout << "\tOBB minimum Z: "
              << boundingBox.minZ << std::endl;
    std::cout << "\tRamp entrance test passed!" << std::endl;
}

// 测试六：坡脚受阻后的位置和姿态恢复
void testBlockedOrientation(){
    Map battlefield(12000, 8000);

    addTestRamp(battlefield);

    // 在坡脚前方设置障碍物
    AABB obstacle{2255, 2300, 1900, 2100, 0, 700};
    assert(battlefield.addObstacle(obstacle));

    Team blueTeam(Position{1000, 4000, 0}, 100);
    Team redTeam(Position{11000, 4000, 0}, 100);

    blueTeam.addRobot(std::make_unique<Robot>(
        Position{1500, 2000, 0}, 100, 50));

    redTeam.addRobot(std::make_unique<Robot>(
        Position{7000, 7000, 0}, 100, 50));

    Robot& robot = blueTeam.getRobot(0);

    Position targetPosition{2500, 2000, 0};

    std::string message;

    // tryMove要求整条路径均合法，因此受阻后应整次拒绝
    assert(!robot.tryMove(targetPosition, battlefield, message));

    // 验证真实位置和姿态均没有被临时采样修改
    assert(robot.getPosition().x == 1500);
    assert(robot.getPosition().z == 0);
    assert(std::abs(robot.getOrientation().pitch) < 1e-6);
    assert(std::abs(robot.getOrientation().roll) < 1e-6);

    // tryMove失败后不消耗行动机会
    assert(robot.getActionState() == ActionState::Ready);

    std::cout << "\tRobot tryMove rollback test passed!" << std::endl;

    Battle battle(blueTeam, redTeam, battlefield);

    assert(battle.submitMove(robot, targetPosition, message));

    battle.resolveRound();

    // Battle允许部分移动，但必须停在最后安全位置
    assert(robot.getPosition().x == 1950);
    assert(robot.getPosition().z == 0);

    // 机器人尚未进入坡道，因此不能保留预测的倾斜姿态
    assert(std::abs(robot.getOrientation().pitch) < 1e-6);
    assert(std::abs(robot.getOrientation().roll) < 1e-6);

    assert(!battlefield.isObstacle(robot.getCollisionOBB()));
    assert(battle.getRoundNumber() == 2);

    std::cout << "\tFinal X: "
              << robot.getPosition().x << std::endl;
    std::cout << "\tBattle blocked orientation test passed!" << std::endl;
}

int main(){
    // 依次运行各项专项测试
    testFalseCollision();
    testActualCollision();
    testMapBoundary();
    testRampOrientation();
    testRampEntrance();
    testBlockedOrientation();

    std::cout << "\tAll Battle OBB map tests passed!" << std::endl;

    return 0;
}