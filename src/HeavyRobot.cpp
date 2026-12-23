#include "HeavyRobot.h"

//初始化Heavy
HeavyRobot::HeavyRobot(Position startPosition)
    : Robot(startPosition, 180, 10){}
//获取robot类型
std::string HeavyRobot::getRobotType() const{
    return "Heavy";
}
//伤害
int HeavyRobot::getAttackDamage() const{
    return 40;
}
//移动
int HeavyRobot::getMoveRange() const{
    return 1;
}
//移动范围
int HeavyRobot::getAttackRange() const{
    return 3;
}
//长度
int HeavyRobot::getRobotLength() const{
    return 900;
}
//宽度
int HeavyRobot::getRobotWidth() const {
    return 800;
}
//高度
int HeavyRobot::getRobotHeight() const{
    return 700;
}