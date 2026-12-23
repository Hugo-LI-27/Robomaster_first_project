
#include "Map.h"
#include "AABB.h"
#include <iostream>
#include <cassert>

int main() {

	Map battlefield(12000, 8000);

	// 测试1：检查普通地面
	Position ground{1000, 1000, 0};

	assert(battlefield.canRobotStandAt(ground, 300));


	// 测试2：检查地图边界
	assert(!battlefield.canRobotStandAt(Position{13000, 1000, 0}, 300));

	assert(!battlefield.canRobotStandAt(Position{1000, 1000, -1}, 300));


	// 测试3：检查障碍物
	Position obstacle{3000, 3000, 0};
	// 障碍物按体积添加，仍用原来的地面点和机器人高度检查通行。
	const AABB obstacleBox{2950, 3050, 2950, 3050, 0, 100};
	assert(battlefield.addObstacle(obstacleBox));

	assert(!battlefield.canRobotStandAt(obstacle, 300));


	// 测试4：添加高地并检查机器人能否站立
	TerrainRegion highland;

	highland.type = TerrainType::Highland;
	highland.minX = 4000;
	highland.maxX = 5000;
	highland.minY = 1000;
	highland.maxY = 2000;
	highland.startHeight = 500;

	assert(battlefield.getTerrain().addRegion(highland));

	Position highlandPosition{4500, 1500, 500};

	assert(battlefield.canRobotStandAt(highlandPosition, 300));

	assert(!battlefield.canRobotStandAt(Position{4500, 1500, 0}, 300));


	// 测试5：添加斜坡并检查高度计算
	TerrainRegion ramp;

	ramp.type = TerrainType::Ramp;
	ramp.minX = 6000;
	ramp.maxX = 8000;
	ramp.minY = 1000;
	ramp.maxY = 2000;
	ramp.startHeight = 0;
	ramp.endHeight = 500;
	ramp.rampDirection = RampDirection::AlongX;

	assert(battlefield.getTerrain().addRegion(ramp));

	Position rampPosition{7000, 1500, 250};

	assert(battlefield.canRobotStandAt(rampPosition, 300));

	assert(!battlefield.canRobotStandAt(Position{7000, 1500, 0}, 300));


	// 测试6：添加隧道并检查机器人能否通过
	TerrainRegion tunnel;

	tunnel.type = TerrainType::Tunnel;
	tunnel.minX = 9000;
	tunnel.maxX = 11000;
	tunnel.minY = 1000;
	tunnel.maxY = 2000;
	tunnel.startHeight = 0;
	tunnel.ceilingHeight = 600;

	assert(battlefield.getTerrain().addRegion(tunnel));

	Position tunnelPosition{10000, 1500, 0};

	assert(battlefield.canRobotStandAt(tunnelPosition, 500));

	assert(!battlefield.canRobotStandAt(tunnelPosition, 700));


	std::cout << "Map and Terrain integration test passed!" << std::endl;

	return 0;
}
