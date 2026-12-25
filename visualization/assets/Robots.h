#ifndef RM_VIS_ROBOTS_H
#define RM_VIS_ROBOTS_H
#include "Geometry.h"

namespace rm {
// 三种原创装配体，构建后按核心碰撞尺寸统一标定。
Shape buildRobot(const Robot& robot, int team);
}
#endif
