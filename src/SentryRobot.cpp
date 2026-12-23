#include "SentryRobot.h"

//初始化Sentry
SentryRobot::SentryRobot(Position startPosition)
    : Robot(startPosition, 150, 24){}
//获取Sentry类型
std::string SentryRobot::getRobotType() const{
    return "Sentry";
}
//伤害
int SentryRobot::getAttackDamage() const{
    return 15;
}
//移动
int SentryRobot::getMoveRange() const{
    return 1;
}
//移动范围
int SentryRobot::getAttackRange() const{
    return 5;
}
//长度
int SentryRobot::getRobotLength() const{
    return 800;
}
//宽度
int SentryRobot::getRobotWidth() const{
    return 800;
}
//高度
int SentryRobot::getRobotHeight() const{
    return 650;
}

