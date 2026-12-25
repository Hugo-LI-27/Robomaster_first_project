#include "Field.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace rm {
namespace {
// 当前 setupBattlefield 使用从地面起的独立矩形。网格只寻找内部点，
// 再按 1 mm 查询到真实边缘，绝不把网格步长当作地形精度。
enum class Patch { Empty, Wall, Blue, Red, UpX, DownX, UpY, DownY, High, Tunnel };
constexpr int probeHeight = 10000;
Patch classify(const Map& m, Position p) {
    if (m.isObstacle(p)) return Patch::Wall;
    if (m.isSupplyZone(p, TeamColor::Blue)) return Patch::Blue;
    if (m.isSupplyZone(p, TeamColor::Red)) return Patch::Red;
    const Terrain& t = m.getTerrain();
    const auto a = t.getOrientationAt(p);
    if (a.pitch != 0) return a.pitch > 0 ? Patch::UpX : Patch::DownX;
    if (a.roll != 0) return a.roll > 0 ? Patch::UpY : Patch::DownY;
    p.z = t.getSurfaceHeight(p);
    if (!t.canStandAt(p, probeHeight)) return Patch::Tunnel;
    return p.z ? Patch::High : Patch::Empty;
}
}

Field::Field(const Map& m) : length(m.getLengthX()*mm), width(m.getWidthY()*mm) {
    const Terrain& t = m.getTerrain();
    constexpr int stride = 100;
    std::vector<AABB> seen;
    for (int y=0; y<=m.getWidthY(); y+=stride) {
        for (int x=0; x<=m.getLengthX(); x+=stride) {
            if (std::any_of(seen.begin(), seen.end(), [&](AABB b) {
                return x>=b.minX && x<=b.maxX && y>=b.minY && y<=b.maxY;
            })) continue;
            const Patch k = classify(m, {x,y,0});
            if (k == Patch::Empty) continue;
            int l=x, r=x, b=y, u=y;
            while (l>0 && classify(m,{l-1,y,0}) == k) --l;
            while (r<m.getLengthX() && classify(m,{r+1,y,0}) == k) ++r;
            while (b>0 && classify(m,{x,b-1,0}) == k) --b;
            while (u<m.getWidthY() && classify(m,{x,u+1,0}) == k) ++u;
            seen.push_back({l,r,b,u,0,0});
            if (k==Patch::Wall || k==Patch::Blue || k==Patch::Red) {
                const TeamColor team = k==Patch::Blue ? TeamColor::Blue : TeamColor::Red;
                int h = 0;
                while (h<probeHeight && (k==Patch::Wall ? m.isObstacle(Position{x,y,h}) :
                                            m.isSupplyZone({x,y,h},team))) ++h;
                // 障碍和补给区上界不包含在内，TerrainRegion 则包含两端。
                AABB bounds{l,r+1,b,u+1,0,h};
                if (k==Patch::Wall) walls.push_back(bounds);
                else zones.push_back({bounds,team});
                continue;
            }
            auto at = [&](int px,int py) {
                return metres({px,py,t.getSurfaceHeight({px,py,0})});
            };
            int h = 0;
            if (k == Patch::Tunnel) {
                const Position floor{x,y,t.getSurfaceHeight({x,y,0})};
                while (h<probeHeight && t.canStandAt(floor,h+1)) ++h;
                h += floor.z;
            }
            TerrainType kind = k==Patch::High ? TerrainType::Highland :
                               k==Patch::Tunnel ? TerrainType::Tunnel : TerrainType::Ramp;
            decks.push_back({kind,at(l,b),at(r,b),at(r,u),at(l,u),h*mm});
        }
    }
    // 不支持的布局应显式报错，避免用缺少物体的画面误导操作者。
    if (walls.size()!=4 || zones.size()!=2 || decks.size()!=5)
        throw std::runtime_error("Unexpected setupBattlefield layout. Check Map and Terrain read-only views.");
}

std::optional<Position> Field::pickFloor(Ray ray, const Map& map) const {
    RayCollision best{};
    auto test = [&](Vector3 a,Vector3 b,Vector3 c,Vector3 d) {
        auto hit = GetRayCollisionQuad(ray,world(a),world(b),world(c),world(d));
        if (hit.hit && (!best.hit || hit.distance < best.distance)) best = hit;
    };
    // 反投影在边缘可能有亚毫米浮点误差。只扩大求交平面，随后按毫米复核逻辑边界。
    test({-mm,-mm,0}, {length+mm,-mm,0}, {length+mm,width+mm,0}, {-mm,width+mm,0});
    for (const Deck& d : decks) test(d.a,d.b,d.c,d.d);
    if (!best.hit) return {};
    const Vector3 v = local(best.point);
    Position p{int(std::lround(v.x/mm)),int(std::lround(v.y/mm)),0};
    if (!map.isInside(p)) return {};
    p.z = map.getTerrain().getSurfaceHeight(p);
    return p;
}

int pickUnit(Ray ray, const Match& m) {
    int picked = -1;
    float nearest = 1e6f;
    for (int i=0; i<units; ++i) {
        const OBB b = m.robot(i).getCollisionOBB();
        // 射线投影到核心局部轴，不把旋转车体扩展成更大的拾取框。
        auto project = [&](Vector3 v) {
            return Vector3{Vector3DotProduct(v,axis(b.axes[0])),Vector3DotProduct(v,axis(b.axes[1])),
                           Vector3DotProduct(v,axis(b.axes[2]))};
        };
        const Vector3 h{float(b.halfExtents[0])*mm,float(b.halfExtents[1])*mm,float(b.halfExtents[2])*mm};
        const auto hit = GetRayCollisionBox({project(local(ray.position)-center(b)),project(local(ray.direction))},
                                            {h*(-1.f),h});
        if (hit.hit && hit.distance < nearest) { nearest = hit.distance; picked = i; }
    }
    return picked;
}

int pickBase(Ray ray, const Match& m) {
    for (int i : {0,1}) {
        const auto p = point(m.base(i).getPosition());
        // 基地只有逻辑点，拾取范围仅对应界面信标，不参与战斗。
        if (GetRayCollisionBox(ray,{p-Vector3{.38f,0,.38f},p+Vector3{.38f,.95f,.38f}}).hit) return i;
    }
    return -1;
}
}
