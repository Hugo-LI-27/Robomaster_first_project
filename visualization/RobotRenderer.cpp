#include "RobotRenderer.h"
#include "assets/Robots.h"
#include <stdexcept>
namespace rm {
RobotRenderer::RobotRenderer(const Match& m,Metal& metal) {
    // 同一份几何也用于 HUD 头像，避免资源与车体版本不一致。
    for (int i=0;i<units;++i) {
        auto shape=buildRobot(m.robot(i),side(i));
        parts[i].upload(shape);
        icons[i]=LoadRenderTexture(304,256);
        if (!IsRenderTextureValid(icons[i])) throw std::runtime_error("HUD portrait unavailable");
        SetTextureFilter(icons[i].texture,TEXTURE_FILTER_BILINEAR);
        Camera3D cam{world({1.6f,-2.5f,1.26f}),{},Y,1.085f,CAMERA_ORTHOGRAPHIC};
        metal.view(cam.position);
        BeginTextureMode(icons[i]);
        ClearBackground(BLANK);
        BeginMode3D(cam);
        metal.draw(parts[i]);
        EndMode3D();
        EndTextureMode();
    }
}
RobotRenderer::~RobotRenderer() {
    for(auto icon:icons) UnloadRenderTexture(icon);
}
void RobotRenderer::portrait(int id,Rectangle area,Color tint) const {
    DrawTexturePro(icons[id].texture,{0,0,304,-256},area,{},0,tint);
}
void RobotRenderer::draw(Metal& metal,const Frame& f) const {
    for(int i=0;i<units;++i) {
        const OBB& b=f.box[i];
        metal.draw(parts[i],frame(center(b),axis(b.axes[0]),axis(b.axes[1]),axis(b.axes[2])),
                   f.hp[i]<=0 ? 1.f : 0.f,f.flash[i]*.82f);
    }
}
void wireBox(const OBB& b,Color c) {
    // 以核心三轴和半尺寸重建八个角，仅在调试时绘制十二条棱。
    for(int i=0;i<8;++i) {
        auto corner=[&](int n) {
            auto h=[&](int k){ return float(b.halfExtents[k])*mm*((n&(1<<k))?1.f:-1.f); };
            return world(fromBox(b,h(0),h(1),h(2)));
        };
        for(int mask : {1,2,4}) if (!(i&mask)) DrawLine3D(corner(i),corner(i|mask),c);
    }
}
void wireBox(const AABB& b,Color c) {
    auto d=sizeOf(b);
    DrawCubeWiresV(world(mid(b)),{d.x,d.z,d.y},c);
}
}
