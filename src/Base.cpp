#include "Base.h"
#include <stdexcept>//提供标准异常类，基地初始化出现异常值用这个来解决

Base::Base(Position startPosition, int initialMaxHp)
    :position(startPosition),
    hp(initialMaxHp),
    maxHp(initialMaxHp){
        if(initialMaxHp <= 0){
            throw std::invalid_argument("Invalid baseHp!");//throw抛出异常
        }
    }
//获取基地
Position Base::getPosition() const{
    return position;
}
int Base::getHp() const{
    return hp;
}
int Base::getMaxHp() const{
    return maxHp;
}
//实现基地受到伤害
void Base::takeDamage(int damage){
    if(damage <= 0){
        return;
    }
    if(damage >= hp){//伤害大于等于剩余生命值时摧毁基地
        hp = 0;
    }else{
        hp = hp - damage;
    }
}
//判断基地是否被摧毁
bool Base::isDestroyed() const{
    return hp == 0;
}