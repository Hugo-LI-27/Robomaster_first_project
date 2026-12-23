#include "Battle.h"
#include "Map.h"
#include "Robot.h"
#include "SupplyZone.h"
#include "Team.h"
#include <cassert>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

namespace {
constexpr Position blueCenter{2000, 2000, 0};
constexpr Position redCenter{2800, 2000, 0};

struct Arena {
    Map map{12000, 8000};
    Team blue{Position{2800, 2800, 0}, 100};
    Team red{Position{2000, 2800, 0}, 100};

    Arena(Position blueStart = blueCenter, Position redStart = redCenter) {
        const bool blueAdded = map.addSupplyZone({{1650, 2350, 1650, 2350, 0, 600}, TeamColor::Blue});
        const bool redAdded = map.addSupplyZone({{2450, 3150, 1650, 2350, 0, 600}, TeamColor::Red});
        assert(blueAdded && redAdded);
        blue.addRobot(std::make_unique<Robot>(blueStart, 100, 20));
        red.addRobot(std::make_unique<Robot>(redStart, 100, 20));
    }
};

void assertState(const Robot& robot, int hp, int ammo, ActionState action) {
    assert(robot.getHp() == hp);
    assert(robot.getAmmo() == ammo);
    assert(robot.getActionState() == action);
}

void testOwnership() {
    // 交换起点，两台车都在敌方补给区。另有一台在区外，一台未加入对局。
    Arena arena(redCenter, blueCenter);
    arena.blue.addRobot(std::make_unique<Robot>(Position{5000, 4000, 0}, 100, 20));
    Battle battle(arena.blue, arena.red, arena.map);
    Robot outsider(blueCenter, 100, 20);
    Robot* rejected[] = {&arena.blue.getRobot(0), &arena.red.getRobot(0),
                         &arena.blue.getRobot(1), &outsider};
    std::string message;
    for (Robot* robot : rejected) {
        robot->takeDamage(40);
        const bool submitted = battle.submitSupply(*robot, message);
        assert(!submitted);
        assertState(*robot, 60, 20, ActionState::Ready);
    }
    battle.resolveRound();
    for (const Robot* robot : rejected) {
        assertState(*robot, 60, 20, ActionState::Ready);
    }
}

void testDeferredSupply() {
    Arena arena;
    Battle battle(arena.blue, arena.red, arena.map);
    Robot& blue = arena.blue.getRobot(0);
    Robot& red = arena.red.getRobot(0);
    blue.takeDamage(60);
    red.takeDamage(50);
    const bool spentBlue = blue.consumeAmmo(12);
    const bool spentRed = red.consumeAmmo(14);
    assert(spentBlue && spentRed);
    std::string message;
    const bool blueSupply = battle.submitSupply(blue, message);
    const bool redSupply = battle.submitSupply(red, message);
    assert(blueSupply && redSupply);
    assertState(blue, 40, 8, ActionState::Acted);
    assertState(red, 50, 6, ActionState::Acted);

    // 目标和基地均在射程内，补给已占用这一次行动机会。
    const bool again = battle.submitSupply(blue, message);
    const bool move = battle.submitMove(blue, {1900, 2000, 0}, message);
    const bool attack = battle.submitAttack(blue, red, message);
    const bool baseAttack = battle.submitBaseAttack(blue, message);
    assert(!again && !move && !attack && !baseAttack);
    assertState(blue, 40, 8, ActionState::Acted);
    battle.resolveRound();
    assertState(blue, 70, 13, ActionState::Ready);
    assertState(red, 80, 11, ActionState::Ready);
    assert(blue.getPosition().x == blueCenter.x);
    assert(arena.red.getBase().getHp() == 100);

    // 下一回合没有提交新指令，两台车仍有恢复空间，不能重复执行旧补给。
    battle.resolveRound();
    assertState(blue, 70, 13, ActionState::Ready);
    assertState(red, 80, 11, ActionState::Ready);
}

void testFullAndPartialResources() {
    Arena arena;
    Battle battle(arena.blue, arena.red, arena.map);
    Robot& blue = arena.blue.getRobot(0);
    Robot& red = arena.red.getRobot(0);
    std::string message;
    const bool full = battle.submitSupply(blue, message);
    assert(!full);
    assertState(blue, 100, 20, ActionState::Ready);
    // 满状态补给失败后仍可攻击。开火后缺一发弹药，但本回合已经行动。
    const bool attack = battle.submitAttack(blue, red, message);
    const bool afterAttack = battle.submitSupply(blue, message);
    assert(attack && !afterAttack);
    assertState(blue, 100, 19, ActionState::Acted);
    battle.resolveRound();
    assertState(blue, 100, 19, ActionState::Ready);
    assertState(red, 80, 20, ActionState::Ready);

    // 只缺弹药、只缺生命值都能补给，恢复量分别受自身上限限制。
    const bool ammoOnly = battle.submitSupply(blue, message);
    const bool hpOnly = battle.submitSupply(red, message);
    assert(ammoOnly && hpOnly);
    battle.resolveRound();
    assertState(blue, 100, 20, ActionState::Ready);
    assertState(red, 100, 20, ActionState::Ready);
}

void testEnteringZone() {
    Arena arena({1200, 2000, 0}, redCenter);
    Battle battle(arena.blue, arena.red, arena.map);
    Robot& blue = arena.blue.getRobot(0);
    blue.takeDamage(50);
    std::string message;
    const bool outside = battle.submitSupply(blue, message);
    assert(!outside);
    const bool enter = battle.submitMove(blue, blueCenter, message);
    assert(enter);
    battle.resolveRound();
    assert(blue.getPosition().x == blueCenter.x);
    assertState(blue, 50, 20, ActionState::Ready);

    // 已在区内时先提交移动，再补给仍应失败，且不能撤销先前的移动。
    const bool move = battle.submitMove(blue, {1900, 2000, 0}, message);
    const bool afterMove = battle.submitSupply(blue, message);
    assert(move && !afterMove);
    assertState(blue, 50, 20, ActionState::Acted);
    battle.resolveRound();
    assert(blue.getPosition().x == 1900);
    assertState(blue, 50, 20, ActionState::Ready);
    const bool supplied = battle.submitSupply(blue, message);
    assert(supplied);
    battle.resolveRound();
    assertState(blue, 80, 20, ActionState::Ready);
}

void testResolutionOrder() {
    Arena arena;
    // 补给和移动不能由同一台车执行，另加一台蓝车完成多步移动。
    arena.blue.addRobot(std::make_unique<Robot>(Position{5000, 4000, 0}, 100, 20));
    Battle battle(arena.blue, arena.red, arena.map);
    Robot& patient = arena.blue.getRobot(0);
    Robot& mover = arena.blue.getRobot(1);
    Robot& attacker = arena.red.getRobot(0);
    patient.takeDamage(90);
    const bool spent = patient.consumeAmmo(10);
    assert(spent);
    std::string message;
    // 故意按攻击、补给、移动的顺序提交，检验结算不受提交顺序影响。
    const bool shot = battle.submitAttack(attacker, patient, message);
    const bool supply = battle.submitSupply(patient, message);
    const bool move = battle.submitMove(mover, {5150, 4000, 0}, message);
    assert(shot && supply && move);
    assertState(patient, 10, 10, ActionState::Acted);
    assert(mover.getPosition().x == 5000);

    // 沿用移动测试的模拟日志，核对最后一个移动步和补给完成事件的顺序。
    std::ostringstream events;
    std::streambuf* previous = std::cout.rdbuf(events.rdbuf());
    battle.resolveRound();
    std::cout.rdbuf(previous);
    const std::string log = events.str();
    std::cout << log;
    const auto lastStep = log.find("Next X: 5150");
    const auto supplied = log.find("supply completed!");
    assert(lastStep != std::string::npos && supplied != std::string::npos);
    assert(lastStep < supplied);
    assert(mover.getPosition().x == 5150);
    // 先补给再受击应为 10 + 30 - 20 = 20 HP。若先受击，阵亡后不能恢复。
    assertState(patient, 20, 15, ActionState::Ready);
    assertState(attacker, 100, 19, ActionState::Ready);
    assert(battle.getRoundNumber() == 2);
    std::cout << "\tOrder verified: mover X = 5150, patient HP = "
              << patient.getHp() << ", ammo = " << patient.getAmmo() << std::endl;
}

void testDeadAndFinished() {
    Arena arena;
    Battle battle(arena.blue, arena.red, arena.map);
    Robot& blue = arena.blue.getRobot(0);
    Robot& red = arena.red.getRobot(0);
    blue.takeDamage(100);
    red.takeDamage(40);
    std::string message;
    assert(!battle.isBattleOver());
    const bool dead = battle.submitSupply(blue, message);
    assert(!dead);
    assertState(blue, 0, 20, ActionState::Ready);
    battle.resolveRound();
    assert(battle.isBattleOver());
    assert(battle.getBattleResult() == "Red Team wins!");

    // 获胜方仍存活、受损、未行动且在己方区内，唯一的拒绝原因应是比赛结束。
    assertState(red, 60, 20, ActionState::Ready);
    const bool afterFinish = battle.submitSupply(red, message);
    assert(!afterFinish && message == "The battle is over!");
    battle.resolveRound();
    assertState(red, 60, 20, ActionState::Ready);
}
} // namespace

int main() {
    testOwnership();
    testDeferredSupply();
    testFullAndPartialResources();
    testEnteringZone();
    testResolutionOrder();
    testDeadAndFinished();
    std::cout << "\tBattle supply tests passed!" << std::endl;
    return 0;
}
