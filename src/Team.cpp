#include "Team.h"


Team::Team(Position basePosition, int initialBaseHp)
    :base(basePosition, initialBaseHp){}
Base& Team::getBase(){
    return base;
}
const Base& Team::getBase() const{
    return base;
}
//实现添加robot函数
void Team::addRobot(std::unique_ptr<Robot> robot){
    if(robot != nullptr){
        robots.push_back(std::move(robot));//将传入的robot对象添加到vector中
    }
}
//实现获取robot数量函数
std::size_t Team::getRobotCount() const{
    return robots.size();//返回vector中robot的数量
}
//实现获取robot函数
Robot& Team::getRobot(std::size_t index){
    return *robots.at(index);//返回vector里的指定robot对象,at()防止用户访问越界
}
//只读方式获取指定位置的robot
const Robot& Team::getRobot(std::size_t index) const{
    return *robots.at(index);
}