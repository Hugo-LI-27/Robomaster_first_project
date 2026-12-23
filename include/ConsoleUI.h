#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

#include "Team.h"
#include <string>
#include "Battle.h"

void showTeamStatus(const Team& team, const std::string& teamName);//显示指定队伍的基地及机器人状态
bool readInteger(const std::string& prompt, int& value);//读取信息
// 为指定队伍的所有存活机器人提交本回合行动
bool submitTeamActions(Battle& battle, Team& ownTeam, Team& enemyTeam, const std::string& teamName);//为指定队伍的所有存活robot提交本回合行动

#endif