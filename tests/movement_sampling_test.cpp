#include "Battle.h"
#include "Map.h"
#include "Robot.h"
#include "Team.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>

namespace {
constexpr Position start{2000, 2000, 0};
constexpr Position target{2101, 2000, 0};
constexpr AABB obstacle{2045, 2055, 2416, 2436, 0, 700};
const RobotOrientation yaw45{std::atan2(1.0, 1.0), 0.0, 0.0};

void assertRobotState(const Robot& robot, const Position& expected, ActionState expectedState) {
    const Position actual = robot.getPosition();
    const RobotOrientation orientation = robot.getOrientation();
    assert(robot.getActionState() == expectedState);
    assert(std::abs(orientation.yaw - yaw45.yaw) < 1e-6);
    assert(std::abs(orientation.pitch) < 1e-6);
    assert(std::abs(orientation.roll) < 1e-6);
    assert(actual.x == expected.x);
    assert(actual.y == expected.y);
    assert(actual.z == expected.z);
}

void assertSample(const Map& map, const Robot& robot, const Position& sample, bool blocked) {
    const OBB body = robot.getCollisionOBBAt(sample, yaw45);
    const AABB terrainBox = robot.getCollisionBoxAt(sample);
    assert(map.isObstacle(body) == blocked);
    assert(map.canRobotStandAt(body, terrainBox) == !blocked);
}

void testSampling(bool withObstacle) {
    Map battlefield(12000, 8000);
    if (withObstacle) {
        const bool added = battlefield.addObstacle(obstacle);
        assert(added);
    }
    std::cout << (withObstacle ? "\tWith obstacle" : "\tClear path") << std::endl;

    Robot direct(start, 100, 50);
    direct.setOrientation(yaw45);
    // 独立核对固定采样点。只有 x=2050 时，旋转车体的角会碰到这块障碍物。
    assertSample(battlefield, direct, start, false);
    assertSample(battlefield, direct, {2050, 2000, 0}, withObstacle);
    assertSample(battlefield, direct, {2100, 2000, 0}, false);
    assertSample(battlefield, direct, target, false);

    // tryMove 受阻时整次拒绝，保留行动机会。成功才消耗行动。
    std::string message;
    assertRobotState(direct, start, ActionState::Ready);
    const bool moved = direct.tryMove(target, battlefield, message);
    std::cout << "\ttryMove X = " << direct.getPosition().x << "  " << message << std::endl;
    assert(moved == !withObstacle);
    assertRobotState(direct, withObstacle ? start : target,
                     withObstacle ? ActionState::Ready : ActionState::Acted);

    // 使用另一台相同的基础 Robot。让双方均存活，以便结算后正常重置行动状态。
    Team blue(Position{1000, 4000, 0}, 100);
    Team red(Position{11000, 4000, 0}, 100);
    blue.addRobot(std::make_unique<Robot>(start, 100, 50));
    red.addRobot(std::make_unique<Robot>(Position{7000, 6000, 0}, 100, 50));
    Robot& mover = blue.getRobot(0);
    mover.setOrientation(yaw45);
    Battle battle(blue, red, battlefield);

    assertRobotState(mover, start, ActionState::Ready);
    const bool submitted = battle.submitMove(mover, target, message);
    assert(submitted);
    assertRobotState(mover, start, ActionState::Acted);
    battle.resolveRound();

    // 第一步就受阻时，最后安全点恰好是起点。移除障碍物后必须能到达终点。
    std::cout << "\tBattle X = " << mover.getPosition().x << std::endl;
    assert(!battle.isBattleOver());
    assert(battle.getRoundNumber() == 2);
    assertRobotState(mover, withObstacle ? start : target, ActionState::Ready);
}
} // namespace

int main() {
    testSampling(true);
    testSampling(false);
    std::cout << "\tMovement sampling test passed!" << std::endl;
    return 0;
}
