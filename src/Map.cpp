#include "Map.h"
#include"OBB.h"

OBB makeObstacleOBB(const AABB& box){//将原本地图中的AABB障碍物转化成OBB
    OBB result;//地图障碍物本身不会像robot一样做姿态的旋转或者改变，所以局部坐标等于世界坐标
    result.center = {
        (static_cast<double>(box.minX) + box.maxX) / 2.0,
        (static_cast<double>(box.minY) + box.maxY) / 2.0,
        (static_cast<double>(box.minZ) + box.maxZ) / 2.0
    };
    result.axes = {//设置三个互相垂直坐标
        Vector3D{1.0, 0.0, 0.0},
        Vector3D{0.0, 1.0, 0.0},
        Vector3D{0.0, 0.0, 1.0}
    };
    result.halfExtents = {//计算三个方向的半尺寸
        (box.maxX - box.minX) / 2.0,
        (box.maxY - box.minY) / 2.0,
        (box.maxZ -box.minZ) / 2.0
    };
    return result;

}
Map::Map(int mapLengthX, int mapWidthY)//初始化地图宽度和高度
    :  widthY(mapWidthY), lengthX(mapLengthX){}
//实现判断两个position的坐标是否相同
bool Map::samePosition(const Position& a, const Position& b) const{
    return a.x ==b.x && a.y == b.y && a.z == b.z;
}
//实现获取地图长度
int Map::getLengthX() const{
    return lengthX;
}
//实现获取地图宽度
int Map::getWidthY() const{
    return widthY;
}
//实现判断坐标是否在地图范围内
bool Map::isInside(const Position& position) const{
    if(position.x < 0 || position.x > lengthX){//看x轴
        return false;
    }
    if(position.y < 0 || position.y > widthY){//看y轴
        return false;
    }
    if(position.z < 0){//物体不能去地图另一边
        return false;
    }
    return true;
}

