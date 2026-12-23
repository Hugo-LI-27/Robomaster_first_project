#include "Battle.h"
#include "BattlefieldSetup.h"
#include "HeavyRobot.h"
#include "InfantryRobot.h"
#include "SentryRobot.h"
#include <cassert>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {
// 直接从对象取值，避免用记录文件本身作为判断结算是否相同的依据。
std::string snapshot(const Battle& battle, const Team& blue, const Team& red) {
    std::ostringstream out;
    out << std::setprecision(std::numeric_limits<double>::max_digits10);
    out << battle.getRoundNumber() << ' ' << battle.isBattleOver() << ' '
        << battle.getBattleResult() << '\n';
    for (const Team* team : {&blue, &red}) {
        out << team->getBase().getHp() << '\n';
        for (std::size_t i = 0; i < team->getRobotCount(); ++i) {
            const Robot& robot = team->getRobot(i);
            const Position p = robot.getPosition();
            const RobotOrientation a = robot.getOrientation();
            out << robot.getRobotType() << ' ' << robot.getHp() << ' ' << robot.getAmmo()
                << ' ' << static_cast<int>(robot.getActionState()) << ' '
                << p.x << ' ' << p.y << ' ' << p.z << ' '
                << a.yaw << ' ' << a.pitch << ' ' << a.roll << '\n';
        }
    }
    return out.str();
}

void checkRecord(const std::string& text) {
    const std::vector<std::string> expected{
        "Map: 12000 x 8000 mm", "Round limit: 40", "Initial State | Round: 1",
        "Blue Team", "Base HP: 100/100 Position: (1000, 4000, 0)",
        "[1] Heavy HP: 180 Ammo: 10 Position: (4000, 2000, 0)",
        "[2] Infantry HP: 95 Ammo: 12 Position: (2000, 4000, 0)",
        "Red Team", "Base HP: 20/20 Position: (11000, 4000, 0)",
        "[1] Sentry HP: 150 Ammo: 24 Position: (9000, 4000, 0)",
        "Blue#1 Heavy Move to (5000, 2000)", "Blue#2 Infantry Supply",
        "Red#1 Sentry Attack Blue#2 Infantry",
        "Blue#1 Heavy Moved to (4050, 2000, 0)",
        "Blue#2 Infantry Supplied, HP: 125, Ammo: 17",
        "Red#1 Sentry Missed Blue#2 Infantry", "Round End | Round: 1",
        "[2] Infantry HP: 125 Ammo: 17 Position: (2000, 4000, 0)",
        "Blue#1 Heavy Attack enemy base", "Blue#2 Infantry Move to (4000, 4000)",
        "Red#1 Sentry Attack Blue#2 Infantry", "Blue#2 Infantry Moved to (4000, 4000, 0)",
        "Red#1 Sentry Hit Blue#2 Infantry", "Blue#1 Heavy Missed enemy base",
        "Round End | Round: 2", "[2] Infantry HP: 110 Ammo: 17 Position: (4000, 4000, 0)",
        "Blue#2 Infantry Move to (6000, 4000)", "Red#1 Sentry Attack enemy base",
        "Blue#2 Infantry Moved to (6000, 4000, 500)", "Red#1 Sentry Missed enemy base",
        "Round End | Round: 3", "[2] Infantry HP: 110 Ammo: 17 Position: (6000, 4000, 500)",
        "Blue#2 Infantry Move to (8000, 4000)", "Blue#2 Infantry Moved to (8000, 4000, 0)",
        "Round End | Round: 4", "[2] Infantry HP: 110 Ammo: 17 Position: (8000, 4000, 0)",
        "Blue#2 Infantry Attack enemy base", "Red#1 Sentry Attack Blue#2 Infantry",
        "Red#1 Sentry Hit Blue#2 Infantry", "Blue#2 Infantry Hit enemy base",
        "Round End | Round: 5", "[2] Infantry HP: 95 Ammo: 16 Position: (8000, 4000, 0)",
        "Base HP: 0/20 Position: (11000, 4000, 0)", "Battle Result: Blue Team wins!"
    };
    std::size_t pos = 0;
    for (const std::string& item : expected) {
        pos = text.find(item, pos);
        if (pos == std::string::npos) std::cerr << "Missing or out of order: " << item << '\n';
        assert(pos != std::string::npos);
        pos += item.size();
    }

    std::istringstream input(text);
    std::string line;
    int initial = 0, rounds = 0, results = 0, events = 0;
    const int expectedEvents[] = {6, 6, 4, 2, 4};
    while (std::getline(input, line)) {
        if (line.find("Initial State |") == 0) ++initial;
        if (line.find("Round: ") == 0) {
            assert(std::stoi(line.substr(7)) == rounds + 1);
            ++events;
        }
        if (line.find("Round End |") == 0) {
            assert(rounds < 5 && events == expectedEvents[rounds]);
            ++rounds;
            assert(line == "Round End | Round: " + std::to_string(rounds));
            events = 0;
        }
        if (line.find("Battle Result:") == 0) ++results;
    }
    assert(initial == 1 && rounds == 5 && results == 1 && events == 0);
}

