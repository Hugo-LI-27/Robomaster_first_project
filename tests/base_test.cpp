#include "Base.h"
#include "Team.h"
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <type_traits>

namespace {
void assertPosition(const Base& base, const Position& expected) {
    const Position actual = base.getPosition();
    assert(actual.x == expected.x);
    assert(actual.y == expected.y);
    assert(actual.z == expected.z);
}

void testInvalidHp(int hp) {
    bool rejected = false;
    try {
        Base base(Position{1000, 4000, 0}, hp);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    assert(rejected);
}

void testDamage() {
    const Position start{1250, 3600, 250};
    Base base(start, 100);
    assertPosition(base, start);
    assert(base.getHp() == 100);
    assert(base.getMaxHp() == 100);
    assert(!base.isDestroyed());

    base.takeDamage(35);
    assert(base.getHp() == 65);
    assert(!base.isDestroyed());
    // 在受损后测试负伤害，避免生命值上限掩盖意外回血。
    base.takeDamage(0);
    assert(base.getHp() == 65);
    base.takeDamage(-10);
    assert(base.getHp() == 65);
    assert(!base.isDestroyed());

    base.takeDamage(65);
    assert(base.getHp() == 0);
    assert(base.isDestroyed());
    base.takeDamage(1);
    assert(base.getHp() == 0);
    assert(base.isDestroyed());
    assert(base.getMaxHp() == 100);
    assertPosition(base, start);

    Base fragile(start, 1);
    assert(!fragile.isDestroyed());
    fragile.takeDamage(500);
    assert(fragile.getHp() == 0);
    assert(fragile.getMaxHp() == 1);
    assert(fragile.isDestroyed());
}

void testTeamBases() {
    const Position blueStart{1000, 4000, 0};
    const Position redStart{11000, 4000, 100};
    Team blue(blueStart, 120);
    Team red(redStart, 150);
    const Team& readOnlyBlue = blue;
    static_assert(std::is_same_v<decltype(blue.getBase()), Base&>);
    static_assert(std::is_same_v<decltype(readOnlyBlue.getBase()), const Base&>);

    Base& blueBase = blue.getBase();
    const Base& view = readOnlyBlue.getBase();
    assert(&view == &blueBase);
    assert(&blueBase != &red.getBase());
    assertPosition(view, blueStart);
    assertPosition(red.getBase(), redStart);
    assert(blueBase.getHp() == 120 && view.getMaxHp() == 120);
    assert(red.getBase().getHp() == 150 && red.getBase().getMaxHp() == 150);

    // 通过引用扣血，队伍及只读视图都应观察到同一个基地的变化。
    blueBase.takeDamage(20);
    assert(blue.getBase().getHp() == 100);
    assert(!view.isDestroyed());
    red.getBase().takeDamage(30);
    assert(blueBase.getHp() == 100);
    blue.getBase().takeDamage(100);
    assert(view.isDestroyed());
    assert(red.getBase().getHp() == 120);
    assert(!red.getBase().isDestroyed());
}
} // namespace

int main() {
    testInvalidHp(0);
    testInvalidHp(-1);
    testDamage();
    testTeamBases();
    std::cout << "\tBase tests passed!" << std::endl;
    return 0;
}
