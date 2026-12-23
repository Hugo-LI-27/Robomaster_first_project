
#include "Robot.h"
#include "OBB.h"
#include <iostream>
#include <cassert>
#include <cmath>

int main(){

    // 创建两台机器人
    Robot robotA(Position{0, 0, 0}, 100, 50);

    Robot robotB(Position{-460, 460, 0}, 100, 50);

    // 设置两台机器人相同的水平旋转角度
    RobotOrientation orientation;

    orientation.yaw = std::acos(-1.0) / 4.0; // 旋转45度

    robotA.setOrientation(orientation);

    robotB.setOrientation(orientation);

    // 获取两台机器人的OBB
    OBB boxA = robotA.getCollisionOBB();

    OBB boxB = robotB.getCollisionOBB();

    // 将OBB转换为AABB
    AABB aabbA = getAABBFromOBB(boxA);

    AABB aabbB = getAABBFromOBB(boxB);

    // 检查AABB是否发生重叠
    assert(isAABBOverlap(aabbA, aabbB));

    std::cout << "AABB overlap detected!" << std::endl;

    // 检查OBB是否真正发生碰撞
    assert(!isOBBOverlap(boxA, boxB));

    std::cout << "OBB correctly rejected false collision!" << std::endl;

    // 将第二台机器人移动到更近的位置
    robotB.moveTo(Position{-350, 350, 0});

    // 重新获取第二台机器人的OBB
    OBB newBoxB = robotB.getCollisionOBB();

    // 此时两台机器人应该真正发生碰撞
    assert(isOBBOverlap(boxA, newBoxB));

    std::cout << "OBB actual collision detected!" << std::endl;

    std::cout << "Robot OBB test passed!" << std::endl;

    return 0;
}
