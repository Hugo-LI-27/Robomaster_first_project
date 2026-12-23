#include "BattlefieldSetup.h"

bool setupBattlefield(Map& battlefield){
    Terrain& terrain = battlefield.getTerrain();//获取地图中的地形对象
    // 左侧上坡坡道
    TerrainRegion leftRamp{
        TerrainType::Ramp,
        4000, 4999,//x轴范围
        3000, 5000,//y轴范围
        0, 500,//起始高度和结束高度
        RampDirection::AlongX,
        0//非隧道地形不需要净空高度
    };
    TerrainRegion highland{//中央高地高度为500mm
        TerrainType::Highland,
        5000, 7000,
        3000, 5000,
        500, 500,
        RampDirection::AlongX,
        0
    };
    TerrainRegion rightRamp{//右侧下坡坡
        TerrainType::Ramp,
        7001, 8000,
        3000, 5000,
        500, 0,
        RampDirection::AlongX,
        0
    };
    TerrainRegion lowTunnel{//低隧道只允许Infantry通过
        TerrainType::Tunnel,
        4500, 7500,
        5600, 6800,
        0, 0,
        RampDirection::AlongX,
        625
    };
    TerrainRegion highTunnel{//高隧道，允许Infantry和Sentry通过
        TerrainType::Tunnel,
        4500, 7500,
        1200, 2400,
        0, 0,
        RampDirection::AlongX,
        675
    };
    if(!terrain.addRegion(leftRamp) || !terrain.addRegion(highland) || !terrain.addRegion(rightRamp) || !terrain.addRegion(lowTunnel) || !terrain.addRegion(highTunnel)){//将所有地形添加到地图
        return false;
    }
    if(!battlefield.addObstacle(AABB{3400, 3900, 2600, 3000, 0, 700}) || !battlefield.addObstacle(AABB{8100, 8600, 2600, 3000, 0, 700}) ||!battlefield.addObstacle(AABB{3400, 3900, 5000, 5400, 0, 700}) 
        || !battlefield.addObstacle(AABB{8100, 8600, 5000, 5400, 0, 700})){//添加四个对称分布的障碍物
        return false;
    }
    SupplyZone blueSupply{//创建双方补给区域
        {1300, 2700, 3400, 4600, 0, 100},
        TeamColor::Blue
    };
    SupplyZone redSupply{
        {9300, 10700, 3400, 4600, 0, 100},
        TeamColor::Red
    };
    if(!battlefield.addSupplyZone(blueSupply) || !battlefield.addSupplyZone(redSupply)){
        return false;
    }
    return true;//战场初始化成功
}