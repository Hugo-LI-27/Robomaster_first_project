#include "Terrain.h"
#include "OBB.h"
#include "RobotOrientation.h"
#include <iostream>
#include <cassert>
#include <cmath>

int main(){

    // ==============================
    // 测试1：X轴斜坡 Pitch 碰撞
    // ==============================

    Terrain xTerrain;

    TerrainRegion xRamp;
    xRamp.type = TerrainType::Ramp;
    xRamp.minX = 0;
    xRamp.maxX = 4000;
    xRamp.minY = 0;
    xRamp.maxY = 2000;
    xRamp.startHeight = 0;
    xRamp.endHeight = 2000;
    xRamp.rampDirection = RampDirection::AlongX;

    assert(xTerrain.addRegion(xRamp));

    // 创建两台位于X轴斜坡的机器人
    Position xPos1{1000, 1000, 0};
    Position xPos2{1700, 1000, 0};

    // 根据地形计算机器人高度
    xPos1.z = xTerrain.getSurfaceHeight(xPos1);
    xPos2.z = xTerrain.getSurfaceHeight(xPos2);

    // 获取斜坡姿态
    RobotOrientation xOri1 = xTerrain.getOrientationAt(xPos1);
    RobotOrientation xOri2 = xTerrain.getOrientationAt(xPos2);

    // 检查Pitch是否正确
    double expectedPitch = std::atan2(2000.0, 4000.0);

    assert(std::abs(xOri1.pitch - expectedPitch) < 1e-8);
    assert(std::abs(xOri2.pitch - expectedPitch) < 1e-8);

    // 根据位置和姿态创建OBB
    OBB xBox1 = makeOBB(xPos1, 900, 600, 700, xOri1);
    OBB xBox2 = makeOBB(xPos2, 900, 600, 700, xOri2);

    // 两台机器人应该发生碰撞
    assert(isOBBOverlap(xBox1, xBox2));

    std::cout << "X ramp Pitch collision test passed!" << std::endl;


    // ==============================
    // 测试2：Y轴斜坡 Roll 碰撞
    // ==============================

    Terrain yTerrain;

    TerrainRegion yRamp;
    yRamp.type = TerrainType::Ramp;
    yRamp.minX = 0;
    yRamp.maxX = 2000;
    yRamp.minY = 0;
    yRamp.maxY = 4000;
    yRamp.startHeight = 0;
    yRamp.endHeight = 2000;
    yRamp.rampDirection = RampDirection::AlongY;

    assert(yTerrain.addRegion(yRamp));

    // 创建两台位于Y轴斜坡的机器人
    Position yPos1{1000, 1000, 0};
    Position yPos2{1000, 1500, 0};

    yPos1.z = yTerrain.getSurfaceHeight(yPos1);
    yPos2.z = yTerrain.getSurfaceHeight(yPos2);

    // 获取机器人姿态
    RobotOrientation yOri1 = yTerrain.getOrientationAt(yPos1);
    RobotOrientation yOri2 = yTerrain.getOrientationAt(yPos2);

    // 检查Roll是否正确
    double expectedRoll = std::atan2(2000.0, 4000.0);

    assert(std::abs(yOri1.roll - expectedRoll) < 1e-8);
    assert(std::abs(yOri2.roll - expectedRoll) < 1e-8);

    // 创建OBB
    OBB yBox1 = makeOBB(yPos1, 900, 600, 700, yOri1);
    OBB yBox2 = makeOBB(yPos2, 900, 600, 700, yOri2);

    // 检查碰撞
    assert(isOBBOverlap(yBox1, yBox2));

    std::cout << "Y ramp Roll collision test passed!" << std::endl;


    // ==============================
    // 测试3：斜坡机器人与平地机器人碰撞
    // ==============================

    Terrain mixedTerrain;

    // 创建X轴斜坡
    TerrainRegion mixedRamp;
    mixedRamp.type = TerrainType::Ramp;
    mixedRamp.minX = 0;
    mixedRamp.maxX = 4000;
    mixedRamp.minY = 0;
    mixedRamp.maxY = 2000;
    mixedRamp.startHeight = 0;
    mixedRamp.endHeight = 2000;
    mixedRamp.rampDirection = RampDirection::AlongX;

    assert(mixedTerrain.addRegion(mixedRamp));

    // 创建与斜坡相邻的高地区域
    TerrainRegion highland;
    highland.type = TerrainType::Highland;
    highland.minX = 4001;
    highland.maxX = 8000;
    highland.minY = 0;
    highland.maxY = 2000;
    highland.startHeight = 2000;
    highland.endHeight = 2000;

    assert(mixedTerrain.addRegion(highland));

    // 创建一台斜坡机器人
    Position rampPosition{3800, 1000, 0};
    rampPosition.z = mixedTerrain.getSurfaceHeight(rampPosition);

    // 创建一台平地机器人
    Position flatPosition{4200, 1000, 0};
    flatPosition.z = mixedTerrain.getSurfaceHeight(flatPosition);

    // 分别获取姿态
    RobotOrientation rampOrientation =
        mixedTerrain.getOrientationAt(rampPosition);

    RobotOrientation flatOrientation =
        mixedTerrain.getOrientationAt(flatPosition);

    // 确保一台机器人有Pitch，另一台保持水平
    assert(rampOrientation.pitch > 0.0);

    assert(std::abs(flatOrientation.pitch) < 1e-8);
    assert(std::abs(flatOrientation.roll) < 1e-8);

    // 创建两台机器人的OBB
    OBB rampBox = makeOBB(
        rampPosition, 900, 600, 700, rampOrientation
    );

    OBB flatBox = makeOBB(
        flatPosition, 900, 600, 700, flatOrientation
    );

    // 检查不同姿态下的碰撞
    assert(isOBBOverlap(rampBox, flatBox));

    std::cout << "Ramp and flat collision test passed!" << std::endl;


    // ==============================
    // 测试4：不同倾斜角度下的碰撞与分离
    // ==============================

    // 创建Pitch为25度的机器人
    RobotOrientation pitchOrientation;
    pitchOrientation.pitch = 25.0 * std::acos(-1.0) / 180.0;

    // 创建Roll为-30度的机器人
    RobotOrientation rollOrientation;
    rollOrientation.roll = -30.0 * std::acos(-1.0) / 180.0;

    // 创建第一台机器人
    Position positionA{6000, 3000, 1000};

    // 创建距离较近的第二台机器人
    Position positionB{6200, 3000, 1000};

    OBB boxA = makeOBB(
        positionA, 900, 600, 700, pitchOrientation
    );

    OBB boxB = makeOBB(
        positionB, 900, 600, 700, rollOrientation
    );

    // 不同倾斜姿态下仍然应该能够识别真实碰撞
    assert(isOBBOverlap(boxA, boxB));

    // 将第二台机器人移动到较远的位置
    Position farPosition{8000, 3000, 1000};

    OBB farBox = makeOBB(
        farPosition, 900, 600, 700, rollOrientation
    );

    // 距离足够远时应该识别为分离
    assert(!isOBBOverlap(boxA, farBox));

    std::cout << "Different orientation collision test passed!" << std::endl;


    // ==============================
    // 所有测试完成
    // ==============================

    std::cout << std::endl;
    std::cout << "All Terrain OBB tests passed!" << std::endl;

    return 0;
}
