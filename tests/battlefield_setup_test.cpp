#include "BattlefieldSetup.h"
#include "HeavyRobot.h"
#include "InfantryRobot.h"
#include "SentryRobot.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

namespace {
// 障碍物和补给区采用左闭右开区间，分别探测每个面的内侧和外侧。
template<class Contains>
void checkBounds(const AABB& box, Contains contains) {
    for (int x : {box.minX, box.maxX - 1}) {
        for (int y : {box.minY, box.maxY - 1}) {
            for (int z : {box.minZ, box.maxZ - 1}) {
                assert(contains(Position{x, y, z}));
            }
        }
    }
    assert(!contains(Position{box.minX - 1, box.minY, box.minZ}));
    assert(!contains(Position{box.maxX, box.minY, box.minZ}));
    assert(!contains(Position{box.minX, box.minY - 1, box.minZ}));
    assert(!contains(Position{box.minX, box.maxY, box.minZ}));
    assert(!contains(Position{box.minX, box.minY, box.minZ - 1}));
    assert(!contains(Position{box.minX, box.minY, box.maxZ}));
}

void checkWallsAndSupplies(const Map& map) {
    for (int x : {3400, 8100}) {
        for (int y : {2600, 5000}) {
            const AABB wall{x, x + 500, y, y + 400, 0, 700};
            assert(map.isInside(wall) && map.isObstacle(wall));
            checkBounds(wall, [&](Position p) { return map.isObstacle(p); });
            const InfantryRobot robot({x + 250, y + 200, 0});
            assert(!map.canRobotStandAt(robot.getCollisionOBB(), robot.getCollisionBox()));
        }
    }
    for (int x : {2000, 10000}) {
        const TeamColor owner = x == 2000 ? TeamColor::Blue : TeamColor::Red;
        const TeamColor opponent = x == 2000 ? TeamColor::Red : TeamColor::Blue;
        const AABB zone{x - 700, x + 700, 3400, 4600, 0, 100};
        assert(map.isInside(zone) && !map.isObstacle(zone));
        checkBounds(zone, [&](Position p) { return map.isSupplyZone(p, owner); });
        assert(!map.isSupplyZone({x, 4000, 0}, opponent));
    }
}

void checkCentralLane(const Map& map) {
    const Terrain& terrain = map.getTerrain();
    const double slope = std::atan2(500.0, 999.0);
    const InfantryRobot infantry({2000, 4000, 0});
    // 逐毫米检查坡面与高台的接缝，覆盖两个坡脚及两端平地。
    for (int x = 3999; x <= 8001; ++x) {
        const bool left = x >= 4000 && x <= 4999;
        const bool right = x >= 7001 && x <= 8000;
        int z = 0;
        if (left) z = (x - 4000) * 500 / 999;
        if (right) z = 500 - (x - 7001) * 500 / 999;
        if (x >= 5000 && x <= 7000) z = 500;
        const Position p{x, 4000, z};
        const RobotOrientation angle = terrain.getOrientationAt(p);
        assert(terrain.getSurfaceHeight(p) == z);
        assert(std::abs(angle.pitch - (left ? slope : right ? -slope : 0.0)) < 1e-9);
        assert(angle.roll == 0.0 && angle.yaw == 0.0);
        assert(map.canRobotStandAt(infantry.getCollisionOBBAt(p, angle),
                                   infantry.getCollisionBoxAt(p)));
        assert(!terrain.canStandAt({x, 4000, z + 1}, infantry.getRobotHeight()));
        for (int y : {3000, 5000}) assert(terrain.getSurfaceHeight({x, y, 0}) == z);
        for (int y : {2999, 5001}) assert(terrain.getSurfaceHeight({x, y, 0}) == 0);
    }
}

void checkTunnel(const Map& map, int minY, int maxY, int clearance) {
    const Terrain& terrain = map.getTerrain();
    const int y = (minY + maxY) / 2;
    for (int edgeX : {4500, 7500}) {
        for (int edgeY : {minY, maxY}) {
            const Position p{edgeX, edgeY, 0};
            assert(terrain.canStandAt(p, clearance));
            assert(!terrain.canStandAt(p, clearance + 1));
        }
    }
    for (int x : {4499, 7501}) assert(terrain.canStandAt({x, y, 0}, 700));
    for (int outside : {minY - 1, maxY + 1}) assert(terrain.canStandAt({6000, outside, 0}, 700));

    // 用实际车体检查整条通道，不能仅用中心点判断是否可通行。
    for (int x = 4500; x <= 7500; x += 50) {
        const Position p{x, y, 0};
        const auto fits = [&](const Robot& r) {
            return map.canRobotStandAt(r.getCollisionOBB(), r.getCollisionBox());
        };
        assert(fits(InfantryRobot(p)));
        assert(fits(SentryRobot(p)) == (clearance == 675));
        assert(!fits(HeavyRobot(p)));
    }
}

void checkStarts(const Map& map) {
    // 主程序分别创建两队。核对六个出生点的完整车体以及全部 15 对 OBB。
    std::vector<OBB> boxes;
    for (int x : {2000, 10000}) {
        const bool blue = x == 2000;
        const Position base{blue ? 1000 : 11000, 4000, 0};
        assert(map.isWalkable(base) && map.getTerrain().getSurfaceHeight(base) == base.z);
        const HeavyRobot heavy({x, 2000, 0});
        const InfantryRobot infantry({x, 4000, 0});
        const SentryRobot sentry({x, 6000, 0});
        const Robot* robots[] = {&heavy, &infantry, &sentry};
        for (const Robot* robot : robots) {
            const Position p = robot->getPosition();
            const OBB box = robot->getCollisionOBB();
            assert(map.isInside(box) && map.canRobotStandAt(box, robot->getCollisionBox()));
            assert(map.getTerrain().getSurfaceHeight(p) == p.z);
            assert(map.isSupplyZone(p, TeamColor::Blue) == (blue && robot == &infantry));
            assert(map.isSupplyZone(p, TeamColor::Red) == (!blue && robot == &infantry));
            for (const OBB& other : boxes) assert(!isOBBOverlap(box, other));
            boxes.push_back(box);
        }
    }
    assert(boxes.size() == 6);
}
} // namespace

int main() {
    Map map(12000, 8000);
    const bool initialized = setupBattlefield(map);
    assert(initialized);
    checkWallsAndSupplies(map);
    checkCentralLane(map);
    checkTunnel(map, 1200, 2400, 675);
    checkTunnel(map, 5600, 6800, 625);
    checkStarts(map);
    std::cout << "Battlefield setup tests passed.\n";
}
