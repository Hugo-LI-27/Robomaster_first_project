#ifndef RM_VIS_SCENE_H
#define RM_VIS_SCENE_H
#include "RobotRenderer.h"
namespace rm {
// 缓存静态场地、可独立隐藏的顶盖和双方信标。线框直接读取核心碰撞盒。
class SceneRenderer {
    Part arena,canopy;
    std::array<Part,2> bases;
public:
    explicit SceneRenderer(const Field& field);
    void draw(Metal& metal,const Match& m,const Frame& f,int selected,bool roof,bool showRanges) const;
    void debug(const Match& m,const Field& field) const;
};
}
#endif
