
#include "Map.h"
#include <iostream>
#include <cassert>

int main(){

    // 创建地图
    Map battlefield(12000, 8000);

    // 创建一个障碍物
    AABB wall{2000, 3000, 2000, 3000, 0, 1000};

    assert(battlefield.addObstacle(wall));

    // 测试1：机器人完全处于障碍物内部
    AABB robotA{2200, 2800, 2200, 2800, 0, 700};
    assert(battlefield.isObstacle(robotA));

    // 测试2：机器人与障碍物部分重叠
    AABB robotB{2900, 3500, 2200, 2800, 0, 700};
    assert(battlefield.isObstacle(robotB));

    // 测试3：机器人与障碍物完全分离
    AABB robotC{4000, 4600, 2200, 2800, 0, 700};
    assert(!battlefield.isObstacle(robotC));

    // 测试4：机器人刚好接触障碍物边界
    AABB robotD{3000, 3600, 2200, 2800, 0, 700};
    assert(!battlefield.isObstacle(robotD));
    // 测试5：整个碰撞箱在地图内部
    AABB insideBox{1000, 1600, 1000, 1600, 0, 700};
    assert(battlefield.isInside(insideBox));

    // 测试6：碰撞箱超出X轴边界
    AABB outsideX{-100, 500, 1000, 1600, 0, 700};
    assert(!battlefield.isInside(outsideX));

    // 测试7：碰撞箱超出Y轴边界
    AABB outsideY{1000, 1600, 7800, 8400, 0, 700};
    assert(!battlefield.isInside(outsideY));

    // 测试8：碰撞箱超出Z轴下边界
    AABB outsideZ{1000, 1600, 1000, 1600, -100, 600};
    assert(!battlefield.isInside(outsideZ));
    // 测试9：机器人完整处于地图内，没有碰撞
    AABB safeRobot{1000, 1600, 1000, 1600, 0, 700};
    assert(battlefield.canRobotStandAt(safeRobot));

    // 测试10：机器人与障碍物重叠
    AABB blockedRobot{2200, 2800, 2200, 2800, 0, 700};
    assert(!battlefield.canRobotStandAt(blockedRobot));

    // 测试11：机器人超出地图边界
    AABB outsideRobot{-100, 500, 1000, 1600, 0, 700};
    assert(!battlefield.canRobotStandAt(outsideRobot));

    std::cout << "Map obstacle collision test passed!" << std::endl;

    return 0;
}
