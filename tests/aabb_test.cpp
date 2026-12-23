
#include "Map.h"
#include "SupplyZone.h"
#include <iostream>
#include <cassert>

int main(){

    Map battlefield(12000, 8000);

    // 测试1：正常添加一个三维障碍物
    AABB wall{
        3000, 3500,
        1000, 4000,
        0, 2500
    };

    assert(battlefield.addObstacle(wall));


    // 测试2：检查障碍物内部坐标
    assert(battlefield.isObstacle(Position{3200, 2000, 1000}));


    // 测试3：检查障碍物边界
    assert(battlefield.isObstacle(Position{3000, 2000, 1000}));

    assert(!battlefield.isObstacle(Position{3600, 2000, 1000}));


    // 测试4：检查两个障碍物是否发生重叠
    AABB overlappingWall{
        3400, 3800,
        2000, 4500,
        1000, 3000
    };

    assert(!battlefield.addObstacle(overlappingWall));


    // 测试5：检查两个障碍物仅仅接触边界的情况
    AABB touchingWall{
        3500, 4000,
        1000, 4000,
        0, 2500
    };

    assert(battlefield.addObstacle(touchingWall));


    // 测试6：检查障碍物尺寸是否合法
    AABB invalidWall{
        3000, 3000,
        1000, 4000,
        0, 2500
    };

    assert(!battlefield.addObstacle(invalidWall));


    // 测试7：检查障碍物是否超出地图
    AABB outsideWall{
        12000, 13000,
        1000, 2000,
        0, 2000
    };

    assert(!battlefield.addObstacle(outsideWall));


    // 测试8：检查障碍物是否会覆盖补给区域
    // 以原补给点 (6000, 2000, 0) 为底面中心。
    const SupplyZone supplyZone{{5950, 6050, 1950, 2050, 0, 100}, TeamColor::Blue};

    assert(battlefield.addSupplyZone(supplyZone));

    AABB supplyOverlap{
        5900, 6100,
        1900, 2100,
        0, 500
    };

    assert(!battlefield.addObstacle(supplyOverlap));


    // 测试9：检查补给区域是否能放在已有障碍物内部
    const SupplyZone insideWall{{3150, 3250, 1950, 2050, 0, 100}, TeamColor::Red};
    assert(!battlefield.addSupplyZone(insideWall));


    std::cout << "AABB collision test passed!" << std::endl;

    return 0;
}
