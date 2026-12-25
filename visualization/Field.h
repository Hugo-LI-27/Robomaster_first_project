#ifndef RM_VIS_FIELD_H
#define RM_VIS_FIELD_H
#include "Match.h"
#include <raylib.h>
#include <raymath.h>

namespace rm {
// 几何建模使用项目轴序和米。提交给相机和 GPU 时统一旋转到 Y 向上。
constexpr float mm = .001f;
inline Vector3 metres(Position p) { return {p.x * mm, p.y * mm, p.z * mm}; }
inline Vector3 world(Vector3 v) { return {v.x, v.z, -v.y}; }
inline Vector3 local(Vector3 v) { return {v.x, -v.z, v.y}; }
inline Vector3 axis(Vector3D v) { return {float(v.x), float(v.y), float(v.z)}; }
inline Vector3 center(const OBB& b) { return axis(b.center) * mm; }
inline Vector3 point(Position p) { return world(metres(p)); }
inline Vector3 fromBox(const OBB& b, float x, float y, float z) {
    return center(b) + axis(b.axes[0])*x + axis(b.axes[1])*y + axis(b.axes[2])*z;
}
struct Deck {
    TerrainType kind;
    // 四个顶点按局部左下、右下、右上、左上的顺序保存，供绘制和拾取共用。
    Vector3 a, b, c, d;
    float ceiling;
};
struct Field {
    explicit Field(const Map& map);
    float length, width;
    std::vector<AABB> walls;
    std::vector<SupplyZone> zones;
    std::vector<Deck> decks;
    std::optional<Position> pickFloor(Ray ray, const Map& map) const;
};
int pickUnit(Ray ray, const Match& match);
int pickBase(Ray ray, const Match& match);
}
#endif
