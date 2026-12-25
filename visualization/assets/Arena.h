#ifndef RM_VIS_ARENA_H
#define RM_VIS_ARENA_H
#include "Geometry.h"

namespace rm {
// 场地和顶盖分开装配，切换可见性时无需重新生成模型。
void buildArena(const Field& field, Shape& floor, Shape& roof);
Shape buildBase(int team);
}
#endif
