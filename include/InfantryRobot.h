#ifndef INFANTRY_ROBOT_H
#define INFANTRY_ROBOT_H
#include "Robot.h"

class InfantryRobot: public Robot{//Infantry 继承Robot后重写父类虚函数
    public:
    InfantryRobot(Position startPosition);
    std::string getRobotType() const override;
    int getAttackDamage() const override;
    int getMoveRange() const override;
    int getAttackRange() const override;
    int getRobotLength() const override;
    int getRobotWidth() const override;
    int getRobotHeight() const override;
};
#endif