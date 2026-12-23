
#include "Robot.h"       // 引入 Robot 类
#include <cassert>       // 引入 assert 测试工具
#include <iostream>      // 引入输入输出功能
#include <string>        // 引入 string 类型

namespace {
// 新接口从机型获取伤害。用测试专用机型继续覆盖零伤害和负伤害两种输入。
class InvalidDamageRobot final : public Robot {
public:
    explicit InvalidDamageRobot(int value)
        : Robot(Position{2000, 2000, 0}, 100, 50), damage(value) {}

    int getAttackDamage() const override { return damage; }

private:
    int damage;
};
} // namespace

int main() {

    //测试初始状态
    Robot robot1(Position{2, 3}, 100, 50);
    Position pos = robot1.getPosition();
    assert(pos.x == 2 && pos.y == 3);//检查初始位置
    assert(robot1.getHp() == 100);//检查初始生命值
    assert(robot1.getMaxHp() == 100);//检查最大生命值
    assert(robot1.getAmmo() == 50);//检查初始弹药
    assert(robot1.getMaxAmmo() == 50);//检查最大弹药
    assert(robot1.getActionState() == ActionState::Ready);//检查初始行动状态

    //测试受到伤害
    robot1.takeDamage(30);
    assert(robot1.getHp() == 70);//检查受到伤害后生命值是否正确
    
    // 测试恢复生命值
    robot1.heal(20);
    assert(robot1.getHp() == 90);//检查恢复后的生命值

    //测试消耗弹药
    assert(robot1.consumeAmmo(10));//检查弹药消耗是否成功
    assert(robot1.getAmmo() == 40);//检查剩余弹药
    
    // 测试弹药不足的情况
    assert(!robot1.consumeAmmo(100));//弹药不足，应该返回false
    assert(robot1.getAmmo() == 40);//检查失败后弹药是否保持不变
    
    //测试移动
    robot1.moveTo(Position{5, 6});
    pos = robot1.getPosition();
    assert(pos.x == 5 && pos.y == 6);//检查移动后的位置
    
    // 存活时从 90 HP 超量恢复，验证生命值上限。
    robot1.heal(500);
    assert(robot1.getHp() == 100);//检查生命值不会超过最大生命值

    // 阵亡后不能通过回血复活。
    robot1.takeDamage(200);
    assert(robot1.getHp() == 0);//检查生命值不会低于0
    robot1.heal(500);
    assert(robot1.getHp() == 0);
    
    //测试正常攻击
    // 两车相距 800 mm，在基础 Robot 的 1000 mm 射程内。
    const Position origin{2000, 2000, 0};
    const Position inRange{2800, 2000, 0};
    Robot attacker(origin, 100, 50);
    Robot target(inRange, 100, 50);
    std::string message;
    assert(attacker.attack(target, message));//检查攻击是否成功
    assert(attacker.getAmmo() == 49);//检查攻击者是否消耗一发弹药
    assert(attacker.getHp() == 100);//检查攻击者生命值是否不变
    assert(attacker.getActionState() == ActionState::Acted);//检查攻击者行动状态
    assert(target.getHp() == 80);//基础 Robot 造成 20 点伤害
    assert(!message.empty());//检查是否返回攻击结果信息
    
    //测试攻击自己
    Robot selfRobot(origin, 100, 50);
    message = "";
    assert(!selfRobot.attack(selfRobot, message));//检查是否禁止攻击自己
    assert(selfRobot.getHp() == 100);//检查生命值是否不变
    assert(selfRobot.getAmmo() == 50);//检查弹药是否没有消耗
    assert(selfRobot.getActionState() == ActionState::Ready);//检查行动状态是否不变
    assert(!message.empty());//检查是否返回失败原因
    
    //测试非法伤害值
    InvalidDamageRobot zeroDamage(0);
    InvalidDamageRobot negativeDamage(-10);
    Robot damageTarget(inRange, 100, 50);
    message = "";
    assert(!zeroDamage.attack(damageTarget, message));//检查伤害为0的情况
    assert(message == "The damage must be positive integer!");
    assert(zeroDamage.getActionState() == ActionState::Ready);
    assert(zeroDamage.getAmmo() == 50);//检查弹药是否没有消耗
    assert(damageTarget.getHp() == 100);//检查目标生命值是否不变
    message = "";
    assert(!negativeDamage.attack(damageTarget, message));//检查负数伤害
    assert(message == "The damage must be positive integer!");
    assert(negativeDamage.getActionState() == ActionState::Ready);
    assert(negativeDamage.getAmmo() == 50);//检查弹药是否没有消耗
    assert(damageTarget.getHp() == 100);//检查目标生命值是否不变
    
    //测试攻击者死亡
    Robot deadAttacker(origin, 100, 50);
    Robot aliveTarget(inRange, 100, 50);
    deadAttacker.takeDamage(100);
    message = "";
    assert(!deadAttacker.attack(aliveTarget, message));//死亡机器人不能攻击
    assert(deadAttacker.getAmmo() == 50);//检查弹药是否没有消耗
    assert(aliveTarget.getHp() == 100);//检查目标是否没有受到伤害
    assert(deadAttacker.getActionState() == ActionState::Ready);//检查行动状态
    
    //测试目标死亡
    Robot aliveAttacker(origin, 100, 50);
    Robot deadTarget(inRange, 100, 50);
    deadTarget.takeDamage(100);
    message = "";
    assert(!aliveAttacker.attack(deadTarget, message));//不能攻击已经死亡的目标
    assert(aliveAttacker.getAmmo() == 50);//检查弹药是否没有消耗
    assert(deadTarget.getHp() == 0);//检查目标生命值
    assert(aliveAttacker.getActionState() == ActionState::Ready);//检查行动状
    
    //测试重复行动
    Robot actedRobot(origin, 100, 50);
    Robot firstTarget(inRange, 100, 50);
    Robot secondTarget(Position{2000, 2800, 0}, 100, 50);
    message = "";
    assert(actedRobot.attack(firstTarget, message));//第一次攻击应该成功
    assert(firstTarget.getHp() == 80);
    message = "";
    assert(!actedRobot.attack(secondTarget, message));//第二次攻击应该失败
    assert(actedRobot.getAmmo() == 49);//检查只消耗了一发弹药
    assert(actedRobot.getActionState() == ActionState::Acted);//检查行动状态
    assert(secondTarget.getHp() == 100);//检查第二个目标没有受到伤害
    
    //测试弹药不足
    Robot noAmmoRobot(origin, 100, 0);
    Robot ammoTarget(inRange, 100, 50);
    message = "";
    assert(!noAmmoRobot.attack(ammoTarget, message));//没有弹药，攻击应该失败
    assert(noAmmoRobot.getAmmo() == 0);//检查弹药数量
    assert(ammoTarget.getHp() == 100);//检查目标生命值
    assert(noAmmoRobot.getActionState() == ActionState::Ready);//检查行动状态
    std::cout << "All Robot tests passed!" << std::endl;

    return 0;
}
