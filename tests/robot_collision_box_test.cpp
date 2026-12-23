
#include "HeavyRobot.h"
#include "InfantryRobot.h"
#include "SentryRobot.h"
#include <iostream>
#include <cassert>

int main(){

    // 创建三种不同的机器人
    HeavyRobot heavy(Position{1000, 1000, 0});
    InfantryRobot infantry(Position{1600, 1000, 0});
    SentryRobot sentry(Position{5000, 5000, 200});

    // 使用父类指针指向不同的派生类对象
    Robot* heavyPtr = &heavy;
    Robot* infantryPtr = &infantry;
    Robot* sentryPtr = &sentry;

    // 获取三种机器人的碰撞箱
    AABB heavyBox = heavyPtr->getCollisionBox();
    AABB infantryBox = infantryPtr->getCollisionBox();
    AABB sentryBox = sentryPtr->getCollisionBox();

    // 测试Heavy的碰撞箱
    assert(heavyBox.minX == 550);
    assert(heavyBox.maxX == 1450);
    assert(heavyBox.minY == 600);
    assert(heavyBox.maxY == 1400);
    assert(heavyBox.minZ == 0);
    assert(heavyBox.maxZ == 700);

    // 测试Infantry的碰撞箱
    assert(infantryBox.minX == 1250);
    assert(infantryBox.maxX == 1950);
    assert(infantryBox.minY == 700);
    assert(infantryBox.maxY == 1300);
    assert(infantryBox.minZ == 0);
    assert(infantryBox.maxZ == 600);

    // 测试Sentry的碰撞箱
    assert(sentryBox.minX == 4600);
    assert(sentryBox.maxX == 5400);
    assert(sentryBox.minY == 4600);
    assert(sentryBox.maxY == 5400);
    assert(sentryBox.minZ == 200);
    assert(sentryBox.maxZ == 850);

    // 测试Heavy和Infantry是否发生碰撞
    assert(isAABBOverlap(heavyBox, infantryBox));

    // 创建一台刚好接触Heavy边界的Infantry
    InfantryRobot touchingRobot(Position{1800, 1000, 0});

    // 获取它的碰撞箱
    AABB touchingBox = touchingRobot.getCollisionBox();

    // 刚好接触边界，不应该发生碰撞
    assert(!isAABBOverlap(heavyBox, touchingBox));

    std::cout << "Robot collision box test passed!" << std::endl;

    return 0;
}
