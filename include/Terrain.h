#ifndef TERRAIN_H
#define TERRAIN_H
#include "Position.h"
#include <vector>
#include "AABB.h"
#include "RobotOrientation.h"

enum class TerrainType{//地形类型
    Ground,
    Highland,
    Ramp,
    Tunnel
};
enum class RampDirection{//定义斜坡的方向
    AlongX,
    AlongY
};
struct TerrainRegion{//描述地形区域
    TerrainType type = TerrainType::Ground;
    //区域中xy轴的最值
    int minX = 0;
    int maxX = 0;
    int minY = 0;
    int maxY = 0;
    //起始点高度
    int startHeight = 0;
    int endHeight = 0;
    RampDirection rampDirection = RampDirection::AlongX;//斜坡的方向
    int ceilingHeight = 0;//隧道的最高高度
};
class Terrain{
    private: 
    std::vector<TerrainRegion> regions;//保存所有地形区域
    public:
    bool addRegion(const TerrainRegion& region);//添加地形区域
    int getSurfaceHeight(const Position& position) const;//获取地面的高度
    bool canStandAt(const Position& position, int robotHeight)const;//判断robot能不能站在该位置
    bool canStandAt(const AABB& box) const;//根据完整碰撞箱判断能否站立
    RobotOrientation getOrientationAt(const Position& position) const;//根据位置地形看robot应该采用何种姿态
    
};

#endif