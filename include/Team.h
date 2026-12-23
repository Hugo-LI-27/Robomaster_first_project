#ifndef TEAM_H
#define TEAM_H

#include <vector>      
#include "Robot.h"  
#include <cstddef>
#include <memory>  
#include "Base.h"

class Team {
private:
    std::vector<std::unique_ptr<Robot>> robots; //保存当前队伍中的所有robot
    Base base;
public:
    void addRobot(std::unique_ptr<Robot> robot) ;//添加robot
    std::size_t getRobotCount() const;//获取不同team里的robot数量
    Robot& getRobot(std::size_t index);//可修改，获取指定位置的robot,必须返回引用，不然获取不到team中保存得的原robot
    const Robot& getRobot(std::size_t index)const;//只读
    Team(Position basePosition, int initialBaseHp);
    Base& getBase();//可修改
    const Base& getBase() const;//只读
};

#endif
