// 单独链接图形端的 Match、Field、CameraController、InputController、EffectsRenderer、
// rm_core 和 Raylib。在 tests 的子目录中，避免给无图形依赖的核心测试引入 Raylib。
#include "InputController.h"
#include "MovementStep.h"
#include <array>
#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
using namespace rm;

void check(bool yes, const std::string& what) {
    if (!yes) throw std::runtime_error(what);
}

bool same(Position a, Position b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

// 独立按毫米坐标计算期望值，避免绘制和测试共用同一套换轴公式。
void checkCorners(const OBB& box) {
    const auto pose = frame(center(box), axis(box.axes[0]), axis(box.axes[1]), axis(box.axes[2]));
    for (int mask = 0; mask < 8; ++mask) {
        Vector3D q = box.center;
        float edge[3]{};
        for (int k = 0; k < 3; ++k) {
            const double d = box.halfExtents[k] * ((mask & (1 << k)) ? 1 : -1);
            edge[k] = float(d / 1000);
            q.x += d * box.axes[k].x;
            q.y += d * box.axes[k].y;
            q.z += d * box.axes[k].z;
        }
        const Vector3 expected{float(q.x / 1000), float(q.z / 1000), float(-q.y / 1000)};
        const Vector3 localCorner{edge[0], edge[1], edge[2]};
        check(Vector3Distance(Vector3Transform(localCorner, pose), expected) < .00001f, "model corner");
        check(Vector3Distance(world(fromBox(box, edge[0], edge[1], edge[2])), expected) < .00001f,
              "wireframe corner");
    }
}

void checkField() {
    std::ostringstream log;
    Match m(log);
    const Map& map = m.map();
    const Field f(map);
    const Terrain& terrain = map.getTerrain();
    check(f.walls.size() == 4 && f.zones.size() == 2 && f.decks.size() == 5, "field counts");
    int probes = 0;
    for (int x = 0; x <= 12000; x += 50) {
        for (int y = 0; y <= 8000; y += 50) {
            const Position p{x, y, terrain.getSurfaceHeight({x, y, 0})};
            const Vector3 v{x / 1000.f, p.z / 1000.f, -y / 1000.f};
            check(Vector3Distance(point(p), v) < 1e-5f, "world conversion");
            const auto picked = f.pickFloor({{v.x, 10, v.z}, {0, -1, 0}}, map);
            check(picked && same(*picked, p), "floor pick at " + std::to_string(x) + "," + std::to_string(y));
            const auto inside = [&](const AABB& b) {
                return b.minX <= x && x < b.maxX && b.minY <= y && y < b.maxY;
            };
            bool wall = false;
            for (auto b : f.walls) wall |= inside(b);
            check(wall == map.isObstacle(Position{x, y, 0}), "wall footprint");
            for (const auto& zone : f.zones) {
                check(inside(zone.bounds) == map.isSupplyZone({x, y, 0}, zone.owner), "team zone");
            }
            ++probes;
        }
    }
    check(!f.pickFloor({{12.001f, 2, -4}, {0, -1, 0}}, map), "off-map pick");
    for (auto b : f.walls) {
        check(map.isObstacle(Position{b.maxX - 1, b.maxY - 1, b.maxZ - 1}) &&
              !map.isObstacle(Position{b.minX, b.minY, b.maxZ}), "wall top");
    }
    for (auto z : f.zones) {
        const auto& b = z.bounds;
        check(map.isSupplyZone({b.maxX - 1, b.maxY - 1, b.maxZ - 1}, z.owner) &&
              !map.isSupplyZone({b.minX, b.minY, b.maxZ}, z.owner), "zone top");
    }
    for (const auto& d : f.decks) {
        const int x0 = int(std::lround(d.a.x * 1000)), x1 = int(std::lround(d.b.x * 1000));
        const int y = int(std::lround((d.a.y + d.c.y) * 500));
        for (int x = x0; x <= x1; ++x) {
            const int z = terrain.getSurfaceHeight({x, y, 0});
            const auto interpolated = Lerp(d.a.z, d.b.z, float(x - x0) / (x1 - x0)) * 1000;
            check(std::abs(interpolated - z) < 1.001f, "surface differs by more than 1 mm");
            if (d.kind == TerrainType::Tunnel) {
                const int h = int(std::lround(d.ceiling * 1000));
                check(terrain.canStandAt({x, y, z}, h) && !terrain.canStandAt({x, y, z}, h + 1),
                      "tunnel clearance");
            }
        }
    }
    for (int i = 0; i < units; ++i) {
        const Robot& robot = m.robot(i);
        checkCorners(robot.getCollisionOBB());
        for (int x : {4000, 4500, 4999, 5000, 7000, 7001, 7500, 8000}) {
            Position p{x, 4000, terrain.getSurfaceHeight({x, 4000, 0})};
            auto angle = terrain.getOrientationAt(p);
            checkCorners(robot.getCollisionOBBAt(p, angle));
            angle.yaw = .7853981633974483;
            angle.roll = -.18;
            checkCorners(robot.getCollisionOBBAt(p, angle));
        }
    }
    std::cout << "PASS " << probes << " grid points, deck profiles, 102 OBBs (816 corners)\n";
}

Choice move(int x, int y) { return {Action::Move, -1, Position{x, y, 0}}; }
Choice attack(int id) { return {Action::Attack, id, {}}; }
const Choice baseAttack{Action::BaseStrike, -1, {}};
const Choice skip{Action::Skip, -1, {}};

struct Game {
    std::ostringstream log;
    Match m{log};
    std::string msg;

    void accept(int id, Choice c) {
        const bool ok = m.submit(id, c, msg);
        check(ok && !m.ready(id) && m.order(id).action == c.action, "rejected " + tag(id) + " " + msg);
    }
    void reject(int id, Choice c) {
        const auto text = log.str();
        const int count = m.remaining();
        msg.clear();
        const bool ok = m.submit(id, c, msg);
        check(!ok && !msg.empty() && log.str() == text && m.remaining() == count, "illegal order");
    }
    void red() {
        check(m.phase() == Phase::Blue, "expect blue");
        const int before = m.round();
        m.endSide();
        check(m.phase() == Phase::Red && m.round() == before, "blue ended early");
    }
    void finish() {
        const int n = m.round();
        check(m.phase() == Phase::Red, "expect red");
        m.endSide();
        check(m.phase() == Phase::Replay && m.last().number == n, "replay locked");
        const auto text = log.str();
        m.endSide();
        reject(0, skip);
        check(log.str() == text, "duplicate settlement");
        EffectsRenderer playback;
        playback.start(m);
        const auto begin = playback.sample(m);
        bool moving = false;
        for (const auto& track : m.last().tracks) moving |= track.points.size() > 1;
        for (int i = 0; i < units; ++i) {
            const auto& r = m.robot(i);
            const auto& t = m.last().tracks[i];
            check(t.verified && !t.points.empty() && same(t.points.back().p, r.getPosition()), "track end");
            check(r.getAmmo() >= 0 && r.getHp() >= 0, "negative resource");
            check(begin.hpLabel[i] == (moving ? t.hpBefore : t.hpAfterSupply), "damage before replay");
            check(begin.ammoLabel[i] == (moving ? t.ammoBefore : r.getAmmo()), "premature ammo change");
            if (m.order(i).action != Action::Move) continue;
            for (std::size_t j = 1; j < t.points.size(); ++j) {
                const auto& a = t.points[j];
                auto p = getNextMovementPosition(t.points[j-1].p, *m.order(i).ground);
                p.z = m.map().getTerrain().getSurfaceHeight(p);
                const auto angle = m.map().getTerrain().getOrientationAt(p);
                check(same(p, a.p) && a.angle.pitch == angle.pitch && a.angle.roll == angle.roll &&
                      a.angle.yaw == t.points[j-1].angle.yaw, "replay terrain");
                checkCorners(r.getCollisionOBBAt(a.p, a.angle));
            }
        }
        playback.tick(4.f);
        const auto end = playback.sample(m);
        check(playback.done(), "animation stalled");
        for (int i = 0; i < units; ++i) {
            check(end.hpLabel[i] == m.robot(i).getHp() && end.ammoLabel[i] == m.robot(i).getAmmo(),
                  "end frame resources");
            check(Vector3Distance(center(end.box[i]), center(m.robot(i).getCollisionOBB())) < .00001f,
                  "end frame center");
        }
        for (int s : {0, 1}) check(end.baseLabel[s] == m.base(s).getHp(), "end frame base");
        m.finishReplay();
        check(m.phase() == Phase::Finished ? m.round() == n : m.round() == n + 1, "round advance");
    }
};

void checkController() {
    Game g;
    auto& m = g.m;
    Field f(m.map());
    InputController input;
    input.reset(m);
    Layout ui;
    EffectsRenderer effects;
    input.prepare(m, effects.sample(m), ui);
    auto press = [&](int k) { input.key(m, k); };
    auto click = [&](Vector2 p) { input.click(m, f, ui, p); };
    check(input.labels[1].width > 0, "unit label");
    click(middle(input.labels[1]));
    check(input.selected == 1, "label pick");
    press(KEY_TAB);
    check(input.selected == 2, "tab");
    press(KEY_ENTER);
    check(input.error && m.ready(2), "empty action");
    press(KEY_SPACE);
    check(input.asking && m.active() == 0, "first end warning");
    press(KEY_ESCAPE);
    check(!input.asking && !input.choice.complete(), "cancel");
    press(KEY_L); press(KEY_FIVE); press(KEY_ENTER);
    check(input.logOpen && m.remaining() == 3, "log blocks action");
    click(middle(ui.feed()));
    check(!input.logOpen, "dismiss log");
    press(KEY_ONE);
    const Position p{2371, 5537, 0};
    const auto mouse = ui.logical(GetWorldToScreen(point(p), input.camera.camera()));
    click(mouse);
    check(input.choice.ground && same(*input.choice.ground, {2350, 5550, 0}), "50 mm snapping");
    // Raylib 6.2 的自动化事件 2 和 1 是按下和释放。核实真实按键状态后再验收拾取结果。
    PlayAutomationEvent({0, 2, {KEY_LEFT_SHIFT, 0, 0, 0}});
    check(IsKeyDown(KEY_LEFT_SHIFT), "Shift input unavailable");
    click(mouse);
    PlayAutomationEvent({0, 1, {KEY_LEFT_SHIFT, 0, 0, 0}});
    check(!IsKeyDown(KEY_LEFT_SHIFT) && input.choice.ground && same(*input.choice.ground, p), "unsnapped pick");
    press(KEY_ESCAPE); press(KEY_FIVE); press(KEY_ENTER);
    check(!m.ready(2) && m.order(2).action == Action::Skip, "skip lock");
    click(middle(ui.row(2))); press(KEY_THREE); press(KEY_ENTER);
    check(input.error && m.robot(2).getAmmo() == 24 && m.remaining() == 2, "locked robot");
    std::cout << "PASS label, Tab, empty order, Escape, report, Space, Shift, skip and repeat\n";
}

void checkRejectedOrders() {
    Game g;
    g.reject(-1, skip); g.reject(units, skip); g.reject(3, skip);
    g.reject(0, {}); g.reject(0, attack(-1)); g.reject(0, attack(units));
    g.reject(0, attack(0)); g.reject(0, attack(1));
    g.reject(0, move(-1, 2000)); g.reject(0, move(2000, 2000)); g.reject(0, move(3001, 2000));
    g.reject(0, {Action::Supply, -1, {}}); g.reject(1, {Action::Supply, -1, {}});
    for (int a = 9; a >= 0; --a) {
        g.accept(0, baseAttack); g.reject(0, attack(4));
        g.red(); g.finish();
        check(g.m.last().tracks[0].missed && g.m.robot(0).getAmmo() == a &&
              g.m.base(1).getHp() == 100, "base miss and ammo");
    }
    g.reject(0, baseAttack); g.reject(0, attack(3));
    check(g.m.ready(0) && g.m.robot(0).getAmmo() == 0, "no ammo refund");
    g.accept(0, move(2200, 2000));
    std::cout << "PASS invalid team, targets, move, supply, duplicate, miss, zero ammo\n";
}

void checkCollisionsAndKnockout() {
    Game g;
    const Robot& a = g.m.robot(1);
    const Robot& b = g.m.robot(4);
    g.accept(1, move(4000, 4000)); g.red(); g.accept(4, move(8000, 4000));
    check(a.getPosition().x == 2000 && b.getPosition().x == 10000, "move before settlement");
    g.finish();
    g.accept(1, move(6000, 4000)); g.red(); g.accept(4, move(6000, 4000)); g.finish();
    check(same(a.getPosition(), {5650, 4000, 500}) && same(b.getPosition(), {6350, 4000, 500}) &&
          !isOBBOverlap(a.getCollisionOBB(), b.getCollisionOBB()), "opposing movement rollback");
    for (int i = 0; i < 7; ++i) {
        g.accept(1, attack(4)); g.red(); g.accept(4, attack(1));
        check(a.getHp() == 140 - 20*i && b.getHp() == a.getHp(), "damage before both sides finish");
        g.finish();
        check(a.getHp() == 120 - 20*i && b.getHp() == a.getHp(), "simultaneous attack");
    }
    g.reject(1, skip); g.reject(0, attack(4));
    check(g.m.remaining() == 2 && g.m.phase() == Phase::Blue, "dead unit planning");
    // 让哨兵从后方接近已阵亡的步兵，下一采样点应仅被残骸挡住。
    for (const Position p : {Position{2000,5000,0}, Position{2000,4000,0}, Position{3000,4000,0},
                             Position{4000,4000,0}, Position{5000,4000,0}}) {
        g.accept(2, move(p.x, p.y));
        g.red(); g.finish();
    }
    const Robot& sentry = g.m.robot(2);
    check(sentry.getPosition().x < 5000 && sentry.getPosition().x >= 4000, "wreck stops movement");
    auto next = getNextMovementPosition(sentry.getPosition(), {5000, 4000, 0});
    const Terrain& terrain = g.m.map().getTerrain();
    next.z = terrain.getSurfaceHeight(next);
    const OBB proposed = sentry.getCollisionOBBAt(next, terrain.getOrientationAt(next));
    check(g.m.map().canRobotStandAt(proposed, sentry.getCollisionBoxAt(next)) &&
          !isOBBOverlap(sentry.getCollisionOBB(), a.getCollisionOBB()) &&
          isOBBOverlap(proposed, a.getCollisionOBB()), "wreck occupancy");
    std::cout << "PASS opposing OBB collision, seven exchanges, same-round deaths and wreck occupancy\n";
}

void checkSupplyAndRange() {
    Game g;
    auto& m = g.m;
    const auto& blue = m.robot(1);
    const auto& red = m.robot(4);
    // 双方步兵同回合行动。红方由射程外驶入射程，之后退出射程。
    for (int x : {8000, 6000, 4000}) {
        g.accept(1, attack(4)); g.red();
        g.accept(4, move(x, 4000)); g.finish();
        check(m.last().tracks[1].hit == (x == 4000) &&
              m.last().tracks[1].missed == (x != 4000), "range after movement");
    }
    check(red.getHp() == 120 && blue.getAmmo() == 17, "entry damage and ammunition");
    g.accept(1, attack(4)); g.red(); g.accept(4, move(6000, 4000)); g.finish();
    check(m.last().tracks[1].missed && red.getHp() == 120 && blue.getAmmo() == 16, "exit miss");
    g.red(); g.accept(4, move(4000, 4000)); g.finish();
    g.red(); g.accept(4, attack(1)); g.finish();
    check(blue.getHp() == 120, "supply preparation");
    g.accept(0, move(2751, 2000));
    g.accept(1, {Action::Supply, -1, {}});
    g.reject(1, attack(4));
    g.red(); g.accept(4, attack(1));
    check(blue.getHp() == 120 && blue.getAmmo() == 16, "deferred supply");
    g.finish();
    const auto& t = m.last().tracks[1];
    check(t.supplied && t.hpBefore == 120 && t.hpAfterSupply == 140 &&
          blue.getHp() == 120 && blue.getAmmo() == 20, "supply before attack and cap");
    check(m.last().tracks[0].points.size() == 17 && m.robot(0).getPosition().x == 2751,
          "last step below 50 mm");
    std::cout << "PASS move into/out of range, delayed supply, simultaneous hit, sub-step endpoint\n";
}

void checkBothBases() {
    Game g;
    for (int x : {3700, 5500, 7300, 8200}) {
        g.accept(1, move(x, 3550)); g.red(); g.accept(4, move(12000 - x, 4450)); g.finish();
        check(g.m.robot(1).getPosition().x == x && g.m.robot(4).getPosition().x == 12000 - x,
              "independent lanes");
    }
    for (int i = 0; i < 5; ++i) {
        g.accept(1, baseAttack); g.red(); g.accept(4, baseAttack);
        check(g.m.base(0).getHp() == 100 - i*20 && g.m.base(1).getHp() == 100 - i*20, "early base hit");
        g.finish();
        check(g.m.base(0).getHp() == 80 - i*20 && g.m.base(1).getHp() == 80 - i*20, "base HP");
    }
    check(g.m.phase() == Phase::Finished && g.m.result() == "Draw!" && g.m.round() == 9, "double KO");
    const auto finalLog = g.log.str();
    g.reject(0, baseAttack); g.m.endSide(); g.m.finishReplay();
    check(g.log.str() == finalLog && finalLog.find("Battle Result: Draw!") != std::string::npos,
          "end record stable");
    std::cout << "PASS both bases destroyed in round 9, draw, post-game input locked\n";
}

void checkElimination() {
    Game g;
    const std::array<Position, 7> route{{{9100,6000,0},{9100,5000,0},{9100,4000,0},
                                        {8100,4000,0},{7100,4000,0},{6100,4000,0},{5100,4000,0}}};
    for (int n = 1; n <= 19; ++n) {
        const int target = n <= 10 ? 0 : n <= 14 ? 1 : 2;
        g.red();
        g.accept(4, n <= 3 ? move(10000 - 2000*n, 4000) : attack(target));
        if (n <= 7) g.accept(5, move(route[n-1].x, route[n-1].y));
        else g.accept(5, attack(target));
        g.finish();
    }
    check(g.m.phase() == Phase::Finished && g.m.round() == 19 && g.m.result() == "Red Team wins!" &&
          g.m.base(0).getHp() == 100 && g.m.base(1).getHp() == 100, "elimination");
    std::cout << "PASS elimination in round 19, bases intact\n";
}
} // namespace

int main() {
    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(1280, 720, "Independent acceptance");
    if (!IsWindowReady()) return 2;
    int failed = 0;
    for (auto test : {checkField, checkController, checkRejectedOrders, checkCollisionsAndKnockout,
                      checkSupplyAndRange, checkBothBases, checkElimination}) {
        try { test(); }
        catch (const std::exception& error) {
            std::cerr << "FAIL " << error.what() << '\n';
            ++failed;
        }
    }
    CloseWindow();
    return failed;
}
