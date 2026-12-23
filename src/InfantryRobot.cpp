#include "InfantryRobot.h"

//初始化Infantry
InfantryRobot::InfantryRobot(Position startPosition)
    : Robot(startPosition, 140, 20){}
//获取Infantry类型
std::string InfantryRobot::getRobotType() const{
    return "Infantry";
}
//伤害
int InfantryRobot::getAttackDamage() const{
    return 20;
}
//移动
int InfantryRobot::getMoveRange() const{
    return 2;
}
//移动范围
int InfantryRobot::getAttackRange() const{
    return 3;
}
//长度
int InfantryRobot::getRobotLength() const{
    return 700;
}
//宽度
int InfantryRobot::getRobotWidth() const{
    return 600;
}
//高度
int InfantryRobot::getRobotHeight() const{
    return 600;
}
