
#include "Robot.h"
#include "Map.h"
#include "Terrain.h"
#include <iostream>
#include <cassert>
#include <cmath>

int main(){

    // 创建地图
    Map battlefield(12000, 8000);

    // 创建沿X轴延伸的斜坡
    TerrainRegion rampX;

    rampX.type = TerrainType::Ramp;
    rampX.minX = 2000;
    rampX.maxX = 4000;
    rampX.minY = 1000;
    rampX.maxY = 3000;
    rampX.startHeight = 0;
    rampX.endHeight = 1000;
    rampX.rampDirection = RampDirection::AlongX;

    // 创建沿Y轴延伸的斜坡
    TerrainRegion rampY;

    rampY.type = TerrainType::Ramp;
    rampY.minX = 6000;
    rampY.maxX = 8000;
    rampY.minY = 1000;
    rampY.maxY = 3000;
    rampY.startHeight = 0;
    rampY.endHeight = 1000;
    rampY.rampDirection = RampDirection::AlongY;

    // 添加两块斜坡
    assert(battlefield.getTerrain().addRegion(rampX));
    assert(battlefield.getTerrain().addRegion(rampY));

    // 创建两台机器人
    Robot robotX(Position{3000, 2000, 500}, 100, 50);
    Robot robotY(Position{7000, 2000, 500}, 100, 50);

    // 根据地形更新机器人姿态
    robotX.updateOrientation(battlefield.getTerrain());
    robotY.updateOrientation(battlefield.getTerrain());

    // 获取姿态
    RobotOrientation orientationX = robotX.getOrientation();
    RobotOrientation orientationY = robotY.getOrientation();

    // 计算理论坡度角
    double expectedAngle = std::atan2(1000.0, 2000.0);

    // 检查X轴斜坡的Pitch
    assert(std::abs(orientationX.pitch - expectedAngle) < 0.000001);

    // 检查X轴斜坡没有产生Roll
    assert(std::abs(orientationX.roll) < 0.000001);

    // 检查Y轴斜坡的Roll
    assert(std::abs(orientationY.roll - expectedAngle) < 0.000001);

    // 检查Y轴斜坡没有产生Pitch
    assert(std::abs(orientationY.pitch) < 0.000001);

    // 输出姿态角度，转换成角度制方便观察
    const double radiansToDegrees = 180.0 / std::acos(-1.0);

    std::cout << "X Ramp Pitch: "
              << orientationX.pitch * radiansToDegrees
              << " degrees" << std::endl;

    std::cout << "Y Ramp Roll: "
              << orientationY.roll * radiansToDegrees
              << " degrees" << std::endl;

    std::cout << "Robot ramp orientation test passed!"
              << std::endl;

    return 0;
}