std::vector<std::string> play(bool recording) {
    Map map(12000, 8000);
    const bool initialized = setupBattlefield(map);
    assert(initialized);
    Team blue({1000, 4000, 0}, 100), red({11000, 4000, 0}, 20);
    blue.addRobot(std::make_unique<HeavyRobot>(Position{4000, 2000, 0}));
    blue.addRobot(std::make_unique<InfantryRobot>(Position{2000, 4000, 0}));
    red.addRobot(std::make_unique<SentryRobot>(Position{9000, 4000, 0}));
    Robot& heavy = blue.getRobot(0);
    Robot& infantry = blue.getRobot(1);
    Robot& sentry = red.getRobot(0);
    infantry.takeDamage(45);
    const bool spent = infantry.consumeAmmo(8);
    assert(spent);
    std::ostringstream log;
    Battle battle(blue, red, map);
    std::vector<std::string> states;
    const auto save = [&] { states.push_back(snapshot(battle, blue, red)); };
    const auto submit = [&](bool accepted) {
        assert(accepted);
        save();
    };
    const auto settle = [&](int round) {
        assert(battle.getRoundNumber() == round && !battle.isBattleOver());
        battle.resolveRound();
        assert(battle.isBattleOver() == (round == 5));
        assert(battle.getRoundNumber() == (round == 5 ? 5 : round + 1));
        save();
    };
    std::string message;
    if (recording) battle.enableRecord(log);
    save();
    const std::string initial = log.str();
    const bool invalid = battle.submitAttack(heavy, infantry, message);
    assert(!invalid && log.str() == initial);
    assert(snapshot(battle, blue, red) == states.back());

    // 同回合区分移动目标与被隧道挡住后的实际位置，补给后敌方射击落空。
    submit(battle.submitMove(heavy, {5000, 2000, 0}, message));
    submit(battle.submitSupply(infantry, message));
    submit(battle.submitAttack(sentry, infantry, message));
    settle(1);
    assert(heavy.getPosition().x == 4050);
    assert(infantry.getHp() == 125 && infantry.getAmmo() == 17 && sentry.getAmmo() == 23);

    // 步兵移动到射程边缘，随后穿过高台及下坡。
    submit(battle.submitBaseAttack(heavy, message));
    submit(battle.submitMove(infantry, {4000, 4000, 0}, message));
    submit(battle.submitAttack(sentry, infantry, message));
    settle(2);
    assert(infantry.getHp() == 110 && infantry.getOrientation().pitch > 0);
    assert(red.getBase().getHp() == 20 && heavy.getAmmo() == 9);
    submit(battle.submitMove(infantry, {6000, 4000, 0}, message));
    submit(battle.submitBaseAttack(sentry, message));
    settle(3);
    assert(infantry.getPosition().z == 500 && infantry.getOrientation().pitch == 0);
    assert(blue.getBase().getHp() == 100 && sentry.getAmmo() == 21);
    submit(battle.submitMove(infantry, {8000, 4000, 0}, message));
    settle(4);
    assert(infantry.getPosition().x == 8000 && infantry.getOrientation().pitch < 0);

    submit(battle.submitBaseAttack(infantry, message));
    submit(battle.submitAttack(sentry, infantry, message));
    settle(5);
    assert(red.getBase().isDestroyed() && battle.getBattleResult() == "Blue Team wins!");
    assert(infantry.getHp() == 95 && infantry.getAmmo() == 16 && sentry.getAmmo() == 20);
    const std::string finalLog = log.str();
    const bool late = battle.submitAttack(heavy, sentry, message);
    battle.resolveRound();
    assert(!late && finalLog == log.str() && snapshot(battle, blue, red) == states.back());
    if (recording) checkRecord(finalLog);
    else assert(finalLog.empty());
    return states;
}
} // namespace

int main() {
    const auto withoutRecord = play(false);
    const auto withRecord = play(true);
    assert(withoutRecord.size() == 17 && withRecord.size() == withoutRecord.size());
    for (std::size_t i = 0; i < withoutRecord.size(); ++i) {
        if (withoutRecord[i] != withRecord[i]) {
            std::cerr << "Recording changed state at checkpoint " << i << '\n'
                      << withoutRecord[i] << withRecord[i];
        }
        assert(withoutRecord[i] == withRecord[i]);
    }
    std::cout << "Battle record tests passed. 17 snapshots matched.\n";
}
