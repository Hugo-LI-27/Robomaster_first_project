#include <iostream>
#include "Robot.h"
#include "Team.h"
#include "Battle.h"
#include <string>
#include "HeavyRobot.h"
#include "InfantryRobot.h"
#include "SentryRobot.h"
#include "ConsoleUI.h"
#include "BattlefieldSetup.h"
#include <fstream>//用于创建文件输出流

int main(){
	Team blueTeam(Position{1000, 4000, 0}, 100);//创建队伍
	Team redTeam(Position{11000, 4000, 0}, 100);
	//创建蓝队三种robot
	blueTeam.addRobot(std::make_unique<HeavyRobot>(Position{2000, 2000, 0}));
	blueTeam.addRobot(std::make_unique<InfantryRobot>(Position{2000, 4000, 0}));
	blueTeam.addRobot(std::make_unique<SentryRobot>(Position{2000, 6000, 0}));
	//创建红队三种robot
	redTeam.addRobot(std::make_unique<HeavyRobot>(Position{10000,2000, 0}));
	redTeam.addRobot(std::make_unique<InfantryRobot>(Position{10000, 4000, 0}));
	redTeam.addRobot(std::make_unique<SentryRobot>(Position{10000, 6000, 0}));
	Map battlefield(12000,8000);
	if(!setupBattlefield(battlefield)){//检查战场初始化是否成功
    	std::cerr << "Battlefield initialization failed!" << std::endl;
    	return 1;
	}
	//以追加模式打开对局记录文件，保留之前的比赛记录不能把之前的删了
	std::ofstream battleRecord("battle_records.txt", std::ios::app);
	if(!battleRecord){//检查文件是否成功打开
    	std::cerr << "Failed to open battle record file!" << std::endl;
    	return 1;
	}
	Battle battle(blueTeam, redTeam, battlefield);//创建战场
	battle.enableRecord(battleRecord);//开启对局记录
	std::string message;
	std::cout << "Battle Begin!" << std::endl;
	showTeamStatus(blueTeam, "Blue Team");//显示蓝队初始状态
	showTeamStatus(redTeam, "Red Team");//显示红队初始状态
	while(!battle.isBattleOver()){//循环战斗过程
		std::cout << "\nRound " << battle.getRoundNumber() << std::endl;
    	// 收集蓝队和红队的行动指令
    	if(!submitTeamActions(battle, blueTeam, redTeam, "Blue Team") ||
       		!submitTeamActions(battle, redTeam, blueTeam, "Red Team")){
       		 std::cout << "Input ended. Battle cancelled!" << std::endl;
        	return 0;
   		}	
    	battle.resolveRound();//统一结算双方行动
    	//显示结算后的战况
    	showTeamStatus(blueTeam, "Blue Team");
    	showTeamStatus(redTeam, "Red Team");
	}
	std::cout<< "\nBattle Result" <<std::endl;
	std::cout<< battle.getBattleResult() << std::endl;
	
	return 0;
}