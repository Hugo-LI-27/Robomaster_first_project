
#include <iostream>
#include <cassert>
#include "Map.h"
#include "AABB.h"
#include "SupplyZone.h"

// 用原测试点作为底面中心，构造边长 100 mm 的有效障碍盒。
static AABB obstacleBoxAt(const Position& p) {
	return AABB{p.x - 50, p.x + 50, p.y - 50, p.y + 50, p.z, p.z + 100};
}

int main() {

	Map battlefield(12000, 8000);

	// 测试地图尺寸
	assert(battlefield.getLengthX() == 12000);
	assert(battlefield.getWidthY() == 8000);

	// 测试三维坐标是否在地图范围内
	assert(battlefield.isInside(Position{0, 0, 0}));
	assert(battlefield.isInside(Position{5000, 3000, 800}));
	assert(battlefield.isInside(Position{12000, 8000, 0}));

	// 测试超出地图边界的情况
	assert(!battlefield.isInside(Position{12001, 3000, 0}));
	assert(!battlefield.isInside(Position{5000, 8001, 0}));
	assert(!battlefield.isInside(Position{5000, 3000, -1}));

	// 测试添加障碍物
	Position obstacle1{2000, 3000, 0};
	assert(battlefield.addObstacle(obstacleBoxAt(obstacle1)));

	// 检查障碍物是否成功添加
	assert(battlefield.isObstacle(obstacle1));

	// 检查是否能够重复添加障碍物
	assert(!battlefield.addObstacle(obstacleBoxAt(obstacle1)));

	// 检查是否能够在地图外添加障碍物
	assert(!battlefield.addObstacle(obstacleBoxAt(Position{13000, 3000, 0})));

	// 测试不同高度的相同水平坐标
	Position obstacle2{2000, 3000, 800};
	assert(!battlefield.isObstacle(obstacle2)); // 下层障碍不应占用上层坐标
	assert(battlefield.addObstacle(obstacleBoxAt(obstacle2)));
	assert(battlefield.isObstacle(obstacle2));

	// 测试添加补给区域
	Position supply1{5000, 5000, 0};
	const SupplyZone blueZone{obstacleBoxAt(supply1), TeamColor::Blue};
	assert(battlefield.addSupplyZone(blueZone));

	// 检查补给区域是否成功添加
	assert(battlefield.isSupplyZone(supply1, TeamColor::Blue));
	assert(!battlefield.isSupplyZone(supply1, TeamColor::Red));

	// 检查是否能够重复添加补给区域
	assert(!battlefield.addSupplyZone(blueZone));

	// 检查补给区域是否能够与障碍物重叠
	const SupplyZone blockedZone{obstacleBoxAt(obstacle1), TeamColor::Red};
	assert(!battlefield.addSupplyZone(blockedZone));

	// 检查障碍物是否能够与补给区域重叠
	assert(!battlefield.addObstacle(obstacleBoxAt(supply1)));

	// 测试地图通行情况
	assert(battlefield.isWalkable(Position{1000, 1000, 0}));
	assert(!battlefield.isWalkable(obstacle1));
	assert(!battlefield.isWalkable(Position{13000, 1000, 0}));

	std::cout << "3D Map test passed!" << std::endl;

	return 0;
}
