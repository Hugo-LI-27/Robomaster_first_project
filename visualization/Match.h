#ifndef RM_VIS_MATCH_H
#define RM_VIS_MATCH_H

#include "Battle.h"
#include <array>
#include <optional>
#include <sstream>
#include <vector>

namespace rm {
// 下标 0..2 对应蓝队，3..5 对应红队。这里的编号只用于界面。
constexpr int perSide = 3;
constexpr int units = 2 * perSide;
inline int side(int id) { return id / perSide; }
std::string tag(int id);
enum class Action { None, Move, Attack, BaseStrike, Supply, Skip };
enum class Phase { Blue, Red, Replay, Finished };

struct Choice {
    Action action = Action::None;
    int enemy = -1;
    std::optional<Position> ground;
    bool complete() const;
};

// 回放不持有可写的 Robot 指针。所有中间点都来自核心公开的采样函数。
struct Pose {
    Position p;
    RobotOrientation angle;
};
struct Playback {
    std::vector<Pose> points;
    int hpBefore = 0;
    int hpAfterSupply = 0;
    int ammoBefore = 0;
    bool supplied = false;
    bool hit = false;
    bool missed = false;
    bool verified = true;
};
struct Round {
    int number = 0;
    std::array<Playback, units> tracks{};
    std::array<int, 2> baseBefore{};
    std::vector<std::string> events;
};

// 比赛对象拥有地图、队伍和记录缓冲区，后声明的 Battle 先析构。
class Match {
public:
    explicit Match(std::ostream& output);
    Match(const Match&) = delete;
    Match& operator=(const Match&) = delete;

    const Robot& robot(int id) const;
    const Base& base(int team) const;
    const Map& map() const { return field; }
    int round() const { return battle.getRoundNumber(); }
    int limit() const { return maxRounds; }
    std::string result() const { return battle.getBattleResult(); }
    Phase phase() const { return stage; }
    bool planning() const { return stage == Phase::Blue || stage == Phase::Red; }
    int active() const { return stage == Phase::Red ? 1 : 0; }
    bool ready(int id) const;
    int firstReady() const;
    int remaining() const;
    const Choice& order(int id) const { return orders.at(id); }
    const Round& last() const { return report; }
    bool recording() const { return output.good(); }

    bool submit(int id, const Choice& choice, std::string& feedback);
    void endSide();
    void finishReplay();
    // 窗口在核心尚未判出结果时关闭：向同一记录流追加一次取消标记。
    void cancel();

private:
    static constexpr int maxRounds = 40;
    Map field{12000, 8000};
    Team blue{{1000, 4000, 0}, 100};
    Team red{{11000, 4000, 0}, 100};
    std::ostream& output;
    std::ostringstream buffer;
    Battle battle;
    Phase stage = Phase::Blue;
    std::array<Choice, units> orders{};
    Round report;
    Robot& actor(int id);
    std::string flush();
    void resolve();
    void readEvents(const std::string& text);
    std::string robotLabel(int id) const;
    void note(int id, const std::string& event);
    bool cancelled = false;
};
}
#endif
