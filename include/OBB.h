#ifndef OBB_H
#define OBB_H
#include "AABB.h"
#include "Position.h"
#include "RobotOrientation.h"
#include <array>
#include <cmath>
//定义三维浮点向量
struct Vector3D{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};
//定义有方向的三位碰撞箱
struct OBB{
    Vector3D center;//碰撞箱中心
    std::array<Vector3D, 3> axes;//三个局部坐标轴在世界坐标中的方向
    std::array<double, 3> halfExtents;//三个方向上的半尺寸
};
//根据robot位置尺寸和姿态创建OBB
inline OBB makeOBB(const Position& position, int length, int width, int height, const RobotOrientation& orientation){
    double cy = std::cos(orientation.yaw);//计算YAW的三角函数
    double sy = std::sin(orientation.yaw);
    double cp = std::cos(-orientation.pitch);//pitch取符号，使正Pitch代表robot沿x轴向上爬
    double sp = std::sin(-orientation.pitch);
    double cr = std::cos(orientation.roll);//计算Roll的三角函数
    double sr = std::sin(orientation.roll);
    //计算旋转矩阵Rz * Ry(-pitch) * Rx(Roll)
    double r00 = cy * cp;
    double r01 = cy * sp * sr - sy * cr;
    double r02 = cy *sp *cr + sy * sr;
    double r10 = sy *cp;
    double r11 = sy* sp * sr + cy * cr;
    double r12 = sy * sp * cr - cy * sr;
    double r20 = -sp;
    double r21 = cp * sr;
    double r22 = cp * cr;
    OBB box;
    box.axes[0] = {r00, r10, r20};//旋转矩阵三列分别代表三个局部坐标轴
    box.axes[1] = {r01, r11, r21};
    box.axes[2] = {r02, r12, r22};
    box.center = {//计算碰撞箱中心沿局部z轴移动半个高度
        position.x +box.axes[2].x * height / 2.0,
        position.y + box.axes[2].y * height / 2.0,
        position.z + box.axes[2].z * height / 2.0
    };
    box.halfExtents = {
        length / 2.0, 
        width / 2.0, 
        height / 2.0
    };
    return box;
}
inline AABB getAABBFromOBB(const OBB& box){//根据OBB计算一个包围的AABB用于快速筛选
    AABB result;
    //计算OBB在世界x轴上的最大投影范围
    double extentX = std::abs(box.axes[0].x) * box.halfExtents[0] + 
    std::abs(box.axes[1].x) * box.halfExtents[1] +
    std::abs(box.axes[2].x) * box.halfExtents[2];
    //计算OBB在世界y轴上的最大投影范围
    double extentY = std::abs(box.axes[0].y) * box.halfExtents[0] +
    std::abs(box.axes[1].y) * box.halfExtents[1] +
    std::abs(box.axes[2].y) * box.halfExtents[2];
    //计算OBB在世界z轴上的最大投影范围
    double extentZ = std::abs(box.axes[0].z) * box.halfExtents[0] +
    std::abs(box.axes[1].z) * box.halfExtents[1] +
    std::abs(box.axes[2].z) * box.halfExtents[2];
    result.minX = static_cast<int>(std::floor(box.center.x - extentX));//向上取整和向下取整，确保AABB能完整包住OBB
    result.maxX = static_cast<int>(std::ceil(box.center.x + extentX));
    result.minY = static_cast<int>(std::floor(box.center.y - extentY));
    result.maxY = static_cast<int>(std::ceil(box.center.y + extentY));
    result.minZ = static_cast<int>(std::floor(box.center.z - extentZ));
    result.maxZ = static_cast<int>(std::ceil(box.center.z + extentZ));
    return result;

}
inline bool isOBBOverlap(const OBB& a, const OBB& b){//使用分离轴定理判断两个OBB是否发生重叠
    AABB aabbA = getAABBFromOBB(a);//使用AABB快速筛选
    AABB aabbB = getAABBFromOBB(b);
    if(!isAABBOverlap(aabbA, aabbB)){
        return false;
    }
    const double epilson = 1e-8;
    double rotation[3][3];
    double absRotation[3][3];
    for(int i = 0; i < 3; i++){//计算两个OBB局部坐标轴之间的点积
        for(int j = 0; j  < 3; j++){
            rotation[i][j] = a.axes[i].x * b.axes[j].x + a.axes[i].y * b.axes[j].y + a.axes[i].z * b.axes[j].z;
            absRotation[i][j] = std::abs(rotation[i][j]) + epilson;

        }
    }
    double dx = b.center.x - a.center.x;
    double dy = b.center.y - a.center.y;
    double dz = b.center.z - a.center.z;
    double t[3] = {
        dx * a.axes[0].x + dy * a.axes[0].y + dz * a.axes[0].z,
        dx * a.axes[1].x + dy * a.axes[1].y + dz * a.axes[1].z,
        dx * a.axes[2].x + dy * a.axes[2].y + dz * a.axes[2].z
    };
    for(int i = 0; i < 3; i++){//检查A自身的三个坐标轴
        double ra = a.halfExtents[i];
        double rb = b.halfExtents[0] * absRotation[i][0] +
        b.halfExtents[1] * absRotation[i][1] +
        b.halfExtents[2] * absRotation[i][2];
        if(std::abs(t[i]) > ra + rb){
            return false;
        }
    }
    for(int j = 0; j < 3; j++){//检查B自身的三个坐标轴
        double rb = b.halfExtents[j];
        double ra = a.halfExtents[0] * absRotation[0][j] +
        a.halfExtents[1] * absRotation[1][j] +
        a.halfExtents[2] * absRotation[2][j];
        double distance = std::abs(t[0] * rotation[0][j] + t[1] * rotation[1][j] + t[2] * rotation[2][j]);
        if(distance > ra + rb){
            return false;
        }
    }
    for(int i = 0; i < 3; i++){//检查A和B的三个坐标轴两两叉乘形成的九个分离轴
        int i1 = (i + 1) % 3;
        int i2 = (i + 2) % 3;
        for(int j = 0; j < 3; j++){
            int j1 = (j + 1) % 3;
            int j2 = (j + 2) % 3;
            double ra = a.halfExtents[i1] * absRotation[i2][j] + a.halfExtents[i2] * absRotation[i1][j];//计算 AB碰撞箱的投影半径
            double rb = b.halfExtents[j1] * absRotation[i][j2] + b.halfExtents[j2] * absRotation[i][j1];
            double distance = std::abs(t[i2] * rotation[i1][j] - t[i1] * rotation[i2][j]);//计算两个碰撞箱之间的中心距离
            if(distance > ra + rb){//只要找到一个分离轴，就可以判断两个OBB没有发生碰撞
                return false;
            }
        }
    }
    return true;

}

#endif