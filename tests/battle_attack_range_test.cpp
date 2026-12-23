#include "Battle.h"
#include "HeavyRobot.h"
#include "InfantryRobot.h"
#include "Map.h"
#include "Robot.h"
#include "SentryRobot.h"
#include "Team.h"
#include "Terrain.h"
#include <cassert>
#include <iostream>
#include <memory>
#include <string>
#include <utility>

namespace {
constexpr Position origin{2000, 2000, 0};

// 预期值由测试给出，避免用被测函数的返回值推导自己的预期结果。
void testDirectAttack(Robot& attacker, int rangeMm, int damage) {
    assert(attacker.getAttackRange() * 1000 == rangeMm);
    assert(attacker.getAttackDamage() == damage);
    const int limitX = origin.x + rangeMm;
    const int ammo = attacker.getAmmo();
    Robot target(Position{limitX + 1, origin.y, 0}, 100, 5);
    std::string message;

    // 超出 1 mm 时直接攻击失败，同一次行动仍可攻击射程内的目标。
    assert(!attacker.isTargetInRange(target));
    const bool acceptedOutside = attacker.attack(target, message);
    assert(!acceptedOutside);
    assert(message == "The target is out of the attack range!");
    assert(target.getHp() == 100);
    assert(attacker.getAmmo() == ammo);
    assert(attacker.getActionState() == ActionState::Ready);

    target.moveTo({limitX, origin.y, 0});
    assert(attacker.isTargetInRange(target));
    const bool atLimit = attacker.attack(target, message);
    assert(atLimit);
    assert(target.getHp() == 100 - damage);
    assert(attacker.getAmmo() == ammo - 1);
    assert(attacker.getActionState() == ActionState::Acted);

    attacker.resetActionState();
    target.moveTo({limitX - 1, origin.y, 0});
    assert(attacker.isTargetInRange(target));
    const bool inside = attacker.attack(target, message);
    assert(inside);
    assert(target.getHp() == 100 - 2 * damage);
    assert(attacker.getAmmo() == ammo - 2);
    assert(attacker.getActionState() == ActionState::Acted);
    std::cout << "\t" << attacker.getRobotType() << " direct: " << rangeMm
              << " mm, damage " << damage << std::endl;
}

void testHeightDifference() {
    // 水平分量 480、640 mm 合成 800 mm。高度差为 600 mm 时三维距离恰好 1000 mm。
    Robot low(origin, 100, 5);
    Robot high(Position{2480, 2640, 601}, 100, 5);
    std::string message;
    assert(!low.isTargetInRange(high));
    assert(!high.isTargetInRange(low));
    const bool acceptedAboveLimit = high.attack(low, message);
    assert(!acceptedAboveLimit);
    assert(low.getHp() == 100);
    assert(high.getAmmo() == 5);
    assert(high.getActionState() == ActionState::Ready);

    high.moveTo({2480, 2640, 600});
    assert(low.isTargetInRange(high));
    assert(high.isTargetInRange(low));
    const bool hit = high.attack(low, message);
    assert(hit);
    assert(low.getHp() == 80);
    assert(high.getAmmo() == 4);
    std::cout << "\t3D range boundary passed" << std::endl;
}

void testMovingTarget(std::unique_ptr<Robot> shooter, int rangeMm, int damage) {
    Map battlefield(12000, 8000);
    Team blue(Position{1000, 4000, 0}, 100);
    Team red(Position{11000, 4000, 0}, 100);
    const int limitX = origin.x + rangeMm;
    blue.addRobot(std::move(shooter));
    red.addRobot(std::make_unique<Robot>(Position{limitX + 101, origin.y, 0}, 100, 5));
    Battle battle(blue, red, battlefield);
    Robot& attacker = blue.getRobot(0);
    Robot& target = red.getRobot(0);
    const int ammo = attacker.getAmmo();
    std::string message;

    // 第一回合先提交攻击。目标走完 50 + 50 + 1 mm，最后一步才进入射程。
    assert(!attacker.isTargetInRange(target));
    const bool shotIn = battle.submitAttack(attacker, target, message);
    assert(shotIn);
    assert(attacker.getAmmo() == ammo - 1);
    assert(attacker.getActionState() == ActionState::Acted);
    const bool moveIn = battle.submitMove(target, {limitX, origin.y, 0}, message);
    assert(moveIn);
    assert(target.getPosition().x == limitX + 101);
    assert(target.getHp() == 100);
    battle.resolveRound();
    assert(target.getPosition().x == limitX);
    assert(attacker.isTargetInRange(target));
    assert(target.getHp() == 100 - damage);
    assert(attacker.getAmmo() == ammo - 1);
    assert(attacker.getActionState() == ActionState::Ready);
    assert(target.getActionState() == ActionState::Ready);
    assert(battle.getRoundNumber() == 2);

    // 第二回合交换提交顺序。射击时目标仍在边界上，结算时越界 1 mm，弹药不退。
    const bool moveOut = battle.submitMove(target, {limitX + 1, origin.y, 0}, message);
    assert(moveOut);
    const bool shotOut = battle.submitAttack(attacker, target, message);
    assert(shotOut);
    assert(target.getPosition().x == limitX);
    assert(attacker.isTargetInRange(target));
    assert(target.getHp() == 100 - damage);
    assert(attacker.getAmmo() == ammo - 2);
    assert(attacker.getActionState() == ActionState::Acted);
    battle.resolveRound();
    assert(target.getPosition().x == limitX + 1);
    assert(!attacker.isTargetInRange(target));
    assert(target.getHp() == 100 - damage);
    assert(attacker.getAmmo() == ammo - 2);
    assert(attacker.getActionState() == ActionState::Ready);
    assert(target.getActionState() == ActionState::Ready);
    assert(battle.getRoundNumber() == 3);
    std::cout << "\t" << attacker.getRobotType() << " moving target passed" << std::endl;
}

void testUphillTarget(int height, int expectedHp) {
    // 两次使用相同的 XY 路径，移动指令中的 z 都是 0。坡顶高度相差 1 mm。
    Map battlefield(12000, 8000);
    TerrainRegion ramp;
    ramp.type = TerrainType::Ramp;
    ramp.minX = 2400;
    ramp.maxX = 3400;
    ramp.minY = 1500;
    ramp.maxY = 2000;
    ramp.endHeight = height;
    ramp.rampDirection = RampDirection::AlongY;
    const bool added = battlefield.getTerrain().addRegion(ramp);
    assert(added);
    Team blue(Position{1000, 4000, 0}, 100);
    Team red(Position{11000, 4000, 0}, 100);
    blue.addRobot(std::make_unique<Robot>(origin, 100, 5));
    red.addRobot(std::make_unique<Robot>(Position{2800, 1500, 0}, 100, 5));
    Battle battle(blue, red, battlefield);
    Robot& attacker = blue.getRobot(0);
    Robot& target = red.getRobot(0);
    std::string message;
    assert(attacker.isTargetInRange(target));
    const bool shot = battle.submitAttack(attacker, target, message);
    const bool move = battle.submitMove(target, {2800, 2000, 0}, message);
    assert(shot && move);
    battle.resolveRound();
    const Position end = target.getPosition();
    assert(end.x == 2800 && end.y == 2000 && end.z == height);
    assert(target.getHp() == expectedHp);
    assert(attacker.getAmmo() == 4);
    std::cout << "\tUphill target: z=" << end.z << ", HP=" << target.getHp() << std::endl;
}

void testBlockedApproach() {
    // 预定终点在射程内，但目标被墙挡在射程外。结算必须使用实际停靠点。
    Map battlefield(12000, 8000);
    const bool added = battlefield.addObstacle({2760, 2770, 1950, 2050, 0, 700});
    assert(added);
    Team blue(Position{1000, 4000, 0}, 100);
    Team red(Position{11000, 4000, 0}, 100);
    blue.addRobot(std::make_unique<Robot>(origin, 100, 5));
    red.addRobot(std::make_unique<Robot>(Position{3300, 2000, 0}, 100, 5));
    Battle battle(blue, red, battlefield);
    Robot& attacker = blue.getRobot(0);
    Robot& target = red.getRobot(0);
    std::string message;
    const bool shot = battle.submitAttack(attacker, target, message);
    const bool move = battle.submitMove(target, {2900, 2000, 0}, message);
    assert(shot && move);
    battle.resolveRound();
    assert(target.getPosition().x == 3100);
    assert(!attacker.isTargetInRange(target));
    assert(target.getHp() == 100);
    assert(attacker.getAmmo() == 4);
    std::cout << "\tBlocked approach passed" << std::endl;
}

void testSimultaneousDefeat(bool redFirst) {
    Map battlefield(12000, 8000);
    Team blue(Position{1000, 4000, 0}, 100);
    Team red(Position{11000, 4000, 0}, 100);
    blue.addRobot(std::make_unique<HeavyRobot>(origin));
    red.addRobot(std::make_unique<SentryRobot>(Position{5000, 2000, 0}));
    Battle battle(blue, red, battlefield);
    Robot& heavy = blue.getRobot(0);
    Robot& sentry = red.getRobot(0);
    // 两台车的剩余生命值分别恰好等于对方的一发伤害。
    heavy.takeDamage(165);
    sentry.takeDamage(110);
    Robot& first = redFirst ? sentry : heavy;
    Robot& second = redFirst ? heavy : sentry;
    std::string message;
    const bool firstShot = battle.submitAttack(first, second, message);
    const bool secondShot = battle.submitAttack(second, first, message);
    assert(firstShot && secondShot);
    assert(heavy.getHp() == 15 && sentry.getHp() == 40);
    assert(heavy.getAmmo() == 9 && sentry.getAmmo() == 23);
    assert(!battle.isBattleOver());
    battle.resolveRound();
    assert(heavy.getHp() == 0);
    assert(sentry.getHp() == 0);
    assert(battle.isBattleOver());
    assert(battle.getBattleResult() == "Draw!");
    std::cout << "\tSimultaneous defeat passed, first: " << first.getRobotType() << std::endl;
}

void testRejectedOrders() {
    // 三台车两两均在射程内，避免距离影响拒绝原因。
    Map battlefield(12000, 8000);
    Team blue(Position{1000, 4000, 0}, 100);
    Team red(Position{11000, 4000, 0}, 100);
    blue.addRobot(std::make_unique<Robot>(origin, 100, 5));
    blue.addRobot(std::make_unique<Robot>(Position{2000, 2700, 0}, 100, 0));
    red.addRobot(std::make_unique<Robot>(Position{2700, 2000, 0}, 100, 5));
    Battle battle(blue, red, battlefield);
    Robot& attacker = blue.getRobot(0);
    Robot& ally = blue.getRobot(1);
    Robot& enemy = red.getRobot(0);
    std::string message;

    const bool selfShot = battle.submitAttack(attacker, attacker, message);
    assert(!selfShot);
    assert(message == "You can't attack yourself!");
    assert(attacker.getAmmo() == 5 && attacker.getActionState() == ActionState::Ready);
    const bool friendlyShot = battle.submitAttack(attacker, ally, message);
    assert(!friendlyShot);
    assert(message == "Attacker and target must belong to the opposing team!");
    assert(attacker.getAmmo() == 5 && attacker.getActionState() == ActionState::Ready);
    const bool emptyShot = battle.submitAttack(ally, enemy, message);
    assert(!emptyShot);
    assert(message == "Not enough ammo!");
    assert(ally.getAmmo() == 0 && ally.getActionState() == ActionState::Ready);

    // 本回合只有第一发合法。攻击后不能再次攻击或移动，移动后也不能攻击。
    const bool shot = battle.submitAttack(attacker, enemy, message);
    assert(shot);
    const bool repeated = battle.submitAttack(attacker, enemy, message);
    assert(!repeated);
    const bool moveAfterShot = battle.submitMove(attacker, {1900, 2000, 0}, message);
    assert(!moveAfterShot);
    assert(attacker.getAmmo() == 4 && attacker.getActionState() == ActionState::Acted);
    const bool move = battle.submitMove(enemy, {2800, 2000, 0}, message);
    assert(move);
    const bool shotAfterMove = battle.submitAttack(enemy, attacker, message);
    assert(!shotAfterMove);
    assert(enemy.getAmmo() == 5 && enemy.getActionState() == ActionState::Acted);
    assert(enemy.getHp() == 100);
    battle.resolveRound();
    assert(attacker.getPosition().x == 2000 && enemy.getPosition().x == 2800);
    assert(attacker.getHp() == 100 && ally.getHp() == 100);
    assert(enemy.getHp() == 80);
    assert(attacker.getAmmo() == 4 && ally.getAmmo() == 0 && enemy.getAmmo() == 5);
    std::cout << "\tRejected orders passed" << std::endl;
}
} // namespace

int main() {
    Robot basic(origin, 100, 5);
    HeavyRobot heavy(origin);
    InfantryRobot infantry(origin);
    SentryRobot sentry(origin);
    testDirectAttack(basic, 1000, 20);
    testDirectAttack(heavy, 3000, 40);
    testDirectAttack(infantry, 3000, 20);
    testDirectAttack(sentry, 5000, 15);
    testHeightDifference();

    testMovingTarget(std::make_unique<Robot>(origin, 100, 5), 1000, 20);
    testMovingTarget(std::make_unique<HeavyRobot>(origin), 3000, 40);
    testMovingTarget(std::make_unique<InfantryRobot>(origin), 3000, 20);
    testMovingTarget(std::make_unique<SentryRobot>(origin), 5000, 15);
    testUphillTarget(600, 80);
    testUphillTarget(601, 100);
    testBlockedApproach();
    testSimultaneousDefeat(false);
    testSimultaneousDefeat(true);
    testRejectedOrders();
    std::cout << "\tBattle attack range test passed!" << std::endl;
    return 0;
}
