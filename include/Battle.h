#ifndef BATTLE_H
#define BATTLE_H
#include "Team.h"
#include<vector>
#include<iostream>
#include<string>
#include "Map.h"
#include "RobotOrientation.h"
#include <ostream>//用于终端或文件的输出

enum class BattleResult{//枚举比赛结果
    Inprogress,
    BlueWin,
    RedWin,
    Draw
};
class Battle{
    private:
        Team& blueTeam;
        Team& redTeam;
        Map& battlefield;
        int roundNumber;
        int roundLimit;
        BattleResult battleResult;
        BattleResult determineBattleResult() const;//根据当前战况判断比赛结果
        bool battleOver;
        struct AttackOrder{
            Robot* attacker;//用指针保存attacker的地址
            Robot* target;//保存target的地址
            int damage;
        };
        struct BaseAttackOrder{
            Robot* attacker;
            Base* target;
            int damage;
        };
        struct SupplyOrder{
            Robot* robot;
            TeamColor owner;
        };
        struct MoveOrder{
            Robot* robot;//保存需要移动的robot地址
            Position targetPosition;//保存目标位置
        };
        struct MoveSimulationState{
            Robot* robot = nullptr;
            Position currentPosition{};//当前位置
            Position targetPosition{};//目标位置
            Position nextPosition{};//下一时间步的预测位置
            RobotOrientation currentOrientation{}; // 当前模拟姿态
            RobotOrientation nextOrientation{};//下一时间步预测姿态
            bool hasMoveOrder = false;//是否提交了移动
            bool stopped = false;//是否碰撞导致了停止
            bool finished = false;//是否到达目标位置
        };
        std::vector<AttackOrder> waitingAttacks;//保存当前回合发出的所有进攻指令
        std::vector<MoveOrder> waitingMoves;//保存本回合移动指令
        std::vector<BaseAttackOrder> waitingBaseAttacks;//本回合所有基地攻击指令
        std::vector<SupplyOrder> waitingSupplies;
        std::ostream* recordStream = nullptr;//保存对局记录输出流的地址，默认不记录
        void recordState(const std::string& stage) const;//记录当前比赛状态
        void recordTeamState(std::ostream& output, const Team& team, const std::string& teamName) const;//记录指定队伍状态
        std::string getRobotLabel(const Robot& robot) const;//获取robot的各种信息
        void recordEvent(const std::string& event)const;//向记录文件写入行动的内容
        
    public:
        Battle(Team& blue, Team&red, Map& map, int maxRounds = 40);
        bool submitMove(Robot& robot, const Position& targetPosition, std::string& message);//提交robot移动指令
        bool submitAttack(Robot& attacker, Robot& target, std::string& message);//把攻击指令提交到系统内
        bool submitBaseAttack(Robot& attacker, std::string& message);//提交攻击基地指令
        bool submitSupply(Robot& robot, std::string& message);//补给指令
        void resolveRound();//指令提交完成后系统统一结算伤害
        int getRoundNumber() const;//获取回合数
        bool isBattleOver() const;//判断战斗是否结束
        std::string getBattleResult() const;//获取战斗结果
        void enableRecord(std::ostream& output);//开启对局记录
        

};



#endif