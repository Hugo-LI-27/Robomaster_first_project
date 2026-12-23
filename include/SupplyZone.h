#ifndef SUPPLY_ZONE_H
#define SUPPLY_ZONE_H

#include "AABB.h"


enum class TeamColor{//定义补给区域所属队伍
    Blue,
    Red
};
struct SupplyZone{//定义三维补给区域
    AABB bounds;//设定空间范围
    TeamColor owner;//补给区域所属队伍
};

#endif