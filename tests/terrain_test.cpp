
#include "Terrain.h"
#include <iostream>
#include <cassert>

int main() {

    Terrain terrain;

    // 测试1：添加高地
    TerrainRegion highland;

    highland.type = TerrainType::Highland;
    highland.minX = 1000;
    highland.maxX = 2000;
    highland.minY = 1000;
    highland.maxY = 2000;
    highland.startHeight = 500;

    assert(terrain.addRegion(highland));

    assert(terrain.getSurfaceHeight(Position{1500, 1500, 0}) == 500);

    assert(terrain.canStandAt(Position{1500, 1500, 500}, 300));

    assert(!terrain.canStandAt(Position{1500, 1500, 0}, 300));


    // 测试2：添加斜坡
    TerrainRegion ramp;

    ramp.type = TerrainType::Ramp;
    ramp.minX = 4000;
    ramp.maxX = 6000;
    ramp.minY = 1000;
    ramp.maxY = 2000;
    ramp.startHeight = 0;
    ramp.endHeight = 500;
    ramp.rampDirection = RampDirection::AlongX;

    assert(terrain.addRegion(ramp));

    assert(terrain.getSurfaceHeight(Position{5000, 1500, 0}) == 250);

    assert(terrain.canStandAt(Position{5000, 1500, 250}, 300));


    // 测试3：添加隧道
    TerrainRegion tunnel;

    tunnel.type = TerrainType::Tunnel;
    tunnel.minX = 8000;
    tunnel.maxX = 10000;
    tunnel.minY = 1000;
    tunnel.maxY = 2000;
    tunnel.startHeight = 0;
    tunnel.ceilingHeight = 600;

    assert(terrain.addRegion(tunnel));

    assert(terrain.canStandAt(Position{9000, 1500, 0}, 500));

    assert(!terrain.canStandAt(Position{9000, 1500, 0}, 700));


    // 测试4：普通地面
    assert(terrain.getSurfaceHeight(Position{100, 100, 0}) == 0);

    std::cout << "Terrain test passed!" << std::endl;

    return 0;
}
