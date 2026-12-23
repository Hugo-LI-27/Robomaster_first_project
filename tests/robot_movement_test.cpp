
#include "HeavyRobot.h"
#include "InfantryRobot.h"
#include "SentryRobot.h"
#include "Map.h"
#include <iostream>
#include <cassert>

int main(){

    Map battlefield(12000, 8000);
    std::string message;

    // 测试1：Heavy正常移动
    HeavyRobot heavy(Position{1000, 1000, 0});

    Position heavyTarget{1500, 1000, 0};

    assert(heavy.tryMove(heavyTarget, battlefield, message));
    assert(heavy.getPosition().x == 1500);

    // 测试2：Heavy不能超过自己的移动范围
    HeavyRobot heavy2(Position{1000, 2500, 0});

    Position farTarget{2500, 2500, 0};

    assert(!heavy2.tryMove(farTarget, battlefield, message));


    // 测试3：Infantry可以移动2000mm
    InfantryRobot infantry(Position{1000, 5000, 0});

    Position infantryTarget{3000, 5000, 0};

    assert(infantry.tryMove(infantryTarget, battlefield, message));


    // 测试4：Sentry不能移动2000mm
    SentryRobot sentry(Position{1000, 7000, 0});

    Position sentryTarget{3000, 7000, 0};

    assert(!sentry.tryMove(sentryTarget, battlefield, message));


    // 测试5：机器人不能移动到地图外
    HeavyRobot heavy3(Position{11500, 6000, 0});

    Position outsideTarget{12500, 6000, 0};

    assert(!heavy3.tryMove(outsideTarget, battlefield, message));


    // 测试6：机器人不能移动到障碍物位置
    AABB obstacle{2250, 2750, 2250, 2750, 0, 1000};

    assert(battlefield.addObstacle(obstacle));

    HeavyRobot heavy4(Position{2000, 3000, 0});

    assert(!heavy4.tryMove(Position{2500, 3000, 0}, battlefield, message));


    // 测试7：机器人能够自动适应斜坡高度
    TerrainRegion ramp;

    ramp.type = TerrainType::Ramp;
    ramp.minX = 4000;
    ramp.maxX = 6000;
    ramp.minY = 1000;
    ramp.maxY = 2000;
    ramp.startHeight = 0;
    ramp.endHeight = 500;
    ramp.rampDirection = RampDirection::AlongX;

    assert(battlefield.getTerrain().addRegion(ramp));

    HeavyRobot rampRobot(Position{4000, 1500, 0});

    Position rampTarget{5000, 1500, 0};

    assert(rampRobot.tryMove(rampTarget, battlefield, message));

    assert(rampRobot.getPosition().z == 250);


    // 测试8：成功移动后不能再次行动
    assert(!rampRobot.tryMove(
        Position{5500, 1500, 0},
        battlefield,
        message
    ));

    std::cout << "Robot movement test passed!" << std::endl;

    return 0;
}
