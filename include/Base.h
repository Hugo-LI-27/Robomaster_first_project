#ifndef BASE_H
#define BASE_H

#include "Position.h"

class Base{
    private://设定基地数值
    Position position;
    int hp;
    int maxHp;
    public:
    Base(Position startPosition, int initialMaxHp);
    Position getPosition() const;//w位置
    int getHp() const;//当前血量
    int getMaxHp() const;//最大
    void takeDamage(int damage);//受到伤害
    bool isDestroyed() const;//有没有被摧毁
};

#endif