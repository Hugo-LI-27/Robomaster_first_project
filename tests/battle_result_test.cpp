#include "Battle.h"
#include "Map.h"
#include "Robot.h"
#include "Team.h"
#include <cassert>
#include <initializer_list>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

namespace {
// 双方各一台基础 Robot，距敌车和敌方基地均为 800 mm，一发造成 20 点伤害。
struct Arena {
    Map map{12000, 8000};
    Team blue{Position{2800, 2800, 0}, 100};
    Team red{Position{2000, 2800, 0}, 100};

    Arena() {
        blue.addRobot(std::make_unique<Robot>(Position{2000, 2000, 0}, 100, 50));
        red.addRobot(std::make_unique<Robot>(Position{2800, 2000, 0}, 100, 50));
    }
};

void assertInProgress(const Battle& battle, int round) {
    assert(!battle.isBattleOver());
    assert(battle.getBattleResult() == "Battle is still in progress!");
    assert(battle.getRoundNumber() == round);
}

void assertFinished(const Battle& battle, int round, const std::string& result) {
    assert(battle.isBattleOver());
    assert(battle.getBattleResult() == result);
    assert(battle.getRoundNumber() == round);
}

enum class Target { None, Base, Robot };

void submitOrder(Battle& battle, Team& own, Team& enemy, Target target) {
    if (target == Target::None) {
        return;
    }
    std::string message;
    const bool submitted = target == Target::Base
        ? battle.submitBaseAttack(own.getRobot(0), message)
        : battle.submitAttack(own.getRobot(0), enemy.getRobot(0), message);
    assert(submitted);
}

void testDecisiveRound(Target blueOrder, Target redOrder, const std::string& expected) {
    Arena arena;
    // 将两座基地和两台车都置于一击可摧毁的状态，实际致命伤害由回合结算产生。
    arena.blue.getBase().takeDamage(80);
    arena.red.getBase().takeDamage(80);
    arena.blue.getRobot(0).takeDamage(80);
    arena.red.getRobot(0).takeDamage(80);
    Battle battle(arena.blue, arena.red, arena.map);
    submitOrder(battle, arena.blue, arena.red, blueOrder);
    submitOrder(battle, arena.red, arena.blue, redOrder);
    assertInProgress(battle, 1);
    assert(arena.blue.getBase().getHp() == 20 && arena.red.getBase().getHp() == 20);
    assert(arena.blue.getRobot(0).getHp() == 20 && arena.red.getRobot(0).getHp() == 20);

    battle.resolveRound();
    assert(arena.blue.getBase().getHp() == (redOrder == Target::Base ? 0 : 20));
    assert(arena.red.getBase().getHp() == (blueOrder == Target::Base ? 0 : 20));
    assert(arena.blue.getRobot(0).getHp() == (redOrder == Target::Robot ? 0 : 20));
    assert(arena.red.getRobot(0).getHp() == (blueOrder == Target::Robot ? 0 : 20));
    assertFinished(battle, 1, expected);
}

void testVictoryPriority() {
    testDecisiveRound(Target::Base, Target::None, "Blue Team wins!");
    testDecisiveRound(Target::None, Target::Base, "Red Team wins!");
    testDecisiveRound(Target::Base, Target::Base, "Draw!");
    testDecisiveRound(Target::Robot, Target::None, "Blue Team wins!");
    testDecisiveRound(Target::None, Target::Robot, "Red Team wins!");
    testDecisiveRound(Target::Robot, Target::Robot, "Draw!");

    // 最后一台车阵亡的同时摧毁敌方基地，基地裁决优先。交换红蓝再验证一次。
    testDecisiveRound(Target::Base, Target::Robot, "Blue Team wins!");
    testDecisiveRound(Target::Robot, Target::Base, "Red Team wins!");
    std::cout << "\tBase and robot victory priority passed" << std::endl;
}

struct RemainingHp {
    int base;
    int first;
    int second;
};

void setRemainingHp(Team& team, RemainingHp hp) {
    Position position = team.getRobot(0).getPosition();
    position.y = 5000;
    team.addRobot(std::make_unique<Robot>(position, 100, 5));
    team.getBase().takeDamage(100 - hp.base);
    team.getRobot(0).takeDamage(100 - hp.first);
    team.getRobot(1).takeDamage(100 - hp.second);
    assert(team.getBase().getHp() == hp.base);
    assert(team.getRobot(0).getHp() == hp.first);
    assert(team.getRobot(1).getHp() == hp.second);
}

void testScore(RemainingHp blue, RemainingHp red, const std::string& expected) {
    Arena arena;
    setRemainingHp(arena.blue, blue);
    setRemainingHp(arena.red, red);
    Battle battle(arena.blue, arena.red, arena.map, 1);
    assertInProgress(battle, 1);
    battle.resolveRound();
    assertFinished(battle, 1, expected);
}

void testScorePriority() {
    // 基地只领先 1 HP 时，即使机器人总 HP 大幅落后也应获胜。
    testScore({91, 10, 10}, {90, 90, 90}, "Blue Team wins!");
    testScore({90, 90, 90}, {91, 10, 10}, "Red Team wins!");
    // 基地相同，首车较弱的一队靠第二台车反超，防止仅统计首车。
    testScore({90, 30, 80}, {90, 90, 10}, "Blue Team wins!");
    testScore({90, 90, 10}, {90, 30, 80}, "Red Team wins!");
    // 存活数量不同，但双方总 HP 都是 90。
    testScore({90, 90, 0}, {90, 40, 50}, "Draw!");
    // 刚好到达回合上限时，全灭判定仍优先于剩余基地 HP。
    testScore({99, 0, 0}, {10, 1, 0}, "Red Team wins!");
    std::cout << "\tRound limit scores passed" << std::endl;
}

void checkAfterFinish(Arena& arena, Battle& battle, int limit) {
    // 红车最后一回合没有行动，仍有弹药，三种指令的目标均合法。
    Robot& red = arena.red.getRobot(0);
    Robot& blue = arena.blue.getRobot(0);
    assert(red.getActionState() == ActionState::Ready);
    std::string message;
    const bool move = battle.submitMove(red, {2900, 2000, 0}, message);
    assert(!move && message == "The battle is over!");
    const bool shot = battle.submitAttack(red, blue, message);
    assert(!shot && message == "The battle is over!");
    const bool baseShot = battle.submitBaseAttack(red, message);
    assert(!baseShot && message == "The battle is over!");

    battle.resolveRound();
    battle.resolveRound();
    assertFinished(battle, limit, "Blue Team wins!");
    assert(red.getPosition().x == 2800 && red.getActionState() == ActionState::Ready);
    assert(red.getAmmo() == 50 && blue.getAmmo() == 49);
    assert(red.getHp() == 100 && blue.getHp() == 100);
    assert(arena.blue.getBase().getHp() == 90 && arena.red.getBase().getHp() == 80);
}

void checkRoundLimit(Arena& arena, Battle& battle, int limit) {
    // 直到最后一回合前，红方基地领先 10 HP。最后一发必须先结算，再判蓝胜。
    arena.blue.getBase().takeDamage(10);
    for (int round = 1; round < limit; ++round) {
        assertInProgress(battle, round);
        battle.resolveRound();
        assertInProgress(battle, round + 1);
    }
    assertInProgress(battle, limit);
    std::string message;
    const bool submitted = battle.submitBaseAttack(arena.blue.getRobot(0), message);
    assert(submitted);
    assert(arena.red.getBase().getHp() == 100);
    battle.resolveRound();
    assert(arena.red.getBase().getHp() == 80);
    assertFinished(battle, limit, "Blue Team wins!");
    checkAfterFinish(arena, battle, limit);
    std::cout << "\tLast valid round " << limit << " passed" << std::endl;
}

void testRoundLimits() {
    Arena standard;
    Battle defaultBattle(standard.blue, standard.red, standard.map);
    checkRoundLimit(standard, defaultBattle, 40);

    for (int limit : {1, 3}) {
        Arena custom;
        Battle battle(custom.blue, custom.red, custom.map, limit);
        checkRoundLimit(custom, battle, limit);
    }
    for (int limit : {0, -1}) {
        Arena invalid;
        bool rejected = false;
        try {
            Battle battle(invalid.blue, invalid.red, invalid.map, limit);
        } catch (const std::invalid_argument&) {
            rejected = true;
        }
        assert(rejected);
    }
}
} // namespace

int main() {
    testVictoryPriority();
    testScorePriority();
    testRoundLimits();
    std::cout << "\tBattle result tests passed!" << std::endl;
    return 0;
}
