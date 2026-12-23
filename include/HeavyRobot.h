#ifndef HEAVY_ROBOT_H
#define HEAVY_ROBOT_H
#include "Robot.h"

class HeavyRobot: public Robot{//继承Robot后重写父类的虚函数
    public:
    HeavyRobot(Position startPosition);
    std::string getRobotType() const override;
    int getAttackDamage() const override;
    int getMoveRange() const override;
    int getAttackRange() const override;
    int getRobotLength() const override;
    int getRobotWidth() const override;
    int getRobotHeight() const override;
};


#endif