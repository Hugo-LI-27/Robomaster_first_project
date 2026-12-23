#include "Terrain.h"
#include <cmath>

//实现添加地形区域
bool Terrain::addRegion(const TerrainRegion& region){
    if(region.minX > region.maxX || region.minY > region.maxY){//检查区域坐标合不合法
        return false;
    }
    if(region.startHeight < 0 || region.endHeight < 0){//高度不能为负数
        return false;
    }
    if(region.type == TerrainType::Ramp){//检查斜坡的长度是不是有效的
        if(region.rampDirection == RampDirection::AlongX && region.minX == region.maxX){
            return false;
        }
        if(region.rampDirection == RampDirection::AlongY && region.minY == region.maxY){
            return false;
        }
    }
    if(region.type == TerrainType::Tunnel){//检查隧道的顶部高度是不是有效的
        if(region.ceilingHeight <=region.startHeight){
            return false;
        }
    }
    for(const TerrainRegion& existing: regions){
        bool separated = region.maxX < existing.minX || region.minX > existing.maxX|| region.maxY <existing.minY || region.minY > existing.maxY;
        if(!separated){
            return false;
        }
    }
    regions.push_back(region);//添加合法地形到vector中
    return true;
}
//实现获取指定坐标的地面高度
int Terrain::getSurfaceHeight(const Position& position) const{
    for(const TerrainRegion& region: regions){//遍历所有的地形区域
        if(position.x < region.minX || position.x > region.maxX || position.y < region.minY|| position.y > region.maxY){//判断坐标是否位于当前区域
            continue;
        }
        if(region.type != TerrainType::Ramp){//如果不是斜坡的话就直接返回固定高度
        return region.startHeight;
    }
    //如果是斜坡的话就要计算一下该位置的高度
    int coordinate;
    int minCoordinate;
    int maxCoordinate;
    if(region.rampDirection == RampDirection::AlongX){//斜坡沿着x轴延伸
        coordinate = position.x;
        minCoordinate = region.minX;
        maxCoordinate = region.maxX;
    }
    else{//斜坡沿着y轴延伸
        coordinate = position.y;
        minCoordinate = region.minY;
        maxCoordinate = region.maxY;
    }
    // 使用线性插值计算斜坡高度
    int height = region.startHeight +
    static_cast<int>((static_cast<long long>(region.endHeight) - region.startHeight) * (coordinate - minCoordinate) / (maxCoordinate - minCoordinate));//计算当前高度=高度差× robot走了多远 / 斜坡总长度
    return height;
    
    }
    return 0;
}
//实现判断机器人在指定位置会不会穿模
bool Terrain::canStandAt(const Position& position, int robotHeight) const{
    if(robotHeight <= 0){
        return false;
    }
    int surfaceHeight = getSurfaceHeight(position);//获取当前的地面高度
    if(position.z != surfaceHeight){//robot的最低位置得与地面高度一致
        return false;
    }
    for(const TerrainRegion& region: regions){//检查指定位置是不是tunnel
        if(region.type == TerrainType::Tunnel && position.x >= region.minX && position.x <= region.maxX && position.y >= region.minY && position.y <= region.maxY){
            int robotTop = position.z + robotHeight;//计算robot顶部的z坐标
            if(robotTop > region.ceilingHeight){//robot的顶部不能超过隧道顶部
            return false;
            }
        }
    }
    return true;

}
//根据robot的完整三位碰撞箱判断能否站立
bool Terrain::canStandAt(const AABB& box) const{
    if(box.minX > box.maxX|| box.minY > box.maxY || box.minZ >= box.maxZ){//坐标检查
        return false;
    }
    Position basePosition{//计算robot底部中心的位置
        box.minX + (box.maxX - box.minX) / 2,
        box.minY + (box.maxY - box.minY) / 2,
        box.minZ
    };
    int robotHeight = box.maxZ - box.minZ;//计算实际高度
    if(!canStandAt(basePosition, robotHeight)){//检查地面高度和中心位置
        return false;
    }
    for(const TerrainRegion& region: regions){
        if(region.type != TerrainType::Tunnel){//单独检查隧道
            continue;
        }
        bool separated = box.maxX <= region.minX || box.minX >= region.maxX || box.maxY <= region.minY || box.minY >= region.maxY;//看碰撞箱与隧道在xy平面上有没有分离
        if(separated){//没重叠就继续检查下一个区域
            continue;
        }
        if(box.maxZ > region.ceilingHeight){//顶部不能穿出隧道顶部
            return false;
        }
    }
    return true;
}
//根据指定位置地形计算robot应该采用的姿态
RobotOrientation Terrain::getOrientationAt(const Position& position) const{
    RobotOrientation orientation;//创建默认姿态平地上保持水平
    for(const TerrainRegion& region: regions){
        if(position.x < region.minX || position.x > region.maxX || position.y < region.minY || position.y > region.maxY){//检查位置是否位于当前位置
            continue;
        }
        if(region.type != TerrainType::Ramp){//遇到斜坡调整robot姿态
            continue;
        }
        double heightDifference = static_cast<double>(region.endHeight) - region.startHeight;//计算斜坡的高度差
        if(region.rampDirection == RampDirection::AlongX){//判断斜坡往哪个方向延伸
            double horizontalDistance = region.maxX - region.minX;//计算水平长度
            orientation.pitch = std::atan2(heightDifference,horizontalDistance);//根据坡度计算pitch
        }else{
            double horizontalDistance = region.maxY - region.minY;//计算在y轴上的水平长度
            orientation.roll = std::atan2(heightDifference, horizontalDistance);//根据坡度计算roll

        }
        return orientation;
    }
    return orientation;
}