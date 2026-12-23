#include "Battle.h"
#include "HeavyRobot.h"
#include "Map.h"
#include "Robot.h"
#include "SentryRobot.h"
#include "Team.h"
#include <cassert>
#include <iostream>
#include <memory>
#include <string>

namespace {
void testEnemyBasesAndSettlement() {
    Map map(12000, 8000);
    Team blue(Position{1000, 4000, 0}, 150);
    Team red(Position{11000, 4000, 0}, 200);
    // 两名攻击者分别位于敌方基地的射程边界，伤害不同，便于辨别目标是否选反。
    blue.addRobot(std::make_unique<HeavyRobot>(Position{8000, 4000, 0}));
    red.addRobot(std::make_unique<SentryRobot>(Position{6000, 4000, 0}));
    Battle battle(blue, red, map);
    Robot& heavy = blue.getRobot(0);
    Robot& sentry = red.getRobot(0);
    std::string message;

    Robot outsider(Position{10200, 4000, 0}, 100, 5);
    const bool outsiderShot = battle.submitBaseAttack(outsider, message);
    assert(!outsiderShot);
    assert(outsider.getAmmo() == 5 && outsider.getActionState() == ActionState::Ready);

    const bool blueShot = battle.submitBaseAttack(heavy, message);
    assert(blueShot);
    assert(blue.getBase().getHp() == 150 && red.getBase().getHp() == 200);
    const bool redShot = battle.submitBaseAttack(sentry, message);
    assert(redShot);
    assert(heavy.getAmmo() == 9 && sentry.getAmmo() == 23);
    assert(heavy.getActionState() == ActionState::Acted);
    assert(sentry.getActionState() == ActionState::Acted);
    assert(blue.getBase().getHp() == 150 && red.getBase().getHp() == 200);
    battle.resolveRound();
    assert(blue.getBase().getHp() == 135);
    assert(red.getBase().getHp() == 160);
    assert(heavy.getHp() == 180 && sentry.getHp() == 150);
    assert(heavy.getActionState() == ActionState::Ready);
    assert(sentry.getActionState() == ActionState::Ready);

    // 下一回合仅蓝方开火，验证上一回合的两条指令均已清空。
    const bool nextShot = battle.submitBaseAttack(heavy, message);
    assert(nextShot);
    battle.resolveRound();
    assert(blue.getBase().getHp() == 135);
    assert(red.getBase().getHp() == 120);
    assert(heavy.getAmmo() == 8 && sentry.getAmmo() == 23);
}

void testBaseRange(int height, int expectedHp) {
    Map map(12000, 8000);
    // 己方基地就在射程内。敌方基地水平距离 800 mm，高度差 600 mm 时恰好命中。
    Team blue(Position{1000, 2000, 0}, 100);
    Team red(Position{2800, 2000, height}, 100);
    blue.addRobot(std::make_unique<Robot>(Position{2000, 2000, 0}, 100, 1));
    red.addRobot(std::make_unique<Robot>(Position{8000, 4000, 0}, 100, 5));
    Battle battle(blue, red, map);
    Robot& attacker = blue.getRobot(0);
    std::string message;

    // 提交就消耗最后一发弹药，落空也不能退还或转而伤害己方基地。
    const bool submitted = battle.submitBaseAttack(attacker, message);
    assert(submitted);
    assert(attacker.getAmmo() == 0);
    assert(attacker.getActionState() == ActionState::Acted);
    assert(red.getBase().getHp() == 100);
    battle.resolveRound();
    assert(blue.getBase().getHp() == 100);
    assert(red.getBase().getHp() == expectedHp);
    assert(attacker.getAmmo() == 0);
    assert(attacker.getActionState() == ActionState::Ready);
    assert(!battle.isBattleOver());

    const bool emptyShot = battle.submitBaseAttack(attacker, message);
    assert(!emptyShot);
    assert(message == "Not enough ammo!");
    assert(attacker.getAmmo() == 0);
    assert(attacker.getActionState() == ActionState::Ready);
    battle.resolveRound();
    assert(red.getBase().getHp() == expectedHp);
    std::cout << "\tBase height " << height << " mm, HP " << red.getBase().getHp() << std::endl;
}

void testActionExclusion() {
    Map map(12000, 8000);
    Team blue(Position{2800, 2800, 0}, 100);
    Team red(Position{2000, 2800, 0}, 100);
    blue.addRobot(std::make_unique<Robot>(Position{2000, 2000, 0}, 100, 5));
    red.addRobot(std::make_unique<Robot>(Position{2800, 2000, 0}, 100, 5));
    Battle battle(blue, red, map);
    Robot& attacker = blue.getRobot(0);
    Robot& enemy = red.getRobot(0);
    const Position destination{1900, 2000, 0};
    std::string message;

    const bool baseShot = battle.submitBaseAttack(attacker, message);
    assert(baseShot);
    const bool repeated = battle.submitBaseAttack(attacker, message);
    const bool extraShot = battle.submitAttack(attacker, enemy, message);
    const bool extraMove = battle.submitMove(attacker, destination, message);
    assert(!repeated && !extraShot && !extraMove);
    assert(attacker.getAmmo() == 4 && attacker.getActionState() == ActionState::Acted);
    battle.resolveRound();
    assert(red.getBase().getHp() == 80 && enemy.getHp() == 100);
    assert(attacker.getPosition().x == 2000);

    const bool robotShot = battle.submitAttack(attacker, enemy, message);
    const bool afterShot = battle.submitBaseAttack(attacker, message);
    assert(robotShot && !afterShot);
    assert(attacker.getAmmo() == 3 && attacker.getActionState() == ActionState::Acted);
    battle.resolveRound();
    assert(red.getBase().getHp() == 80 && enemy.getHp() == 80);

    const bool moved = battle.submitMove(attacker, destination, message);
    const bool afterMove = battle.submitBaseAttack(attacker, message);
    assert(moved && !afterMove);
    assert(attacker.getAmmo() == 3 && attacker.getActionState() == ActionState::Acted);
    battle.resolveRound();
    assert(attacker.getPosition().x == destination.x);
    assert(red.getBase().getHp() == 80);
}

void testAttackerDiesThisRound() {
    Map map(12000, 8000);
    Team blue(Position{1000, 4000, 0}, 100);
    Team red(Position{2000, 2800, 0}, 100);
    blue.addRobot(std::make_unique<Robot>(Position{2000, 2000, 0}, 20, 5));
    // 留一台蓝车存活，下一回合可单独验证阵亡者不能再次提交指令。
    blue.addRobot(std::make_unique<Robot>(Position{1000, 6000, 0}, 100, 5));
    red.addRobot(std::make_unique<Robot>(Position{2800, 2000, 0}, 100, 5));
    Battle battle(blue, red, map);
    Robot& attacker = blue.getRobot(0);
    std::string message;
    const bool lethalShot = battle.submitAttack(red.getRobot(0), attacker, message);
    const bool baseShot = battle.submitBaseAttack(attacker, message);
    assert(lethalShot && baseShot);
    assert(attacker.getHp() == 20 && red.getBase().getHp() == 100);
    battle.resolveRound();
    assert(attacker.getHp() == 0);
    assert(red.getBase().getHp() == 80);
    assert(!battle.isBattleOver());

    const bool deadShot = battle.submitBaseAttack(attacker, message);
    assert(!deadShot);
    assert(attacker.getAmmo() == 4);
    battle.resolveRound();
    assert(red.getBase().getHp() == 80);
}
} // namespace

int main() {
    testEnemyBasesAndSettlement();
    testBaseRange(599, 80);
    testBaseRange(600, 80);
    testBaseRange(601, 100);
    testActionExclusion();
    testAttackerDiesThisRound();
    std::cout << "\tBase attack tests passed!" << std::endl;
    return 0;
}
