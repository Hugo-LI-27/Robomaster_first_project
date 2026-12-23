#include "Battle.h"
#include "Map.h"
#include "OBB.h"
#include "Robot.h"
#include "Team.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

namespace {
enum RobotId { A, B, C };
using Order = std::array<RobotId, 3>;

void assertPosition(const Robot& robot, const Position& expected) {
    const Position actual = robot.getPosition();
    assert(actual.x == expected.x);
    assert(actual.y == expected.y);
    assert(actual.z == expected.z);
}

void assertNoOverlap(const Robot& a, const Robot& b, const Robot& c) {
    assert(!isOBBOverlap(a.getCollisionOBB(), b.getCollisionOBB()));
    assert(!isOBBOverlap(a.getCollisionOBB(), c.getCollisionOBB()));
    assert(!isOBBOverlap(b.getCollisionOBB(), c.getCollisionOBB()));
}

void testChainCollision(const Order& order) {
    Map battlefield(12000, 8000);
    Team blueTeam(Position{1000, 4000, 0}, 100);
    Team redTeam(Position{11000, 4000, 0}, 100);
    const Position startA{1000, 2000, 0};
    const Position startB{1620, 2000, 0};
    const Position startC{2240, 2000, 0};
    const Position targetA{1050, 2000, 0};
    const Position targetB{1670, 2000, 0};

    std::array<std::unique_ptr<Robot>, 3> robots{
        std::make_unique<Robot>(startA, 100, 50),
        std::make_unique<Robot>(startB, 100, 50),
        std::make_unique<Robot>(startC, 100, 50)
    };
    // 转移 unique_ptr 时机器人本身不会移动，引用始终对应原来的 A、B、C。
    Robot& a = *robots[A];
    Robot& b = *robots[B];
    Robot& c = *robots[C];

    // resolveRound 先收集蓝队再收集红队。前两台入蓝队，最后一台入红队。
    blueTeam.addRobot(std::move(robots[order[0]]));
    blueTeam.addRobot(std::move(robots[order[1]]));
    redTeam.addRobot(std::move(robots[order[2]]));
    Battle battle(blueTeam, redTeam, battlefield);

    std::cout << "\tOrder: ";
    for (RobotId id : order) {
        std::cout << "ABC"[id];
    }
    std::cout << std::endl;
    assert(a.getHp() > 0 && b.getHp() > 0 && c.getHp() > 0);
    assertNoOverlap(a, b, c);

    // 两个目标均可通行。同步前进时只有 B 撞上 C，B 退回后才会挡住 A。
    const OBB nextA = a.getCollisionOBBAt(targetA, a.getOrientation());
    const OBB nextB = b.getCollisionOBBAt(targetB, b.getOrientation());
    assert(battlefield.canRobotStandAt(nextA, a.getCollisionBoxAt(targetA)));
    assert(battlefield.canRobotStandAt(nextB, b.getCollisionBoxAt(targetB)));
    assert(!isOBBOverlap(nextA, nextB));
    assert(!isOBBOverlap(nextA, c.getCollisionOBB()));
    assert(isOBBOverlap(nextB, c.getCollisionOBB()));
    assert(isOBBOverlap(nextA, b.getCollisionOBB()));

    std::string message;
    const bool submittedA = battle.submitMove(a, targetA, message);
    const bool submittedB = battle.submitMove(b, targetB, message);
    assert(submittedA);
    assert(submittedB);
    // C 不提交任何指令，作为静止的阻挡者参与碰撞检测。
    battle.resolveRound();

    std::cout << "\tFinal X: A=" << a.getPosition().x
              << " B=" << b.getPosition().x << " C=" << c.getPosition().x << std::endl;
    assertPosition(a, startA);
    assertPosition(b, startB);
    assertPosition(c, startC);
    assertNoOverlap(a, b, c);
    assert(!battle.isBattleOver());
    assert(battle.getRoundNumber() == 2);
}
} // namespace

int main() {
    Order order{A, B, C};
    do {
        testChainCollision(order);
    } while (std::next_permutation(order.begin(), order.end()));

    std::cout << "\tBattle chain collision test passed!" << std::endl;
    return 0;
}
