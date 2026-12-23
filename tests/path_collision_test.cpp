
#include "HeavyRobot.h"
#include "Map.h"
#include <iostream>
#include <cassert>
#include <string>

int main(){

    Map battlefield(12000, 8000);
    std::string message;

    // 测试1：创建一堵三维墙体
    AABB wall{
        1450, 1550,
        1500, 2500,
        0, 2500
    };

    assert(battlefield.addObstacle(wall));

    // 测试2：机器人从墙的一侧移动到另一侧
    HeavyRobot heavy(Position{1000, 2000, 0});

    Position target{2000, 2000, 0};

    // 虽然终点没有障碍物，但是移动路径经过了墙
    assert(!heavy.tryMove(target, battlefield, message));

    // 检查机器人是否仍然停留在原位置
    assert(heavy.getPosition().x == 1000);
    assert(heavy.getPosition().y == 2000);

    // 检查移动失败后是否仍然可以行动
    assert(heavy.getActionState() == ActionState::Ready);


    // 测试3：机器人沿着没有障碍物的路径移动
    HeavyRobot heavy2(Position{1000, 4000, 0});

    Position clearTarget{2000, 4000, 0};

    assert(heavy2.tryMove(clearTarget, battlefield, message));

    // 检查机器人是否成功到达目标位置
    assert(heavy2.getPosition().x == 2000);
    assert(heavy2.getPosition().y == 4000);

    // 检查行动状态是否正确改变
    assert(heavy2.getActionState() == ActionState::Acted);

    std::cout << "Path collision test passed!" << std::endl;

    return 0;
}

