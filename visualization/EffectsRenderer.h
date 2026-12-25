#ifndef RM_VIS_EFFECTS_H
#define RM_VIS_EFFECTS_H
#include "Geometry.h"
namespace rm {
// 浮点值只让血条平滑过渡。数字标签只切换到核心实际报告的生命值和弹药。
struct Frame {
    std::array<OBB,units> box{};
    std::array<int,units> hpLabel{},ammoLabel{};
    std::array<int,2> baseLabel{};
    std::array<float,units> hp{},flash{},repair{};
    std::array<float,2> baseHp{},impact{};
    float shot = -1;
};
class EffectsRenderer {
    float elapsed=0, moveTime=0, supplyTime=0, attackTime=0;
    int steps=0;
public:
    void start(const Match& m);
    bool done() const;
    void tick(float dt);
    Frame sample(const Match& m) const;
    void draw(const Match& m,const Frame& f) const;
};
}
#endif
