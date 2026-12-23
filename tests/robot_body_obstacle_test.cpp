
#include "HeavyRobot.h"
#include "Map.h"
#include <iostream>
#include <cassert>
#include <string>

int main(){

    // 创建地图
    Map battlefield(12000, 8000);

    // 创建障碍物，X轴范围为2000~3000
    AABB wall{2000, 3000, 2000, 3000, 0, 1000};

    assert(battlefield.addObstacle(wall));

    // 创建Heavy机器人，初始位置为(1000, 2500, 0)
    HeavyRobot heavy(Position{1000, 2500, 0});

    // 记录机器人原来的位置
    Position oldPosition = heavy.getPosition();

    // 目标位置：中心坐标为1600，尚未进入障碍物
    Position targetPosition{1600, 2500, 0};

    std::string message;

    // 尝试移动
    bool moveSuccess = heavy.tryMove(
        targetPosition,
        battlefield,
        message
    );

    // 机器人身体已经与障碍物重叠，因此移动应该失败
    assert(!moveSuccess);

    // 检查机器人位置没有发生改变
    assert(heavy.getPosition().x == oldPosition.x);
    assert(heavy.getPosition().y == oldPosition.y);
    assert(heavy.getPosition().z == oldPosition.z);

    std::cout << "Robot body obstacle collision test passed!" << std::endl;

    return 0;
}
