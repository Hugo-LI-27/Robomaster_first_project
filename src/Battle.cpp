#include "Battle.h"
#include <string>
#include <cmath>
#include "AABB.h"
#include "OBB.h"
#include "MovementStep.h"
#include <stdexcept>


Battle::Battle(Team&blue, Team& red, Map& map, int maxRounds)//用初始化列表先将战斗状态初始化
    :blueTeam(blue),
    redTeam(red),
    battlefield(map),
    roundNumber(1),
    roundLimit(maxRounds),
    battleResult(BattleResult::Inprogress){
        if(roundLimit <=0){//回合上限必须为正数
            throw std::invalid_argument("Invalid Round limit!");
        }
    }
    //实现提交移动函数
    bool Battle::submitMove(Robot& robot, const Position& targetPosition, std::string& message){
        if(isBattleOver()){//检查战斗结束了吗
            message ="The battle is over!";
            return false;
        }
        if(robot.getHp() <= 0){//检查robot是否存活
            message = "The robot has died!";
            return false;
        }
        bool robotInBattle = false;
        for(std::size_t i = 0; i < blueTeam.getRobotCount(); i++){//检查robot是不是属于蓝队
            if(&blueTeam.getRobot(i) == &robot){
                robotInBattle = true;
                break;
            }
        }
        for(std::size_t i = 0; i < redTeam.getRobotCount(); i++){//检查robot是不是属于红队
            if(&redTeam.getRobot(i) == &robot){
                robotInBattle = true;
                break;
            }
        }
        if(!robotInBattle){
            message = " The robot doesn't belong to this battle!";
            return false;
        }
        if(robot.getActionState() != ActionState::Ready){//检查robot是不是已经行动了
            message = "The robot has already acted!";
            return false;
        }
        for(const MoveOrder& order: waitingMoves){//检查robot有没有提交过移动指令
            if(order.robot == &robot){
                message = " The robot has already submitted a move order!";
                return false;
            }
        }
        Position checkPosition{//检查目标点在不在地图内
            targetPosition.x,
            targetPosition.y,
            0
        };
        if(!battlefield.isInside(checkPosition)){
            message = "The target position is outside the map!";
            return false;
        }
        Position currentPosition = robot.getPosition();
        long long dx = static_cast<long long>(targetPosition.x) - currentPosition.x;//计算移动距离
        long long dy = static_cast<long long>(targetPosition.y) - currentPosition.y;
        if(dx == 0 && dy == 0){
            message = "The robot is already at this position!";
            return false;
        }
        long long maxMoveDistance = static_cast<long long>(robot.getMoveRange()) * 1000;//检查最大移动距离
        if(dx * dx + dy * dy > maxMoveDistance * maxMoveDistance){
            message = "The target position is too far!";
            return false;
        }
        if(!robot.markActed()){
            message = "Robot is dead or has already acted!";
            return false;
        }
        waitingMoves.push_back({&robot, targetPosition});
        recordEvent(getRobotLabel(robot) + " Move to (" + std::to_string(targetPosition.x) + ", " + std::to_string(targetPosition.y) + ")");//记录机器人提交的移动目标
        message = "Move order submitted successfully!";
        return true;
    }
    //实现提交攻击函数
    bool Battle::submitAttack(Robot& attacker, Robot& target, std::string& message){
        if(isBattleOver()){//检查战斗结束了吗
            message ="The battle is over!";
            return false;
        }
        if(&attacker == &target){//不能自己打自己
            message = "You can't attack yourself!";
            return false;
        }
        if(attacker.getHp() <= 0){//看attacker 是否还活着
            message ="The instructed robot has died!";
            return false;
        }
        if(target.getHp() <= 0){//看target是否还活着
            message = "The target has died!";
            return false;
        }
        const  int damage = attacker.getAttackDamage();
        if(damage <= 0){//伤害要合法
            message ="The damage must be positive integer!";
            return false;
        }
        //判断attacker和target分别属于哪支队伍
        bool attackerInBlue = false;
        bool attackerInRed = false;
        bool targetInBlue = false;
        bool targetInRed = false;
        for(std::size_t i = 0; i < blueTeam.getRobotCount(); i++){//遍历蓝队
            if(&blueTeam.getRobot(i) == &attacker){
                attackerInBlue = true;
            }
            if(&blueTeam.getRobot(i) == &target){
                targetInBlue = true;
            }
        }
        for(std::size_t i = 0; i < redTeam.getRobotCount(); i++){
            if(&redTeam.getRobot(i) == &attacker){
                attackerInRed =true;
            }
            if(&redTeam.getRobot(i) == &target){
                targetInRed = true;
            }
        }
        if(!((attackerInBlue && targetInRed) || (attackerInRed && targetInBlue))){//检查攻击双方是否属于不同队伍
            message = "Attacker and target must belong to the opposing team!";
            return false;
        }
        for(const MoveOrder& order: waitingMoves){
            if(order.robot == &attacker){
                message = "The robot has already submitted a move order!";
                return false;
            }
        }
        if(!attacker.markActed()){//标记robot已经行动
            message = "Robot is dead or has already acted!";
            return false;
        }
        if(!attacker.consumeAmmo(1)){//消耗弹药
            attacker.resetActionState();//如果弹药不足的话就恢复robot的运动状态
            message = "Not enough ammo!";
            return false;
        }
        waitingAttacks.push_back({&attacker, &target, damage});//保存攻击指令
        recordEvent(getRobotLabel(attacker) + " Attack " + getRobotLabel(target));//记录攻击者及攻击目标
        message = "Attack order submitted successfully!";
        return true;
    }
    //实现提交补给
    bool Battle::submitSupply(Robot& robot, std::string& message){
    if(isBattleOver()){//检查比赛是否结束
        message = "The battle is over!";
        return false;
    }
    if(robot.getHp() <= 0){//阵亡机器人不能补给
        message = "The robot has died!";
        return false;
    }
    bool robotInBlue = false;
    bool robotInRed = false;
    //检查robot属于哪队
    for(std::size_t i = 0; i < blueTeam.getRobotCount(); i++){
        if(&blueTeam.getRobot(i) == &robot){
            robotInBlue = true;
            break;
        }
    }
    for(std::size_t i = 0; i < redTeam.getRobotCount(); i++){
        if(&redTeam.getRobot(i) == &robot){
            robotInRed = true;
            break;
        }
    }
    if(!robotInBlue && !robotInRed){//不允许其他机器人参与补给
        message = "The robot doesn't belong to this battle!";
        return false;
    }
    TeamColor owner = robotInBlue ? TeamColor::Blue : TeamColor::Red; //根据所属队伍确定补给区归属
    if(!battlefield.isSupplyZone(robot.getPosition(), owner)){
        message = "The robot is not in its own supply zone!";
        return false;
    }
    if(robot.getHp() == robot.getMaxHp() && robot.getAmmo() == robot.getMaxAmmo()){//满状态不用执行补给
        message = "HP and ammo are already full!";
        return false;
    }
    if(!robot.markActed()){//补给消耗一次行动机会
        message = "Robot is dead or has already acted!";
        return false;
    }
    waitingSupplies.push_back({&robot, owner});//保存补给指令
    recordEvent(getRobotLabel(robot) + " Supply");//记录补给行动
    message = "Supply order submitted successfully!";
    return true;
    }
    //实现处理对于基地攻击的指令
    bool Battle::submitBaseAttack(Robot& attacker, std::string& message){
        if(isBattleOver()){
            message = "The battle is over!";
            return false;
        }
        if(attacker.getHp() <= 0){
            message = "The attacker has died!";
            return false;
        }
        Base* target = nullptr;//暂时没有确定目标基地
        for(std::size_t i = 0; i < blueTeam.getRobotCount(); i++){
            if(&blueTeam.getRobot(i) == &attacker){//蓝队打红队基地
                target = &redTeam.getBase();
                break;
            }
        }
        for(std::size_t i = 0; i < redTeam.getRobotCount(); i++){
            if(&redTeam.getRobot(i) == &attacker){//红队打蓝队基地
                target = &blueTeam.getBase();
                break;
            }
        }
        if(target == nullptr){//不能乱攻击
            message = "The Robot doesn't belong to this battle!";
            return false;
        }
        if(target -> isDestroyed()){
            message = "The base has been destroyed!";
            return false;
        }
        const int damage = attacker.getAttackDamage();//获取机型伤害
        if(damage <= 0){
            message = "Invalid attack damage!";
            return false;

        }
        if(!attacker.markActed()){
            message = "Robot is dead or has already acted!";
            return false;
        }
        if(!attacker.consumeAmmo(1)){
            attacker.resetActionState();//弹药不足时恢复运动状态
            message = "Not enough ammo!";
            return false;
        }
        waitingBaseAttacks.push_back({&attacker, target , damage});
        recordEvent(getRobotLabel(attacker) + " Attack enemy base");//记录攻击敌方基地的行动
        message = "Base attack order submitted successfully!";
        return true;

    }
    //实现处理攻击指令,结算本回合的攻击
    void Battle::resolveRound(){
        if(isBattleOver()){//判断战斗有没有结束
            return;
        }
        std::vector<MoveSimulationState> simulationStates;//创建临时vector保存机器人的模拟状态
        for(std::size_t i = 0;i < blueTeam.getRobotCount(); i++){//遍历蓝队收集所有robot
            Robot& robot = blueTeam.getRobot(i);
            MoveSimulationState state;//创建临时模拟状态
            state.robot = &robot;
            state.currentPosition = robot.getPosition();//模拟位置
            state.targetPosition = state.currentPosition;//默认目标位置为当前位置
            state.nextPosition = state.currentPosition;//初始化下一步预测位置
            state.currentOrientation = robot.getOrientation();
            state.nextOrientation = state.currentOrientation;//保存初始姿态
            state.hasMoveOrder = false;//默认没有移动指令
            state.stopped = false;//默认不因碰撞而停止
            state.finished = true;//暂时没有移动任务视为已完成移动
            simulationStates.push_back(state);
        }
        for(std::size_t i = 0;i < redTeam.getRobotCount(); i++){//遍历红队队收集所有robot
            Robot& robot = redTeam.getRobot(i);
            MoveSimulationState state;//创建临时模拟状态
            state.robot = &robot;
            state.currentPosition = robot.getPosition();//模拟位置
            state.targetPosition = state.currentPosition;//默认目标位置为当前位置
            state.nextPosition = state.currentPosition;//初始化下一步预测位置
            state.currentOrientation = robot.getOrientation();
            state.nextOrientation = state.currentOrientation;//保存初始姿态
            state.hasMoveOrder = false;//默认没有移动指令
            state.stopped = false;//默认不因碰撞而停止
            state.finished = true;//暂时没有移动任务视为已完成移动
            simulationStates.push_back(state);
        }
        for(const MoveOrder& order: waitingMoves){//遍历移动指令
            for(MoveSimulationState& state: simulationStates){//在模拟态中寻找robot
                if(state.robot == order.robot){
                    state.targetPosition = order.targetPosition;//设置移动目标
                    state.hasMoveOrder = true;
                    state.finished = false;
                    break;
                }
            }
        }
        waitingMoves.clear();
        bool hasActiveMovement = true;//判断还有没有robot要移动
        while(hasActiveMovement){
            hasActiveMovement = false;
            for(MoveSimulationState& state: simulationStates){
            state.nextPosition = state.currentPosition;//默认下一步位置保持不变
            state.nextOrientation = state.currentOrientation;
            if(!state.hasMoveOrder || state.stopped || state.finished){//没有移动指令的就不用计算
                continue;
            }
            if(state.currentPosition.x == state.targetPosition.x && state.currentPosition.y == state.targetPosition.y){
                state.finished = true;
                continue;
            } 
            state.nextPosition = getNextMovementPosition(state.currentPosition, state.targetPosition);
            if(state.nextPosition.x == state.targetPosition.x && state.nextPosition.y == state.targetPosition.y){
                state.finished = true;
            }
            state.nextPosition.z = battlefield.getTerrain().getSurfaceHeight(state.nextPosition);//根据xy轴坐标计算对应的地形高度
            state.nextOrientation = battlefield.getTerrain().getOrientationAt(state.nextPosition);//计算下一步姿态
            state.nextOrientation.yaw = state.currentOrientation.yaw;//保持水平朝向
        }
        std::vector<bool> collisionDetected(simulationStates.size(), false);//保存每台robot是否发生碰撞
        for(MoveSimulationState& state: simulationStates){//检查robot下一步预测位置是否可以通行
            if(!state.hasMoveOrder || state.stopped){
                continue;
            }
            bool movedThisStep = state.nextPosition.x != state.currentPosition.x || state.nextPosition.y != state.currentPosition.y || state.nextPosition.z != state.currentPosition.z;//判断本次模拟是不是针对发生了变化
            if(!movedThisStep){
                continue;
            }
            AABB nextBox = state.robot -> getCollisionBoxAt(state.nextPosition);//获取下一步的预测箱
            OBB nextOBB = state.robot -> getCollisionOBBAt(state.nextPosition, state.nextOrientation);
            if(!battlefield.canRobotStandAt(nextOBB, nextBox)){
                state.stopped = true;
                state.nextPosition = state.currentPosition;
                state.nextOrientation = state.currentOrientation;
                state.finished = false;//被阻挡不能标志已经到达目标
                std::cout << state.robot -> getRobotType() << ": Movement blocked by map!" << std::endl;
            }
        }
        bool hasNewstop;//记录本次检测有没有出现新的受阻robot
        do{
            hasNewstop = false;
        
        for(std::size_t i = 0; i < simulationStates.size(); i++){//遍历检查是否发生碰撞
            for(std::size_t j = i + 1; j < simulationStates.size(); j++){
                MoveSimulationState& stateA = simulationStates[i];
                MoveSimulationState& stateB = simulationStates[j];
                bool movingA =stateA.hasMoveOrder && !stateA.stopped && (stateA.nextPosition.x != stateA.currentPosition.x || stateA.nextPosition.y != stateA.currentPosition.y || stateA.nextPosition.z != stateA.currentPosition.z);//判断两台robot是否还需要移动
                bool movingB = stateB.hasMoveOrder && !stateB.stopped && (stateB.nextPosition.x != stateB.currentPosition.x || stateB.nextPosition.y != stateB.currentPosition.y || stateB.nextPosition.z != stateB.currentPosition.z);
                if(!movingA && !movingB){//都不移动就跳过
                    continue;
                }
                OBB boxA = stateA.robot -> getCollisionOBBAt(stateA.nextPosition, stateA.nextOrientation);//获取预测碰撞箱(获取OBB)
                OBB boxB = stateB.robot -> getCollisionOBBAt(stateB.nextPosition, stateB.nextOrientation);
                if(isOBBOverlap(boxA, boxB)){//判断两个碰撞箱是否重叠
                    if(movingA){
                        collisionDetected[i] = true;
                    }
                    if(movingB){
                        collisionDetected[j] = true;
                    }
                    std::cout << "Collision detected between" << stateA.robot -> getRobotType() << " and " << stateB.robot -> getRobotType() << std::endl;
                }
            }
        }
        for(std::size_t i = 0; i < simulationStates.size(); i++){//处理发生碰撞的robot
            if(collisionDetected[i] && !simulationStates[i].stopped){
                simulationStates[i].stopped = true;
                simulationStates[i].nextPosition = simulationStates[i].currentPosition;//两台robot不能相撞，碰撞前停止在当前位置,同时要更新模拟位置和模拟姿态
                simulationStates[i].nextOrientation = simulationStates[i].currentOrientation;
                simulationStates[i].finished = false;//碰撞停止不视为已经到达目标
                hasNewstop = true;
            }
        }
    }while(hasNewstop);//出现新的受阻robot要重新执行一次
        for(const MoveSimulationState& state: simulationStates){//输出robot状态
            std::cout << state.robot -> getRobotType() << "Current X: "<< state.currentPosition.x << "Target X: " << state.targetPosition.x <<"Next X: "<< state.nextPosition.x << "Has Move Oreder: " << (state.hasMoveOrder?"Yes":"No") << std::endl;
        }
        for(std::size_t i = 0; i < simulationStates.size(); i++){//更新没有发生碰撞的robot的模拟位置
            if(!collisionDetected[i] && simulationStates[i].hasMoveOrder && !simulationStates[i].stopped){
                simulationStates[i].currentPosition = simulationStates[i].nextPosition;
                simulationStates[i].currentOrientation = simulationStates[i].nextOrientation;
            }
        }
        for(const MoveSimulationState& state: simulationStates){//检查是否还有robot需要继续移动
            if(state.hasMoveOrder && !state.stopped && !state.finished){
                hasActiveMovement = true;
                break;
            }
        }
        }
        for(MoveSimulationState& state: simulationStates){//所有模拟结束后统一更新robot的真实位置
            if(state.hasMoveOrder){
                state.robot->moveTo(state.currentPosition);//更新真实位置
                state.robot->setOrientation(state.currentOrientation);//真实姿态
                //记录经过地图检测和碰撞结算后的实际位置
                recordEvent(getRobotLabel(*state.robot) + " Moved to (" + std::to_string(state.currentPosition.x) + ", " + std::to_string(state.currentPosition.y) + ", " + std::to_string(state.currentPosition.z) + ")");
            }

        }
        const int supplyHp = 30;
        const int supplyAmmo = 5;
        for(const SupplyOrder& order:waitingSupplies){
            if(order.robot -> getHp() <= 0|| !battlefield.isSupplyZone(order.robot ->getPosition(), order.owner)){//确认robot存活且位于己方补给区
                continue;
            }
            order.robot -> heal(supplyHp);
            order.robot -> restoreAmmo(supplyAmmo);
            std::cout << order.robot -> getRobotType() << ": supply completed!" << std::endl;
            recordEvent(getRobotLabel(*order.robot)+ " Supplied, HP: " + std::to_string(order.robot->getHp()) + ", Ammo: " + std::to_string(order.robot->getAmmo()));//记录补给完成后的生命值及弹药数量
        }
        waitingSupplies.clear();
        for(const AttackOrder& order: waitingAttacks){
            if(!order.attacker -> isTargetInRange(*order.target)){//判断在不在射程内
                std::cout << "Target is out of the attack range!" << std::endl;
                recordEvent(getRobotLabel(*order.attacker) + " Missed " + getRobotLabel(*order.target));//记录攻击因超出射程而落空
                continue;//打不到直接跳过结算
            }
            order.target -> takeDamage(order.damage);//能打到目标就扣除对应生命值
            recordEvent(getRobotLabel(*order.attacker) + " Hit " + getRobotLabel(*order.target));//记录

        }
        
        waitingAttacks.clear();//清空本回合的攻击指令
        for(const BaseAttackOrder& order: waitingBaseAttacks){//统一结算对基地的攻击
            if(!order.attacker-> isPositionInRange(order.target -> getPosition())){
                std::cout << "Base out of attackrange!" << std::endl;
                recordEvent(getRobotLabel(*order.attacker)+ " Missed enemy base");//记录攻击基地落空
                continue;//没打到的话不返回弹药
            }
            order.target->takeDamage(order.damage);//扣除基地生命
            recordEvent(getRobotLabel(*order.attacker) + " Hit enemy base");//记录命中
        }
        waitingBaseAttacks.clear();
        battleResult = determineBattleResult();//完成所有结算后统一判断对战结果
        recordState("Round End");//保存结算完后的完整状态
        if(isBattleOver()){
            return;
        }
        for(std::size_t i=0; i < blueTeam.getRobotCount(); i++){//遍历蓝队获取存活robot并重置行动状态
            blueTeam.getRobot(i);
            if(blueTeam.getRobot(i).getHp() > 0){
                blueTeam.getRobot(i).resetActionState();
            }
        }
        for(std::size_t i=0; i < redTeam.getRobotCount(); i++){//遍历红队获取存活robot并重置行动状态
            redTeam.getRobot(i);
            if(redTeam.getRobot(i).getHp() > 0){
                redTeam.getRobot(i).resetActionState();
            }
        }
        roundNumber++;
        
    }
    //实现获取当前回合数
    int Battle::getRoundNumber() const{
        return roundNumber;
    }
    //实现判断战斗是否结束
    bool Battle::isBattleOver() const{
        return battleResult != BattleResult::Inprogress;
    }
    //实现获取战斗结果
    std::string Battle::getBattleResult() const{
        switch(battleResult){//根据保存的枚举结果返回对战最终结果
            case BattleResult::BlueWin: 
            return "Blue Team wins!";
            case BattleResult::RedWin:
            return "Red Team wins!";
            case BattleResult::Draw:
            return "Draw!";
            default:
            return "Battle is still in progress!"; 
        }
    }
    BattleResult Battle::determineBattleResult() const{
        bool blueBaseDestroyed = blueTeam.getBase().isDestroyed();//看哪方基地被摧毁了
        bool redBaseDestroyed = redTeam.getBase().isDestroyed();
        if(blueBaseDestroyed && redBaseDestroyed){
            return BattleResult::Draw;
        }
        if(blueBaseDestroyed){
            return BattleResult::RedWin;
        }
        if(redBaseDestroyed){
        return BattleResult::BlueWin;
    }
    long long blueTotalHp = 0;//统计双方robot总剩余生命值
    long long redTotalHp = 0;
    for(std::size_t i = 0; i < blueTeam.getRobotCount(); i++){
        blueTotalHp += blueTeam.getRobot(i).getHp();
    }
    for(std::size_t i = 0; i < redTeam.getRobotCount(); i++){
        redTotalHp += redTeam.getRobot(i).getHp();
    }
    //robot阵亡的情况
    if(blueTotalHp == 0 && redTotalHp == 0){
        return BattleResult::Draw;
    }
    if(blueTotalHp == 0){
        return BattleResult::RedWin;
    }
    if(redTotalHp == 0){
        return BattleResult::BlueWin;
    }
    if(roundNumber >= roundLimit){//达到回合上限时进行胜负比较
        int blueBaseHp = blueTeam.getBase().getHp();
        int redBaseHp = redTeam.getBase().getHp();
        if(blueBaseHp > redBaseHp){//比较双方基地剩余生命值
            return BattleResult::BlueWin;
        }
        if(redBaseHp > blueBaseHp){
            return BattleResult::RedWin;
        }
        if(blueTotalHp > redTotalHp){//基地生命值相同时，比较机器人robot生命值
            return BattleResult::BlueWin;
        }
        if(redTotalHp > blueTotalHp){
            return BattleResult::RedWin;
        }
        return BattleResult::Draw;
    }
    return BattleResult::Inprogress;//都不满足的话比赛继续
}
//保存输出流地址然后记录比赛初始状态
void Battle::enableRecord(std::ostream& output){
    recordStream = &output;
    output << "\n———— Battle Begin ————" << std::endl;
    output << "Map: " << battlefield.getLengthX() << " x " << battlefield.getWidthY() << " mm" << std::endl;
    output << "Round limit: " << roundLimit << std::endl;
    recordState("Initial State");
}    
//记录指定队伍的基地及所有机器人状态
void Battle::recordTeamState(std::ostream& output, const Team& team, const std::string& teamName) const{
    output << teamName << std::endl;
    const Base& base = team.getBase();
    Position basePosition = base.getPosition();
    output << "Base HP: " << base.getHp() << "/" << base.getMaxHp() << " Position: (" << basePosition.x << ", "<< basePosition.y << ", " << basePosition.z << ")"<< std::endl;
    for(std::size_t i = 0; i < team.getRobotCount(); i++){//遍历并记录所有robot
        const Robot& robot = team.getRobot(i);
        Position position = robot.getPosition();
        RobotOrientation orientation = robot.getOrientation();
        output << "[" << i + 1 << "] " << robot.getRobotType() << " HP: " << robot.getHp() << " Ammo: " << robot.getAmmo()
        << " Position: (" << position.x << ", " << position.y << ", " << position.z << ")" << " Yaw: " << orientation.yaw << " Pitch: " << orientation.pitch << " Roll: " << orientation.roll << std::endl;
    }
}
//记录指定阶段的完整比赛状态
void Battle::recordState(const std::string& stage) const{
    if(recordStream == nullptr){//未开启记录时直接返回
        return;
    }
    *recordStream << "\n" << stage << " | Round: " << roundNumber << std::endl;
    recordTeamState(*recordStream, blueTeam, "Blue Team");
    recordTeamState(*recordStream, redTeam, "Red Team");
    if(isBattleOver()){//比赛结束时保存最终结果
        *recordStream << "Battle Result: " << getBattleResult() << std::endl;
    }
}
//实现获取robot各种信息
std::string Battle::getRobotLabel(const Robot& robot) const{
    for(std::size_t i = 0; i < blueTeam.getRobotCount(); i++){
        if(&blueTeam.getRobot(i) == &robot){//通过地址确认机器人身份
            return "Blue#" + std::to_string(i + 1) + " " + robot.getRobotType();
        }
    }
    for(std::size_t i = 0; i < redTeam.getRobotCount(); i++){
        if(&redTeam.getRobot(i) == &robot){
            return "Red#" + std::to_string(i + 1) + " " + robot.getRobotType();
        }
    }
    return "Unknown Robot";
}
//实现记录
void Battle::recordEvent(const std::string& event) const{
    if(recordStream == nullptr){//未启用比赛记录时直接返回
        return;
    }

    *recordStream << "Round: " << roundNumber << event << std::endl;//记录当前回合及事件
}