#include "Battle.h"
#include "HeavyRobot.h"
#include "Map.h"
#include <cassert>
#include <iostream>
#include <memory>
#include <string>

int main(){

    // 创建蓝队和红队
    Team blueTeam(Position{1000, 4000, 0}, 100);
    Team redTeam(Position{11000, 4000, 0}, 100);
    // 两车相距 900 mm，互在射程内。用两种伤害区分每笔攻击的来源。
    blueTeam.addRobot(std::make_unique<Robot>(Position{1000, 1000, 0}, 100, 50));
    redTeam.addRobot(std::make_unique<HeavyRobot>(Position{1900, 1000, 0}));
    // Battle 持有地图引用，每个对局都先创建自己的地图。
    Map battlefield(12000, 8000);
    Battle battle(blueTeam, redTeam, battlefield);
    // 获取队伍内部机器人的引用
    Robot& blue = blueTeam.getRobot(0);
    Robot& red = redTeam.getRobot(0);
    std::string message;

    //测试双方提交攻击
    assert(battle.submitAttack(blue, red, message));
    assert(battle.submitAttack(red, blue, message));
    // 检查尚未结算时双方HP是否保持不变
    assert(blue.getHp() == 100);
    assert(red.getHp() == 180);
    //测试统一结算
    battle.resolveRound();
    // 检查双方受到的伤害
    assert(blue.getHp() == 60);
    assert(red.getHp() == 160);
    //测试弹药消耗
    assert(blue.getAmmo() == 49);
    assert(red.getAmmo() == 9);
    //测试回合切换 
    assert(blue.getActionState() == ActionState::Ready);
    assert(red.getActionState() == ActionState::Ready);
    assert(battle.getRoundNumber() == 2);
    // 检查战斗是否仍在进行
    assert(battle.isBattleOver() == false);
    // 记录当前生命值和弹药数量
    int redHpBefore = red.getHp();
    int blueAmmoBefore = blue.getAmmo();
    // 蓝队机器人第一次提交攻击
    assert(battle.submitAttack(blue, red, message));
    // 蓝队机器人第二次提交攻击，应该失败
    assert(!battle.submitAttack(blue, red, message));
    // 检查失败原因
    assert(message == "Robot is dead or has already acted!");
    // 检查弹药只消耗了一发
    assert(blue.getAmmo() == blueAmmoBefore - 1);
    // 统一结算本回合攻击
    battle.resolveRound();
    // 基础 Robot 的单次伤害为 20，重复提交不能额外造成伤害。
    assert(red.getHp() == redHpBefore - 20);
    // 检查回合数
    assert(battle.getRoundNumber() == 3);
    // 消耗蓝队机器人剩余的所有弹药
    assert(blue.consumeAmmo(blue.getAmmo()));
    assert(blue.getAmmo() == 0);
    //记录红队当前生命
    int redHpBeforeAmmoTest = red.getHp();
    // 弹药耗尽后不能提交攻击。
    assert(!battle.submitAttack(blue, red, message));
    //检查失败原因
    assert(message == "Not enough ammo!");
    //检查ammo有没有变成负数
    assert(blue.getAmmo() == 0);
    //检查攻击状态恢复了没有
    assert(blue.getActionState() == ActionState::Ready);
    //检查伤害是否真实造成
    battle.resolveRound();
    assert(red.getHp() == redHpBeforeAmmoTest);
    //检查回合数
    assert(battle.getRoundNumber() == 4);
    // 创建新的蓝队和红队
	Team blueTeam2(Position{1000, 4000, 0}, 100);
	Team redTeam2(Position{11000, 4000, 0}, 100);
	// 两队各有两台机器人，保留队内顺序，分别验证首台阵亡和全队阵亡。
	// 基础 Robot 造成 20 点伤害，两台蓝车各有 20 点生命，均可一击阵亡。
	blueTeam2.addRobot(std::make_unique<Robot>(Position{1000, 1000, 0}, 20, 50));
	blueTeam2.addRobot(std::make_unique<Robot>(Position{1000, 1700, 0}, 20, 50));
	redTeam2.addRobot(std::make_unique<Robot>(Position{1700, 1000, 0}, 100, 50));
	redTeam2.addRobot(std::make_unique<Robot>(Position{1700, 1700, 0}, 100, 50));
	Map battlefield2(12000, 8000);
	Battle battle2(blueTeam2, redTeam2, battlefield2);
	// 获取队伍内部机器人的引用
	Robot& blue1 = blueTeam2.getRobot(0);
	Robot& blue2 = blueTeam2.getRobot(1);
	Robot& red1 = redTeam2.getRobot(0);
	Robot& red2 = redTeam2.getRobot(1);
	// 测试红队攻击蓝队第一台机器人
	assert(battle2.submitAttack(red1, blue1, message));
	// 统一结算本回合攻击
	battle2.resolveRound();
	// 检查蓝队第一台机器人是否死亡
	assert(blue1.getHp() == 0);
	// 检查蓝队第二台机器人是否还活着
	assert(blue2.getHp() > 0);
	assert(blue2.getHp() == 20);
	// 检查战斗是否仍然进行
	assert(battle2.isBattleOver() == false);
	// 记录红队第二台机器人的生命值
	int red2HpBefore = red2.getHp();
	// 尝试让已经死亡的机器人发起攻击
	assert(!battle2.submitAttack(blue1, red2, message));
	// 检查攻击失败的原因
	assert(message == "The instructed robot has died!");
	// 检查目标生命值是否保持不变
	assert(red2.getHp() == red2HpBefore);
	// 检查战斗是否仍然进行
	assert(battle2.isBattleOver() == false);
    // 红队第二台机器人攻击蓝队第二台机器人
	assert(battle2.submitAttack(red2, blue2, message));
	// 统一结算本回合攻击
	battle2.resolveRound();
	// 检查蓝队第二台机器人是否死亡
	assert(blue2.getHp() == 0);
	// 检查蓝队是否已经全灭，战斗是否结束
	assert(battle2.isBattleOver() == true);
	// 尝试在战斗结束后继续提交攻击
	assert(!battle2.submitAttack(red1, blue2, message));
	//检查攻击失败的原因
	assert(message == "The battle is over!");
	//检查战斗结束后目标生命值没有变化
	assert(blue2.getHp() == 0);
    // 检查战斗尚未结束的情况
	assert(battle.getBattleResult() == "Battle is still in progress!");
	// 检查红队获胜的情况
	assert(battle2.getBattleResult() == "Red Team wins!");
    //创建新的蓝队和红队
	Team blueTeam3(Position{1000, 4000, 0}, 100);
	Team redTeam3(Position{11000, 4000, 0}, 100);
	// 单独验证蓝队消灭红队后的胜负判定。
	blueTeam3.addRobot(std::make_unique<Robot>(Position{1000, 1000, 0}, 100, 50));
	redTeam3.addRobot(std::make_unique<Robot>(Position{1700, 1000, 0}, 20, 50));
	Map battlefield3(12000, 8000);
	Battle battle3(blueTeam3, redTeam3, battlefield3);
	//获取双方机器人的引用
	Robot& blue3 = blueTeam3.getRobot(0);
	Robot& red3 = redTeam3.getRobot(0);
	//蓝队攻击红队
	assert(battle3.submitAttack(blue3, red3, message));
	//统一结算本回合攻击
	battle3.resolveRound();
	// 检查红队机器人是否死亡
	assert(red3.getHp() == 0);
	// 检查战斗是否结束
	assert(battle3.isBattleOver() == true);
	// 检查蓝队是否获胜
	assert(battle3.getBattleResult() == "Blue Team wins!");
    //创建新的蓝队和红队
	Team blueTeam4(Position{1000, 4000, 0}, 100);
	Team redTeam4(Position{11000, 4000, 0}, 100);
	// 双方同时提交致命攻击，验证统一结算后的平局。
	blueTeam4.addRobot(std::make_unique<Robot>(Position{1000, 1000, 0}, 20, 50));
	redTeam4.addRobot(std::make_unique<Robot>(Position{1700, 1000, 0}, 20, 50));
	Map battlefield4(12000, 8000);
	Battle battle4(blueTeam4, redTeam4, battlefield4);
	// 获取双方机器人的引用
	Robot& blue4 = blueTeam4.getRobot(0);
	Robot& red4 = redTeam4.getRobot(0);
	// 蓝队和红队同时提交攻击
	assert(battle4.submitAttack(blue4, red4, message));
	assert(battle4.submitAttack(red4, blue4, message));
	assert(blue4.getHp() == 20);
	assert(red4.getHp() == 20);
	// 统一结算本回合攻击
	battle4.resolveRound();
	// 检查双方机器人是否全部死亡
	assert(blue4.getHp() == 0);
	assert(red4.getHp() == 0);
	// 检查战斗是否结束
	assert(battle4.isBattleOver() == true);
	// 检查最终结果是否为平局
	assert(battle4.getBattleResult() == "Draw!");
    std::cout << "Battle simultaneous attack test passed!" << std::endl;
    return 0;
}
