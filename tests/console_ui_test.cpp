#include "ConsoleUI.h"
#include "HeavyRobot.h"
#include "InfantryRobot.h"
#include "SentryRobot.h"
#include <cassert>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

namespace {
// 保留真实的输入解析和行动提交逻辑，只替换终端读写的缓冲区。
class Console {
    std::istringstream input;
    std::ostringstream output;
    std::streambuf* oldIn;
    std::streambuf* oldOut;

public:
    explicit Console(const std::string& keys)
        : input(keys), oldIn(std::cin.rdbuf(input.rdbuf())),
          oldOut(std::cout.rdbuf(output.rdbuf())) {}

    ~Console() {
        std::cin.rdbuf(oldIn);
        std::cout.rdbuf(oldOut);
    }

    std::string text() const { return output.str(); }
};

void checkIntegers() {
    for (const char* invalid : {"", " ", "abc", "3.5", "1 2", "1x", "2147483648", "-2147483649"}) {
        Console console(std::string(invalid) + "\n  -42 \t\n");
        int value = 7;
        const bool read = readInteger("value> ", value);
        assert(read && value == -42);
        assert(console.text().find("Invalid input!") != std::string::npos);
        const bool atEnd = readInteger("value> ", value);
        assert(!atEnd && value == -42);
    }
}

void checkIncompleteAction() {
    // 分别在选择行动、输入 x、输入 y、选择攻击目标的过程中中断。
    for (const char* keys : {"", "1\n", "1\n2500\n", "2\n"}) {
        Map map(12000, 8000);
        Team blue({1000, 4000, 0}, 100), red({11000, 4000, 0}, 100);
        blue.addRobot(std::make_unique<InfantryRobot>(Position{2000, 4000, 0}));
        red.addRobot(std::make_unique<InfantryRobot>(Position{4000, 4000, 0}));
        Battle battle(blue, red, map);
        Console console(keys);
        const bool complete = submitTeamActions(battle, blue, red, "Blue Team");
        assert(!complete && battle.getRoundNumber() == 1);
        assert(blue.getRobot(0).getActionState() == ActionState::Ready);
        assert(blue.getRobot(0).getPosition().x == 2000 && blue.getRobot(0).getAmmo() == 20);
        assert(red.getRobot(0).getHp() == 140 && red.getBase().getHp() == 100);
    }
}

void checkMenuAndSettlement() {
    Map map(12000, 8000);
    const bool added = map.addSupplyZone({{1300, 2700, 3400, 4600, 0, 100}, TeamColor::Blue});
    assert(added);
    Team blue({1000, 4000, 0}, 100), red({5000, 4000, 0}, 100);
    blue.addRobot(std::make_unique<HeavyRobot>(Position{2000, 2000, 0}));
    blue.addRobot(std::make_unique<InfantryRobot>(Position{2000, 4000, 0}));
    blue.addRobot(std::make_unique<SentryRobot>(Position{2000, 6000, 0}));
    red.addRobot(std::make_unique<HeavyRobot>(Position{4000, 6000, 0}));
    red.addRobot(std::make_unique<InfantryRobot>(Position{4000, 4000, 0}));
    red.addRobot(std::make_unique<SentryRobot>(Position{4000, 2000, 0}));
    Robot& supplier = blue.getRobot(1);
    supplier.takeDamage(50);
    const bool spent = supplier.consumeAmmo(8);
    assert(spent);
    red.getRobot(0).takeDamage(180);
    Battle battle(blue, red, map);

    Console console(
        "bad\n-1\n5\n4\n"           // 非法输入、菜单越界、区外补给
        "2\n0\n2\n4\n2\n1\n2\n3\n" // 无效编号、阵亡目标，最后选中红方 3 号
        "4\n3\n"                    // 蓝方步兵补给、哨兵攻击基地
        "1\n-1\n4000\n1\n7000\n4000\n"
        "1\nx\n3400\n4000\n0\n"     // 红方 1 号阵亡，2 号移动，3 号跳过
        "93\n");
    const bool blueDone = submitTeamActions(battle, blue, red, "Blue Team");
    const bool redDone = submitTeamActions(battle, red, blue, "Red Team");
    assert(blueDone && redDone);
    int sentinel = 0;
    const bool remaining = readInteger("", sentinel);
    assert(remaining && sentinel == 93);
    const std::string feedback = console.text();
    for (const char* message : {"Invalid input!", "Invalid action!", "Invalid target!",
                                "The target has died!", "not in its own supply zone",
                                "outside the map", "too far", "Destroyed"}) {
        assert(feedback.find(message) != std::string::npos);
    }
    assert(feedback.find("Red Team - Heavy") == std::string::npos);
    for (std::size_t i = 0; i < blue.getRobotCount(); ++i) {
        assert(blue.getRobot(i).getActionState() == ActionState::Acted);
    }
    assert(blue.getRobot(0).getAmmo() == 9 && blue.getRobot(2).getAmmo() == 23);
    assert(supplier.getHp() == 90 && supplier.getAmmo() == 12);
    assert(red.getRobot(1).getActionState() == ActionState::Acted);
    assert(red.getRobot(1).getPosition().x == 4000);
    assert(red.getRobot(2).getHp() == 150 && red.getBase().getHp() == 100);

    battle.resolveRound();
    assert(battle.getRoundNumber() == 2 && !battle.isBattleOver());
    assert(supplier.getHp() == 120 && supplier.getAmmo() == 17);
    const Position moved = red.getRobot(1).getPosition();
    assert(moved.x == 3400 && moved.y == 4000 && moved.z == 0);
    assert(red.getRobot(1).getHp() == 140 && red.getRobot(1).getAmmo() == 20);
    const Robot& skipped = red.getRobot(2);
    const Position stationary = skipped.getPosition();
    assert(stationary.x == 4000 && stationary.y == 2000 && stationary.z == 0);
    assert(skipped.getHp() == 110 && skipped.getAmmo() == 24);
    assert(skipped.getActionState() == ActionState::Ready);
    assert(red.getBase().getHp() == 85 && blue.getBase().getHp() == 100);
    assert(red.getRobot(0).getHp() == 0);
}
} // namespace

int main() {
    checkIntegers();
    checkIncompleteAction();
    checkMenuAndSettlement();
    std::cout << "Console UI tests passed.\n";
}
