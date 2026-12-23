#include "Robot.h"
#include "Map.h"
#include <cmath>
#include "MovementStep.h"


//初始化
Robot::Robot(Position startPosition, int initialMaxHp, int initialMaxAmmo)
    : position(startPosition),//初始化机器人位置
      hp(initialMaxHp), //初始化当前生命值
      maxHp(initialMaxHp), //初始化最大生命值
      ammo(initialMaxAmmo), //初始化当前弹药
      maxAmmo(initialMaxAmmo)//初始化最大弹药
{}
//实现获取机器人当前位置且不能修改private成员
Position Robot::getPosition() const{
    return position; //返回当前位置
}
//实现获取robot当前姿态
RobotOrientation Robot::getOrientation() const{
    return orientation;
}
//设置robot姿态
void Robot::setOrientation(const RobotOrientation& newOrientation){
    orientation = newOrientation;
}
//根据当前地形更新robot的姿态
void Robot::updateOrientation(const Terrain& terrain){
    RobotOrientation newOrientation = terrain.getOrientationAt(position);//根据地形计算新的姿态
    newOrientation.yaw = orientation.yaw;//保留原来的水平朝向
    orientation = newOrientation;//更新robot姿态
}
//当前生命值
int Robot::getHp() const{
    return hp; //返回当前生命值
}
//最大生命值
int Robot::getMaxHp() const{
    return maxHp; //返回最大生命值
}
//弹药数量
int Robot::getAmmo() const{
    return ammo; //返回弹药数量
}
//最大弹药数量
int Robot::getMaxAmmo() const{
    return maxAmmo; //返回最大弹药数量
}
//当前行动状态
ActionState Robot::getActionState() const{
    return actionState; //返回当前行动状态
}
//实现标记运动状态
bool Robot::markActed(){
    if(hp <= 0){//检查robot是否还活着
        return false;
    }
    if(actionState != ActionState::Ready){//检查状态是不是acted 是的话就不用改了
        return false;
    }
    actionState = ActionState::Acted;
    return true;
}
//实现重置运动状态
void Robot::resetActionState(){
    if(hp > 0){//活着的robot才能重置
        actionState = ActionState::Ready;
    }
}
//实现收到伤害函数
void Robot::takeDamage(int damage){
    if(damage <= 0){//伤害是负数的话就不执行
                return;
            }
            hp = hp - damage;//从当前的生命值扣除伤害
            if(hp < 0){//小于零的话直接视作0战亡状态
                hp = 0;
                return;
            }
}
//实现回血函数
void Robot::heal(int amount){
    if(amount <= 0 || hp <= 0){//回血量是负数的话不执行
        return;
    }
    if(amount >= maxHp - hp){//如果回完之后hp超出限制了就直接视作满血
        hp = maxHp;
    }else{
        hp = hp + amount;
    }
}
//实现消耗弹药函数
bool Robot::consumeAmmo(int amount1){
    if(amount1 <= 0){//如果消耗数量是负数就返回false
        return false;
    }
    if(ammo < amount1){//如果想要打的弹药比实际持有弹药多返回false，不允许消耗
        return false;
    }
    ammo = ammo - amount1;//正常消耗
    return true;//代表成功消耗
}
//实现弹药恢复
void Robot::restoreAmmo(int amount){
    if(amount <= 0 || hp <= 0){
        return;
    }
    if(amount >= maxAmmo -ammo){
        ammo = maxAmmo;
    }else{
        ammo = ammo + amount;
    }
}
//实现移动函数
void Robot::moveTo(Position newPosition){
    position = newPosition;
}
//实现尝试移动
bool Robot::tryMove(const Position& targetPosition, const Map& battlefield, std::string& message){
    if(hp <= 0){
        message = "The robot has died!";
        return false;
    }
    if(actionState != ActionState::Ready){//看robot在本回合行动了没有
        message = "The robot has already acted!";
        return false;
    }
    Position checkPosition{//看目标位置在不在地图内
        targetPosition.x,
        targetPosition.y,
        0
    };
    if(!battlefield.isInside(checkPosition)){
        message = "The target position is outside the map!";
        return false;
    }
    //计算robot在XY平面上的移动距离
    long long dx = static_cast<long long>(targetPosition.x) - position.x;
    long long dy = static_cast<long long>(targetPosition.y) - position.y;
    if(dx == 0 && dy == 0){//先不允许下达原地移动的指令
        message = "The robot is already at this position!";
        return false;
    }
    long long maxMoveDistance = static_cast<long long>(getMoveRange()) * 1000;//计算robot移动的最大距离，规定移动一个单位为1000mm
    if(dx * dx + dy * dy > maxMoveDistance * maxMoveDistance){//不能让robot一下子瞬移
        message = "The target position is too far!";
        return false;
    }
    Position finalPosition = position;
    while(finalPosition.x != targetPosition.x || finalPosition.y != targetPosition.y){
        Position samplePosition = getNextMovementPosition(finalPosition, targetPosition);
        samplePosition.z = battlefield.getTerrain().getSurfaceHeight(samplePosition);//根据当前位置的地形计算z轴高度
        RobotOrientation sampleOrientation = battlefield.getTerrain().getOrientationAt(samplePosition);//根据采样位置计算姿态
        sampleOrientation.yaw = orientation.yaw;
        AABB sampleBox = getCollisionBoxAt(samplePosition);//根据当前位置生成碰撞箱
        OBB sampleOBB = getCollisionOBBAt(samplePosition, sampleOrientation);
        if(!battlefield.canRobotStandAt(sampleOBB, sampleBox)){//检查当前采样点能不能同行
            message = "The movement path is blocked!";
            return false;
        }
        finalPosition = samplePosition;//目标位置为最后一个采样 
    } 
    position = finalPosition;
    updateOrientation(battlefield.getTerrain());//根据最终位置地形更新robot姿态
    actionState = ActionState::Acted;
    message = "Movement completed!";
    return true;
}
//实现攻击函数
bool Robot::attack(Robot& target, std::string& message){
    if(this == &target){//不能打自己
        message = "You can't attack yourself!";
        return false;
    }
    const int damage = getAttackDamage();
    if(damage <= 0){//伤害要是正数才能进行攻击
        message = "The damage must be positive integer!";
        return false;
    }
    if(hp <= 0){//检查攻击者是否存活
        message = "The attacker has died!";
        return false;
    }
    if(target.getHp() <= 0){//检查目标是否存活
        message = "The target has died!";
        return false;
    }
    if(actionState != ActionState::Ready){//检查行动状态
        message = "The robot is not ready to attack! You need to change the actionState!";
        return false;
    }
    if(!isTargetInRange(target)){//看在不在射程内
        message = "The target is out of the attack range!";
        return false;
    }

    if(ammo <= 0){//检查有没有充足弹药
        message = "You don't have enough ammo!";
        return false;
    }
    //以上if都不存在就执行攻击
    ammo = ammo - 1;//先每次只打一发弹药
    target.takeDamage(damage);//target消耗血量
    actionState = ActionState::Acted;//把状态调到acted
    message = "Attack is finished!";
    return true;

}
//实现获取robot类型
std::string Robot::getRobotType() const{
    return "Robot";
}
//实现获取攻击伤害
int Robot::getAttackDamage() const{
    return 20;
}
//实现获取移动
int Robot::getMoveRange() const{
    return 1;
}
bool Robot::isTargetInRange(const Robot& target) const{
    return isPositionInRange(target.getPosition());
}
bool Robot::isPositionInRange(const Position& targetPosition) const{
    double dx = static_cast<double>(targetPosition.x) - position.x;
    double dy = static_cast<double>(targetPosition.y) - position.y;
    double dz = static_cast<double>(targetPosition.z) - position.z;
    double attackRange = static_cast<double>(getAttackRange()) * 1000.0;//转化为mm
    return attackRange > 0 && dx * dx + dy * dy + dz * dz <= attackRange * attackRange;//比较实际距离的平方与最大射程的平方
}
//实现不同的攻击范围
int Robot::getAttackRange() const{
    return 1;
}
//实现获取robot的自身高度
int Robot::getRobotHeight() const{
    return 500;
}
//实现获取robot长度
int Robot::getRobotLength() const{
    return 600;
}
//实现获取robot宽度
int Robot::getRobotWidth() const{
    return 600;
}
//实现计算三维碰撞箱
AABB Robot::getCollisionBoxAt(const Position& center) const{
    int halfLength = getRobotLength() / 2;//计算半长半宽
    int halfWidth = getRobotWidth() / 2;
    AABB box;
    box.minX = center.x - halfLength;//计算x轴方向的边界
    box.maxX = center.x + halfLength;
    box.minY = center.y - halfWidth;//y轴边界
    box.maxY = center.y + halfWidth;
    box.minZ = center.z;//z轴边界
    box.maxZ = center.z + getRobotHeight();
    return box;
}
//获取当前真实位置的碰撞箱
AABB Robot::getCollisionBox() const{
    return getCollisionBoxAt(position);
}
// 获取机器人当前的旋转碰撞箱
OBB Robot::getCollisionOBB() const{
    return getCollisionOBBAt(position, orientation);
}
// 根据指定位置和姿态生成旋转碰撞箱
OBB Robot::getCollisionOBBAt(const Position& center, const RobotOrientation& checkOrientation) const{
    return makeOBB(
        center,
        getRobotLength(),
        getRobotWidth(),
        getRobotHeight(),
        checkOrientation
    );
}

