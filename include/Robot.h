#ifndef ROBOT_H 
#define ROBOT_H
#include "Position.h"
#include <iostream>
#include <string>
#include"AABB.h"
#include "RobotOrientation.h"
#include "OBB.h"

class Map;
class Terrain;
enum class ActionState{//定义robot的行动状态
    Ready,//尚未行动
    Acted//已经行动
};
class Robot{
    private:
    ActionState actionState = ActionState::Ready;//明确robot的行动状态,然后把每台robot的初始行动状态都设置为还未行动
    Position position;//明确robot位置
    int hp;//当前的生命值
    int maxHp;//最大生命值
    int ammo;//当前弹药
    int maxAmmo;//最大弹药
    RobotOrientation orientation;//三维旋转姿态
    public:
    Robot(Position startPosition, int initialMaxHp, int initialMaxAmmo);
    virtual ~Robot() = default;
    virtual std::string getRobotType() const;//获取robot类型
    virtual int getAttackDamage() const;//获取不同robot的伤害
    virtual int getMoveRange() const;//获取不同robot的移动
    virtual int getAttackRange() const;//不同的攻击距离
    bool isTargetInRange(const Robot& target)const;//射程
    bool isPositionInRange(const Position& targetPosition)const;
    virtual int getRobotHeight() const;//获取robot的高度，以mm为单位
    virtual int getRobotWidth() const;//宽度
    virtual int getRobotLength() const; //长度
    AABB getCollisionBox() const;//根据robot的位置和尺寸计算碰撞箱
    AABB getCollisionBoxAt(const Position& center) const; //根据指定位置生成碰撞箱
    OBB getCollisionOBB() const;//获取当前机器人的旋转碰撞箱
    OBB getCollisionOBBAt(const Position& center, const RobotOrientation& checkOrientation) const; //根据指定位置和姿态生成碰撞箱
    Position getPosition() const;//获取当前位置
    int getHp() const;//获取当前生命值
    int getMaxHp() const;//获取最大生命
    int getAmmo() const;//获取当前弹药
    int getMaxAmmo() const;//获取最大弹药
    ActionState getActionState() const;//获取行动状态
    bool markActed();//标记行动已完成
    void resetActionState();//重置robot的行动状态
    void takeDamage(int damage);//受到伤害
    void heal(int amount);//回血
    bool consumeAmmo(int amount1);//消耗弹药
    void restoreAmmo(int amount);
    void moveTo(Position newPosition);//移动
    bool tryMove(const Position& targetPosition, const Map& battlefield, std::string& message);//尝试移动机器人
    bool attack(Robot& target, std::string& message);//攻击
    RobotOrientation getOrientation() const;//获取robot当前状态
    void setOrientation(const RobotOrientation& newOrientation);//设置robot姿态
    void updateOrientation(const Terrain& terrain);//根据当前地形自动更新姿态

};
#endif
