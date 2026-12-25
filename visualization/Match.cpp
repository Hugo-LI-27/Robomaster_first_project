#include "Match.h"
#include "BattlefieldSetup.h"
#include "HeavyRobot.h"
#include "InfantryRobot.h"
#include "SentryRobot.h"
#include "MovementStep.h"
#include <cstdio>
#include <stdexcept>

namespace rm {
std::string tag(int id) {
    return std::string(side(id) ? "R0" : "B0") + std::to_string(id % perSide + 1);
}

bool Choice::complete() const {
    if (action == Action::None) return false;
    if (action == Action::Move) return ground.has_value();
    if (action == Action::Attack) return enemy >= 0 && enemy < units;
    return true;
}

Match::Match(std::ostream& stream) : output(stream), battle(blue, red, field, maxRounds) {
    // 沿用控制台入口的双方初始配置；战场只由公共初始化函数创建一次。
    if (!setupBattlefield(field)) throw std::runtime_error("Battlefield initialization failed");
    for (Team* team : {&blue, &red}) {
        const int x = team == &blue ? 2000 : 10000;
        team->addRobot(std::make_unique<HeavyRobot>(Position{x, 2000, 0}));
        team->addRobot(std::make_unique<InfantryRobot>(Position{x, 4000, 0}));
        team->addRobot(std::make_unique<SentryRobot>(Position{x, 6000, 0}));
    }
    battle.enableRecord(buffer);
    flush();
}

std::string Match::flush() {
    // 每个操作后将核心原文追加到外部流。回放只解析本次 resolveRound 产生的部分。
    const std::string chunk = buffer.str();
    output << chunk << std::flush;
    buffer.str("");
    buffer.clear();
    return chunk;
}

const Robot& Match::robot(int id) const {
    return (side(id) ? red : blue).getRobot(id % perSide);
}
Robot& Match::actor(int id) {
    return (side(id) ? red : blue).getRobot(id % perSide);
}
const Base& Match::base(int team) const { return (team ? red : blue).getBase(); }

bool Match::ready(int id) const {
    return planning() && id >= 0 && id < units && side(id) == active()
        && orders[id].action == Action::None && robot(id).getHp() > 0
        && robot(id).getActionState() == ActionState::Ready;
}
int Match::firstReady() const {
    for (int i = 0; i < units; ++i) if (ready(i)) return i;
    return -1;
}
int Match::remaining() const {
    int count = 0;
    for (int i = 0; i < units; ++i) if (ready(i)) ++count;
    return count;
}

bool Match::submit(int id, const Choice& c, std::string& feedback) {
    if (!ready(id) || !c.complete()) {
        feedback = "请选择可行动的己方单位和有效目标";
        return false;
    }
    Robot& r = actor(id);
    bool accepted = false;
    switch (c.action) {
    case Action::Move: accepted = battle.submitMove(r, *c.ground, feedback); break;
    case Action::Attack: accepted = battle.submitAttack(r, actor(c.enemy), feedback); break;
    case Action::BaseStrike: accepted = battle.submitBaseAttack(r, feedback); break;
    case Action::Supply: accepted = battle.submitSupply(r, feedback); break;
    case Action::Skip:
        // ConsoleUI 的 Skip 不调用 markActed，同样只锁定本轮的界面选择。
        accepted = true;
        break;
    default: break;
    }
    if (!accepted) {
        flush();
        return false;
    }
    orders[id] = c;
    if (c.action == Action::Skip) note(id, "Skipped (voluntary)");
    flush();
    feedback = tag(id) + (c.action == Action::Skip ? "  已跳过" : "  指令已提交，等待统一结算");
    return true;
}

void Match::endSide() {
    if (!planning()) return;
    for (int i = 0; i < units; ++i) if (ready(i)) {
        orders[i].action = Action::Skip;
        note(i, "Skipped (end of side)");
    }
    flush();
    if (stage == Phase::Blue) {
        stage = Phase::Red;
    } else {
        stage = Phase::Replay; // 先关闭提交入口，防止连点重复结算。
        resolve();
    }
}
void Match::finishReplay() {
    if (stage != Phase::Replay) return;
    orders = {};
    stage = battle.isBattleOver() ? Phase::Finished : Phase::Blue;
}

std::string Match::robotLabel(int id) const {
    // 与 Battle::getRobotLabel 的原文格式一致，供记录阅读与解析。
    return std::string(side(id) ? "Red#" : "Blue#") + std::to_string(id % perSide + 1)
         + " " + robot(id).getRobotType();
}

// 核心没有公开的跳过/取消记录入口。这里沿用 Battle::enableRecord 打开的同一流，
// 以核心的 "Round: N<标签> <事件>" 行格式补记仅属于图形界面的行为，不改核心状态。
void Match::note(int id, const std::string& event) {
    buffer << "Round: " << battle.getRoundNumber() << robotLabel(id) << " " << event << std::endl;
}

void Match::cancel() {
    if (cancelled || battle.isBattleOver()) return;
    cancelled = true;
    const char* stageName = stage == Phase::Blue ? "Blue planning" :
                            stage == Phase::Red ? "Red planning" : "Replay";
    // 回放时核心回合号已指向下一回合，这里写正在回放的 report.number。
    const int shownRound = stage == Phase::Replay ? report.number : battle.getRoundNumber();
    buffer << "———— Battle Cancelled | Round: " << shownRound
           << " | Phase: " << stageName << " ————" << std::endl;
    flush();
}

namespace {
bool sameXY(Position a, Position b) { return a.x == b.x && a.y == b.y; }

// 当前 Battle 的每个成功步只能沿 getNextMovementPosition 前进，受阻后永久停止。
// 以原目标调用该函数，截取至已写回的落点。不能把受阻点改成采样目标，否则斜线取整会变。
void collectSamples(Playback& track, const Robot& r, const Terrain& terrain, Position requested) {
    const Pose end{r.getPosition(), r.getOrientation()};
    Pose cursor = track.points.front();
    while (!sameXY(cursor.p, end.p) && !sameXY(cursor.p, requested)) {
        const Position next = getNextMovementPosition(cursor.p, requested);
        if (sameXY(next, cursor.p) || track.points.size() > 4096) break;
        cursor.p = next;
        cursor.p.z = terrain.getSurfaceHeight(cursor.p);
        const double yaw = cursor.angle.yaw;
        cursor.angle = terrain.getOrientationAt(cursor.p);
        cursor.angle.yaw = yaw;
        track.points.push_back(cursor);
    }
    if (!sameXY(cursor.p, end.p) || cursor.p.z != end.p.z ||
        cursor.angle.pitch != end.angle.pitch || cursor.angle.roll != end.angle.roll ||
        cursor.angle.yaw != end.angle.yaw) {
        // 核心若改为绕行或转向，禁止用猜测的直线代替真实运动。
        track.verified = false;
        track.points.assign(1, end);
    } else {
        track.points.back() = end;
    }
}

// Battle 的逐步控制台诊断在图形程序中无需刷新终端，作用域结束即还原。
class QuietSteps {
    std::ostringstream sink;
    std::streambuf* previous = std::cout.rdbuf(sink.rdbuf());
public:
    ~QuietSteps() { std::cout.rdbuf(previous); }
};
}

void Match::resolve() {
    report = {};
    report.number = round();
    for (int i = 0; i < units; ++i) {
        const Robot& r = robot(i);
        Playback& t = report.tracks[i];
        t.points.push_back({r.getPosition(), r.getOrientation()});
        t.hpBefore = t.hpAfterSupply = r.getHp();
        t.ammoBefore = r.getAmmo();
    }
    for (int s : {0, 1}) report.baseBefore[s] = base(s).getHp();
    {
        QuietSteps quiet;
        battle.resolveRound();
    }
    const std::string log = flush();
    for (int i = 0; i < units; ++i) {
        if (orders[i].action != Action::Move) continue;
        const Position target = *orders[i].ground;
        Playback& t = report.tracks[i];
        collectSamples(t, robot(i), field.getTerrain(), target);
        const Position p = robot(i).getPosition();
        std::string state = sameXY(target, p) ? " 到达 " : " 未到目标，停在 ";
        report.events.push_back(tag(i) + state + std::to_string(p.x) + ", " + std::to_string(p.y)
                              + (t.verified ? "" : "  仅显示落点"));
    }
    readEvents(log);
    for (int i = 0; i < units; ++i) {
        const Playback& t = report.tracks[i];
        if (int loss = t.hpAfterSupply - robot(i).getHp(); loss > 0)
            report.events.push_back(tag(i) + "  -" + std::to_string(loss) + " HP" +
                                    (robot(i).getHp() ? "" : "  已阵亡"));
    }
    for (int s : {0, 1}) {
        if (int loss = report.baseBefore[s] - base(s).getHp(); loss > 0)
            report.events.push_back(std::string(s ? "红方" : "蓝方") + "基地  -" + std::to_string(loss)
                                   + " HP" + (base(s).isDestroyed() ? "  已摧毁" : ""));
    }
    if (report.events.empty()) report.events.emplace_back("本回合无状态变化");
}

void Match::readEvents(const std::string& text) {
    // 使用 enableRecord 的真实命中、落空、补给事件。只认本轮完整的来源和目标标签。
    const auto label = [&](int i) {
        return std::string(side(i) ? "Red#" : "Blue#") + std::to_string(i % perSide + 1)
             + " " + robot(i).getRobotType();
    };
    const std::string prefix = "Round: " + std::to_string(report.number);
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        if (line.rfind(prefix, 0) != 0) continue;
        for (int i = 0; i < units; ++i) {
            const Choice& c = orders[i];
            Playback& t = report.tracks[i];
            const auto source = prefix + label(i) + " ";
            if (line.rfind(source, 0) != 0) continue;
            const std::string event = line.substr(source.size());
            if (c.action == Action::Supply) {
                int hp, ammo;
                if (std::sscanf(event.c_str(), "Supplied, HP: %d, Ammo: %d", &hp, &ammo) != 2) continue;
                t.supplied = true;
                t.hpAfterSupply = hp;
                report.events.push_back(tag(i) + " 补给  +" + std::to_string(hp - t.hpBefore)
                                       + " HP  +" + std::to_string(ammo - t.ammoBefore) + " 弹药");
            } else if (c.action == Action::Attack || c.action == Action::BaseStrike) {
                const bool isBase = c.action == Action::BaseStrike;
                const std::string target = isBase ? "enemy base" : label(c.enemy);
                t.hit = event == "Hit " + target;
                t.missed = event == "Missed " + target;
                if (t.hit || t.missed)
                    report.events.push_back(tag(i) + (t.hit ? " 命中 " : " 落空 ") +
                                            (isBase ? "敌方基地" : tag(c.enemy)));
            }
        }
    }
    for (int i = 0; i < units; ++i) {
        const auto a = orders[i].action;
        const Playback& t = report.tracks[i];
        if (((a == Action::Attack || a == Action::BaseStrike) && !t.hit && !t.missed)
            || (a == Action::Supply && !t.supplied))
            report.events.push_back(tag(i) + " 事件未识别，请核对对局记录");
    }
}
}
