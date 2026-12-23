#include "ConsoleUI.h"
#include <iostream>
#include <sstream>//用于将输入字符串解析为整数

//实现展示状态
void showTeamStatus(const Team& team, const std::string& teamName){
    std::cout << "\n" << teamName << " Status:" << std::endl;
    std::cout << "Base HP: " << team.getBase().getHp() << "/" << team.getBase().getMaxHp() << std::endl;//显示基地的当前生命值和最大生命值
    for(std::size_t i = 0; i < team.getRobotCount(); i++){
        const Robot& robot = team.getRobot(i);//只读访问机器人
        Position position = robot.getPosition();//获取三维位置
        std::cout << "[" << i + 1 << "] " << robot.getRobotType()
                  << " | HP: " << robot.getHp() << "/" << robot.getMaxHp()
                  << " | Ammo: " << robot.getAmmo() << "/" << robot.getMaxAmmo()
                  << " | Position: (" << position.x << ", "
                  << position.y << ", " << position.z << ")"
                  << " | " << (robot.getHp() > 0 ? "Alive" : "Destroyed") << std::endl;//实现战况显示
    }
}
//实现读取信息
bool readInteger(const std::string& prompt, int& value){
    while(true){
        std::cout << prompt;
        std::string line;//保存用户输入的一整行内容
        if(!std::getline(std::cin, line)){
            return false;//输入流结束，通知调用者退出
        }
        std::istringstream input(line);//将字符串转换为输入流
        int result;
        char extra;
        if((input >> result) && !(input >> extra)){//确保输入的是一个完整的整数
            value = result;//通过引用将合法整数传递给调用者
            return true;
        }
        std::cout << "Invalid input! Please enter an integer." << std::endl;
    }
}
bool submitTeamActions(Battle& battle, Team& ownTeam, Team& enemyTeam, const std::string& teamName){
    // 依次为己方每台机器人选择行动
    for(std::size_t i = 0; i < ownTeam.getRobotCount(); i++){
        Robot& robot = ownTeam.getRobot(i);
        if(robot.getHp() <= 0 ||
           robot.getActionState() != ActionState::Ready){
            continue;//跳过阵亡或已经行动的机器人
        }
        while(true){//指令不合法时允许重新选择
            std::cout << "\n" << teamName << " - " << robot.getRobotType() << std::endl;
            std::cout << "0. Skip" << std::endl;
            std::cout << "1. Move" << std::endl;
            std::cout << "2. Attack robot" << std::endl;
            std::cout << "3. Attack base" << std::endl;
            std::cout << "4. Supply" << std::endl;
            int action;
            if(!readInteger("Select action: ", action)){
                return false;//输入流结束，通知主程序退出
            }
            if(action == 0){
                break;//跳过当前机器人，选择下一台
            }
            std::string message;//保存Battle返回的行动反馈
            bool submitted = false;//记录指令是否提交成功
            switch(action){
                case 1:{
                    int x, y;
                    if(!readInteger("Target X: ", x) || !readInteger("Target Y: ", y)){//读取目标位置的绝对坐标
                        return false;
                    }
                    // z轴高度由地形系统自动计算
                    submitted = battle.submitMove(robot, Position{x, y, 0}, message);
                    break;
                }
                case 2:{
                    // 显示敌方机器人，供玩家选择攻击目标
                    showTeamStatus(enemyTeam, "Enemy Team");
                    int targetIndex;
                    if(!readInteger("Select target: ", targetIndex)){
                        return false;
                    }
                    // 检查编号是否合法，防止vector越界
                    if(targetIndex < 1 ||
                       static_cast<std::size_t>(targetIndex) >
                       enemyTeam.getRobotCount()){
                        std::cout << "Invalid target!" << std::endl;
                        continue;
                    }
                    // 界面编号从1开始，vector索引从0开始
                    Robot& target = enemyTeam.getRobot(targetIndex - 1);
                    submitted = battle.submitAttack(robot, target, message);
                    break;
                }
                case 3:
                    submitted = battle.submitBaseAttack(robot, message);
                    break;
                case 4:
                    submitted = battle.submitSupply(robot, message);
                    break;
                default:
                    std::cout << "Invalid action!" << std::endl;
                    continue;
            }
            std::cout << message << std::endl;//显示提交结果
            if(submitted){
                break;//提交成功，开始选择下一台robot
            }
        }
    }
    return true;//本队所有robot均已完成行动选择
}