//实现判断碰撞箱在不在地图范围内
bool Map::isInside(const AABB& box) const{
    if(box.minX >= box.maxX|| box.minY >= box.maxY || box.minZ >= box.maxZ){//检查碰撞箱本身合不合法
        return false;
    }
    if(box.minX < 0 || box.maxX >lengthX){//检查x轴
        return false;
    }
    if(box.minY < 0 || box.maxY > widthY){//y轴
        return false;
    }
    if(box.minZ < 0){//z轴
        return false;
    }
    return true;
}
//实现判断OBB是否位于地图范围内
bool Map::isInside(const OBB& box)const{
    AABB boundingBox = getAABBFromOBB(box);//获取OBB在世界坐标体系中的外接AABB
    return isInside(boundingBox);
    
}
//实现判断某个坐标是否存在障碍物
bool Map::isObstacle(const Position& position) const{
    for(const AABB& obstacle: obstacles){//遍历所有障碍物
        if(position.x >= obstacle.minX &&position.x < obstacle.maxX && position.y >= obstacle.minY && position.y < obstacle.maxY && position.z >= obstacle.minZ && position.z < obstacle.maxZ){//判断xyz是不是都在障碍物范围内
            return true;
        }
    }
    return false;
}
//实现判断机器人碰撞箱是否与地图中的障碍物发生重叠
bool Map::isObstacle(const AABB& box) const{
    for(const AABB& obstacle: obstacles){
        if(isAABBOverlap(box, obstacle)){
            return true;
        }
    }
    return false;
}
//实现判断OBB是否与图中的障碍物发生碰撞
bool Map::isObstacle(const OBB& box)const{
    for(const AABB& obstacle: obstacles){
        OBB obstacleBox = makeObstacleOBB(obstacle);//将地图障碍物转化位OBB
        if(isOBBOverlap(box, obstacleBox)){//用封装好的分离轴判断有没有发生碰撞
            return true;
        }

    }
    return false;
}
//实现判断该位置可不可以通过
bool Map::isWalkable(const Position& position) const{
    if(!isInside(position) || isObstacle(position)){
        return false;
    }
    return true;
}
//实现判断坐标是否属于补给区域
bool Map::isSupplyZone(const Position& position, TeamColor owner) const{
    for(const SupplyZone& zone: supplyZones){
        if(zone.owner != owner){//跳过不属于自己队伍的补给区域
            continue;
        }
        const AABB& box = zone.bounds;//获取补给区的范围
        if(position.x >= box.minX && position.x < box.maxX && position.y >= box.minY && position.y < box.maxY && position.z >= box.minZ && position.z < box.maxZ){//看robot在不在补给区域内
            return true;
        }
    }
    return false;
}
//实现在地图上添加障碍物
bool Map::addObstacle(const AABB& obstacle){
    if(obstacle.minX >= obstacle.maxX || obstacle.minY >= obstacle.maxY || obstacle.minZ >= obstacle.maxZ){//检查障碍物的长宽高是否合法
        return false;
    }
    if(obstacle.minX < 0 || obstacle.maxX > lengthX || obstacle.minY < 0 || obstacle.maxY > widthY || obstacle.minZ < 0){//检查障碍物是否超出地图范围
        return false;
    }
    // 检查是否与已有障碍物发生重叠
    for(const AABB& existing : obstacles){
        bool overlap = obstacle.minX < existing.maxX && obstacle.maxX > existing.minX && obstacle.minY < existing.maxY && obstacle.maxY > existing.minY && obstacle.minZ < existing.maxZ && obstacle.maxZ > existing.minZ;
        if(overlap){
            return false;
        }
    }
    // 检查障碍物是否覆盖补给区域
    for(const SupplyZone& zone : supplyZones){
        if(isAABBOverlap(obstacle, zone.bounds)){
            return false;
        }
    }
    obstacles.push_back(obstacle);//添加障碍物到vector
    return true;
}
//实现在地图上添加补给区域
bool Map::addSupplyZone(const SupplyZone& zone){
    if(!isInside(zone.bounds)){//检查坐标是否在地图内
        return false;
    }
    if(isObstacle(zone.bounds)){//补给区域不与障碍物重叠
        return false;
    }
    for(const SupplyZone& existing: supplyZones){
        if(isAABBOverlap(zone.bounds, existing.bounds)){//两队的补给区域不重叠
            return false;
        }
    }
    supplyZones.push_back(zone);//添加补给区域到vector
    return true;
}
//实现获取地图中的地形图象
Terrain& Map::getTerrain(){
    return terrain;
}
//实现只读地形对象
const Terrain& Map::getTerrain() const{
    return terrain;
}
bool Map::canRobotStandAt(const Position& position, int robotHeight) const{
    if(!isWalkable(position)){//检查地图边界和障碍物
        return false;
    }
    if(!terrain.canStandAt(position, robotHeight)){//检查地形高度和隧道
        return false;
    }
    return true;
}
bool Map::canRobotStandAt(const AABB& box)const{
    if(!isInside(box)){//边界
        return false;
    }
    if(isObstacle(box)){//不与障碍物重叠
        return false;
    }
    if(!terrain.canStandAt(box)){
        return false;
    }
    return true;
}
bool Map::canRobotStandAt(const OBB& robotBox, const AABB& terrainBox) const{
    AABB boundingBox = getAABBFromOBB(robotBox);//获取旋转车体在世界坐标体系中的外接ABAB
    if(boundingBox.minX < 0 || boundingBox.maxX > lengthX){//不能超出x轴范围
        return false;
    }
    if(boundingBox.minY < 0 || boundingBox.maxY > widthY){
        return false;
    }
    if(terrainBox.minX >= terrainBox.maxX || terrainBox.minY >= terrainBox.maxY || terrainBox.minZ >= terrainBox.maxZ){//检查未旋转的地形参考盒
        return false;
    }
    if(terrainBox.minZ < 0){
        return false;
    }
    if(isObstacle(robotBox)){
        return false;
    }
    if(!terrain.canStandAt(terrainBox)){
        return false;
    }
    return true;
}
