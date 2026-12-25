#ifndef RM_VIS_ROBOT_RENDERER_H
#define RM_VIS_ROBOT_RENDERER_H
#include "EffectsRenderer.h"
namespace rm {
// 车体与头像共用一次生成的装配体，姿态由每帧传入的核心 OBB 决定。
class RobotRenderer {
    std::array<Part,units> parts;
    std::array<RenderTexture2D,units> icons{};
public:
    RobotRenderer(const Match& m, Metal& material);
    ~RobotRenderer();
    void draw(Metal& material,const Frame& f) const;
    void portrait(int id, Rectangle area, Color tint) const;
};
void wireBox(const OBB& box,Color color);
void wireBox(const AABB& box,Color color);
}
#endif
