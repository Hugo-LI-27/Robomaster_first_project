#ifndef AABB_H
#define AABB_H

//定义三位包围盒
struct AABB{
    int minX = 0;
    int maxX = 0;
    int minY = 0;
    int maxY = 0;
    int minZ = 0;
    int maxZ = 0;
};
//判断两个三维碰撞箱是否发生重叠
inline bool isAABBOverlap(const AABB& a, const AABB& b){
    bool overlapX = a.minX < b.maxX && a.maxX > b.minX;//看x轴是否重叠
    bool overlapY = a.minY < b.maxY && a.maxY > b.minY;//y
    bool overlapZ = a.minZ < b.maxZ && a.maxZ > b.minZ;//z
    return overlapX && overlapY && overlapZ;
}

#endif