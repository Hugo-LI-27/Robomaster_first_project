#ifndef MAP_H
#define MAP_H

#include "Position.h"
#include <vector>
#include "Terrain.h"
#include "AABB.h"
#include "SupplyZone.h"

struct OBB;
class Map{
    private:
    int widthY;//地图宽度
    int lengthX;//地图长度
    std::vector<AABB> obstacles;//保存所有障碍物的三维包围盒
    std::vector<SupplyZone> supplyZones;//保存所有补给区域坐标
    bool samePosition(const Position& a, const Position& b) const;//判断两个坐标是否相同
    Terrain terrain;//保存地图内的地形信息
    public:
    Map(int maplengthX, int mapWidthY);//创建地图
    int getWidthY() const;
    int getLengthX() const;
    bool isInside(const Position& position) const;//判断坐标在不在地图范围内
    bool isInside(const AABB& box)const;//判断碰撞箱是否在地图范围内
    bool isInside(const OBB& box)const;
    bool isObstacle(const Position& position) const;//判断移动坐标是不是障碍物
    bool isObstacle(const AABB& box) const;//判断三维碰撞箱是否与障碍物重叠
    bool isObstacle(const OBB& box)const;
    bool isWalkable(const Position& position) const;//判断该位置是否可以通行
    bool isSupplyZone(const Position& pposition, TeamColor owner) const;//判断是不是补给区域
    bool addObstacle(const AABB& obstacle);//添加障碍物
    bool addSupplyZone(const SupplyZone& zone);//添加补给区域
    Terrain& getTerrain();//获取地形对象
    const Terrain& getTerrain() const;//只读方式获取地形对象
    bool canRobotStandAt(const Position& position, int robotHeight) const;//综合判断robot会不会穿模
    bool canRobotStandAt(const AABB& box) const;//robot在碰撞箱时不能穿模
    bool canRobotStandAt(const OBB& robotBox, const AABB& terrainBox)const;

};

#endif