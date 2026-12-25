#include "SceneRenderer.h"
#include "assets/Arena.h"
#include <rlgl.h>
#include <algorithm>
#include <cmath>
namespace rm {
SceneRenderer::SceneRenderer(const Field& field) {
    Shape floor,roof;
    buildArena(field,floor,roof);
    arena.upload(floor);
    canopy.upload(roof);
    for(int s : {0,1}) bases[s].upload(buildBase(s));
}
void SceneRenderer::draw(Metal& metal,const Match& m,const Frame& f,int selected,bool roof,bool ranges) const {
    Vector3 shadow[units];
    Vector4 guide{},halo{};
    for (int i=0;i<units;++i) {
        const OBB& b=f.box[i];
        const auto p=fromBox(b,0,0,-float(b.halfExtents[2])*mm);
        shadow[i]={p.x,p.y,float(b.halfExtents[0])*mm*1.23f};
        if (i==selected) {
            halo={p.x,p.y,float(std::max(b.halfExtents[0],b.halfExtents[1]))*mm+.153f,float(side(i))};
            if (ranges && m.ready(i)) guide={p.x,p.y,float(m.robot(i).getMoveRange()),float(m.robot(i).getAttackRange())};
        }
    }
    metal.ground(shadow,guide,halo);
    metal.draw(arena);
    if(roof) metal.draw(canopy);
    for(int s : {0,1}) {
        Vector3 p=metres(m.base(s).getPosition());
        bool near=false;
        for(auto q : shadow) if (std::hypot(q.x-p.x,q.y-p.y)<.69f) near=true;
        // 基地在逻辑上没有体积，车体靠近时把信标收为地标，避免遮车。
        bool down=f.baseHp[s]<=0;
        metal.draw(bases[s],frame(p,X,Y,Z*((near||down)?.06f:1.f)),down?1.f:0.f,f.impact[s]);
    }
}
void SceneRenderer::debug(const Match& m,const Field& field) const {
    // 调试线框始终表示已提交到核心的真实状态，回放插值不替代真实值。
    rlDrawRenderBatchActive();
    rlDisableDepthTest();
    for(auto b:field.walls) wireBox(b,gold);
    for(auto z:field.zones) wireBox(z.bounds,lightColor(z.owner==TeamColor::Red));
    for(int i=0;i<units;++i) {
        auto b=m.robot(i).getCollisionOBB();
        wireBox(m.robot(i).getCollisionBox(),gold);
        wireBox(getAABBFromOBB(b),Color{235,111,218,255});
        wireBox(b,Color{92,255,186,255});
    }
    rlDrawRenderBatchActive();
    rlEnableDepthTest();
}
}
