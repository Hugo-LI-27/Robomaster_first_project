
#include "Battle.h"
#include "Robot.h"
#include "Team.h"
#include "Map.h"
#include <iostream>
#include <cassert>
#include <memory>
#include <sstream>
#include <string>

int main(){

    // 创建地图
    Map battlefield(12000, 8000);

    // 创建蓝队和红队
    Team blueTeam(Position{1000, 4000, 0}, 100);
    Team redTeam(Position{11000, 4000, 0}, 100);

    // 创建蓝队第一台机器人：有移动指令
    blueTeam.addRobot(
        std::make_unique<Robot>(Position{1000, 1000, 0}, 100, 50)
    );

    // 创建蓝队第二台机器人：没有移动指令
    blueTeam.addRobot(
        std::make_unique<Robot>(Position{4000, 1000, 0}, 100, 10)
    );

    // 创建红队机器人：有移动指令
    redTeam.addRobot(
        std::make_unique<Robot>(Position{7000, 6000, 0}, 100, 50)
    );

    // 创建战斗
    Battle battle(blueTeam, redTeam, battlefield);

    // 获取机器人引用
    Robot& blue = blueTeam.getRobot(0);
    Robot& stationary = blueTeam.getRobot(1);
    Robot& red = redTeam.getRobot(0);

    std::string message;

    // 设置移动目标
    Position blueTarget{2000, 1000, 0};
    Position redTarget{8000, 6000, 0};

    // 蓝队提交移动指令
    assert(battle.submitMove(blue, blueTarget, message));

    // 红队提交移动指令
    assert(battle.submitMove(red, redTarget, message));

    // 检查提交指令后真实位置没有改变
    assert(blue.getPosition().x == 1000);
    assert(red.getPosition().x == 7000);
    assert(stationary.getPosition().x == 4000);

    // 保存模拟过程的输出
    std::ostringstream simulationOutput;

    // 暂时将cout重定向到字符串流
    std::streambuf* oldBuffer = std::cout.rdbuf(
        simulationOutput.rdbuf()
    );

    // 统一结算本回合
    battle.resolveRound();

    // 恢复cout
    std::cout.rdbuf(oldBuffer);

    // 获取模拟输出
    std::string simulationLog = simulationOutput.str();

    // 输出模拟信息，方便检查
    std::cout << simulationLog;

    // 检查第一台机器人下一步预测位置
    assert(
        simulationLog.find(
            "Current X: 1000Target X: 2000Next X: 1050"
        ) != std::string::npos
    );

    // 检查没有移动指令的机器人
    assert(
        simulationLog.find(
            "Current X: 4000Target X: 4000Next X: 4000"
        ) != std::string::npos
    );

    // 检查红队机器人的下一步预测位置
    assert(
        simulationLog.find(
            "Current X: 7000Target X: 8000Next X: 7050"
        ) != std::string::npos
    );

    // 检查模拟完成后真实位置暂时没有改变
    assert(blue.getPosition().x == 2000);
    assert(stationary.getPosition().x == 4000);
    assert(red.getPosition().x == 8000);

    // 检查行动状态是否重置
    assert(blue.getActionState() == ActionState::Ready);
    assert(stationary.getActionState() == ActionState::Ready);
    assert(red.getActionState() == ActionState::Ready);

    // 检查回合数
    assert(battle.getRoundNumber() == 2);

    // 检查战斗是否仍在进行
    assert(!battle.isBattleOver());

    std::cout << "Simulation robot count: 3" << std::endl;
    std::cout << "Battle Movement Prediction test passed!" << std::endl;

    return 0;
}
