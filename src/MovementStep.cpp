#include "MovementStep.h"
#include <cmath>

Position getNextMovementPosition(const Position& currentPosition, const Position& targetPosition){
    const int simulationStep = 50;
    double dx =static_cast<double>(targetPosition.x) - currentPosition.x;
    double dy = static_cast<double>(targetPosition.y) - currentPosition.y;
    double distance = std::sqrt(dx* dx + dy * dy);//计算剩余水平距离
    Position nextPosition = currentPosition;
    if(distance <= simulationStep){//剩余距离不足一步的时候直接到达目标
        nextPosition.x = targetPosition.x;
        nextPosition.y = targetPosition.y;

    }else{
        double ratio = simulationStep / distance;//计算本次移动距离的比例
        nextPosition.x = static_cast<int>(std::lround(dx *ratio)) + nextPosition.x;
        nextPosition.y = static_cast<int>(std::lround(dy * ratio)) + nextPosition.y;
    }
    return nextPosition;
}