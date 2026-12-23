#include "Team.h"
#include <cassert>//引入assert 测试工具
#include <iostream>
#include <memory>
#include <stdexcept>

int main(){
    Team blueTeam(Position{1000, 4000, 0}, 100);//创建蓝方队伍
    // 直接把三台机器人的所有权交给蓝队，后面通过队内引用检查状态。
    blueTeam.addRobot(std::make_unique<Robot>(Position{1, 2}, 100, 50));
    blueTeam.addRobot(std::make_unique<Robot>(Position{3, 4}, 100, 50));
    blueTeam.addRobot(std::make_unique<Robot>(Position{5, 6}, 100, 50));
    assert(blueTeam.getRobotCount() == 3);//检查数量对不对
    Robot& secondRobot = blueTeam.getRobot(1);//获取team里第二台的引用
    secondRobot.takeDamage(20);
    assert(secondRobot.getHp() == 80);//检查受到伤害有没有成功扣除血量
    //检查team中的其它两个robot有没有受到影响
    assert(blueTeam.getRobot(0).getHp() == 100);
    assert(blueTeam.getRobot(2).getHp() == 100);
    bool exceptionCaught = false;//测试捕获异常
    try{
        blueTeam.getRobot(blueTeam.getRobotCount());//使用robot总数作为索引去检测访问不存在得情况
    }
    catch (const std::out_of_range&){
        exceptionCaught = true;//捕获越界异常
    }
    assert(exceptionCaught);
    const Team& readOnlyTeam = blueTeam;//只读team的引用
    assert(readOnlyTeam.getRobot(1).getHp() == 80);


    std::cout<< "All Team test passed!" << std::endl;
    return 0;

}