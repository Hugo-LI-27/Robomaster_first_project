#include "Map.h"
#include "SupplyZone.h"
#include <cassert>
#include <iostream>

namespace {
constexpr SupplyZone blueZone{{1000, 2000, 2000, 3000, 100, 600}, TeamColor::Blue};

void checkZone(Map& map, const SupplyZone& zone, bool expected) {
    const bool added = map.addSupplyZone(zone);
    assert(added == expected);
}

void testValidBounds() {
    Map map(12000, 8000);
    checkZone(map, {{0, 12000, 0, 8000, 0, 500}, TeamColor::Blue}, true);
    assert(map.isSupplyZone({0, 0, 0}, TeamColor::Blue));
    assert(map.isSupplyZone({11999, 7999, 499}, TeamColor::Blue));
    assert(!map.isSupplyZone({12000, 7999, 499}, TeamColor::Blue));
    assert(!map.isSupplyZone({11999, 8000, 499}, TeamColor::Blue));

    // 每个非法盒子使用空地图，确保失败原因与已有区域重叠无关。
    const AABB invalid[] = {
        {100, 100, 100, 200, 0, 50}, {101, 100, 100, 200, 0, 50},
        {100, 200, 100, 100, 0, 50}, {100, 200, 101, 100, 0, 50},
        {100, 200, 100, 200, 50, 50}, {100, 200, 100, 200, 51, 50},
        {-1, 100, 0, 100, 0, 50}, {0, 100, -1, 100, 0, 50},
        {0, 100, 0, 100, -1, 50},
        {11900, 12001, 0, 100, 0, 50}, {0, 100, 7900, 8001, 0, 50}
    };
    for (const AABB& bounds : invalid) {
        Map empty(12000, 8000);
        checkZone(empty, {bounds, TeamColor::Red}, false);
    }
}

void testOwnerAndFaces() {
    Map map(12000, 8000);
    checkZone(map, blueZone, true);
    checkZone(map, {{9000, 10000, 2000, 3000, 0, 500}, TeamColor::Red}, true);
    assert(map.isSupplyZone({9500, 2500, 0}, TeamColor::Red));
    assert(!map.isSupplyZone({9500, 2500, 0}, TeamColor::Blue));

    // 分别固定另外两轴在区间内部，逐面检查最小值包含、最大值不包含。
    const Position inside[] = {
        {1000, 2000, 100}, {1999, 2999, 599},
        {1000, 2500, 300}, {1500, 2000, 300}, {1500, 2500, 100}
    };
    const Position outside[] = {
        {999, 2500, 300}, {1500, 1999, 300}, {1500, 2500, 99},
        {2000, 2500, 300}, {1500, 3000, 300}, {1500, 2500, 600}
    };
    for (const Position& p : inside) {
        assert(map.isSupplyZone(p, TeamColor::Blue));
        assert(!map.isSupplyZone(p, TeamColor::Red));
    }
    for (const Position& p : outside) {
        assert(!map.isSupplyZone(p, TeamColor::Blue));
        assert(!map.isSupplyZone(p, TeamColor::Red));
    }
}

void testZoneOverlap() {
    Map map(12000, 8000);
    checkZone(map, blueZone, true);
    checkZone(map, blueZone, false);
    checkZone(map, {blueZone.bounds, TeamColor::Red}, false);
    checkZone(map, {{1200, 1500, 2100, 2500, 200, 400}, TeamColor::Blue}, false);
    // 三轴各重叠 1 mm 也必须拒绝。两个区域仅共享边界面则可以相邻。
    checkZone(map, {{1999, 2400, 2999, 3500, 599, 800}, TeamColor::Red}, false);
    assert(!map.isSupplyZone({2200, 3200, 700}, TeamColor::Red));
    checkZone(map, {{2000, 2400, 2000, 3000, 100, 600}, TeamColor::Red}, true);
    assert(!map.isSupplyZone({2000, 2500, 300}, TeamColor::Blue));
    assert(map.isSupplyZone({2000, 2500, 300}, TeamColor::Red));
    // 同一水平投影可以上下分层，交界高度只属于上层。
    checkZone(map, {{1000, 2000, 2000, 3000, 600, 800}, TeamColor::Red}, true);
    assert(!map.isSupplyZone({1500, 2500, 600}, TeamColor::Blue));
    assert(map.isSupplyZone({1500, 2500, 600}, TeamColor::Red));
}

void testObstacleOrder(const AABB& wall, bool overlaps) {
    Map obstacleFirst(12000, 8000);
    const bool wallAdded = obstacleFirst.addObstacle(wall);
    assert(wallAdded);
    checkZone(obstacleFirst, blueZone, !overlaps);
    assert(obstacleFirst.isObstacle(wall));
    assert(obstacleFirst.isSupplyZone({1500, 2500, 300}, TeamColor::Blue) == !overlaps);

    Map zoneFirst(12000, 8000);
    checkZone(zoneFirst, blueZone, true);
    const bool accepted = zoneFirst.addObstacle(wall);
    assert(accepted == !overlaps);
    assert(zoneFirst.isObstacle(wall) == !overlaps);
    assert(zoneFirst.isSupplyZone({1500, 2500, 300}, TeamColor::Blue));
}
} // namespace

int main() {
    testValidBounds();
    testOwnerAndFaces();
    testZoneOverlap();
    testObstacleOrder({1999, 2400, 2999, 3500, 599, 800}, true);
    testObstacleOrder({1200, 1500, 2100, 2500, 200, 400}, true);
    testObstacleOrder({500, 1000, 2000, 3000, 100, 600}, false);
    testObstacleOrder({1000, 2000, 2000, 3000, 600, 800}, false);
    std::cout << "\tMap supply zone tests passed!" << std::endl;
    return 0;
}
