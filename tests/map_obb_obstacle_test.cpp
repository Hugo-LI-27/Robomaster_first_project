#include "Map.h"
#include "OBB.h"
#include <iostream>
#include <cassert>
#include <cmath>

int main(){

    // 创建地图
    Map battlefield(10000, 8000);

    // 创建45度旋转姿态
    RobotOrientation orientation;
    orientation.yaw = 45.0 * std::acos(-1.0) / 180.0;

    // 创建机器人OBB
    Position robotPosition{3500, 3500, 0};

    OBB robotBox = makeOBB(
        robotPosition,
        1000,
        100,
        500,
        orientation
    );

    // =================================
    // 测试1：AABB重叠但OBB没有碰撞
    // =================================

    AABB falseObstacle{
        3800, 3900,
        3150, 3250,
        0, 500
    };

    assert(battlefield.addObstacle(falseObstacle));

    // 检查外接AABB是否重叠
    assert(
        isAABBOverlap(
            getAABBFromOBB(robotBox),
            falseObstacle
        )
    );

    // 但实际OBB不应该发生碰撞
    assert(!battlefield.isObstacle(robotBox));

    std::cout << "OBB false collision test passed!" << std::endl;


    // =================================
    // 测试2：OBB真正发生碰撞
    // =================================

    Map collisionMap(10000, 8000);

    AABB realObstacle{
        3400, 3600,
        3400, 3600,
        0, 500
    };

    assert(collisionMap.addObstacle(realObstacle));

    // 检查真实碰撞
    assert(collisionMap.isObstacle(robotBox));

    std::cout << "OBB actual collision test passed!" << std::endl;


    // =================================
    // 测试3：OBB超出地图边界
    // =================================

    Position boundaryPosition{200, 200, 0};

    OBB boundaryBox = makeOBB(
        boundaryPosition,
        1000,
        100,
        500,
        orientation
    );

    // 机器人虽然中心在地图内，但碰撞箱已经超出地图
    assert(!battlefield.isInside(boundaryBox));

    std::cout << "OBB map boundary test passed!" << std::endl;


    std::cout << std::endl;
    std::cout << "All Map OBB tests passed!" << std::endl;

    return 0;
}