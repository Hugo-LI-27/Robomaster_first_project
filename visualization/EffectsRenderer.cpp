#include "EffectsRenderer.h"
#include <algorithm>
#include <cmath>
namespace rm {
namespace {
float blend(float t) {
    t=std::clamp(t,0.f,1.f);
    return t*t*(3-2*t);
}
void pulse(Vector3 p,float r,Color col,float progress) {
    const float a=std::clamp(1-progress,0.f,1.f);
    for(int j=0;j<32;++j) {
        auto v=[&](int i){ return p+Vector3{r*std::cos(i*PI/16),r*std::sin(i*PI/16),0}; };
        DrawLine3D(world(v(j)),world(v(j+1)),Fade(col,a));
    }
}
}
void EffectsRenderer::start(const Match& m) {
    elapsed=0; steps=0;
    supplyTime=attackTime=0;
    for (const Playback& t : m.last().tracks) {
        steps=std::max(steps,int(t.points.size())-1);
        if (t.supplied) supplyTime=.55f;
        if (t.hit || t.missed) attackTime=.81f;
    }
    if (m.base(0).isDestroyed() || m.base(1).isDestroyed()) attackTime=1.42f;
    moveTime=steps ? std::clamp(.032f*steps,.22f,1.18f) : 0.f;
}
bool EffectsRenderer::done() const { return elapsed >= moveTime+supplyTime+attackTime+.16f; }
void EffectsRenderer::tick(float dt) { elapsed+=dt; }

Frame EffectsRenderer::sample(const Match& m) const {
    Frame f;
    const bool replay=m.phase()==Phase::Replay;
    const float repairT=elapsed-moveTime;
    const float attackT=repairT-supplyTime;
    const float damage=replay ? blend((attackT-.115f)/.31f) : 1;
    if (replay && attackTime>0 && attackT>=0) f.shot=attackT;
    const float flash=std::max(0.f,1-std::abs(attackT-.18f)*6);
    for(int i=0;i<units;++i) {
        const Robot& r=m.robot(i);
        f.box[i]=r.getCollisionOBB();
        f.hpLabel[i]=r.getHp();
        f.ammoLabel[i]=r.getAmmo();
        f.hp[i]=float(r.getHp());
        if (!replay) continue;
        const Playback& t=m.last().tracks[i];
        if (repairT<0) {
            f.hpLabel[i]=t.hpBefore;
            f.ammoLabel[i]=t.ammoBefore;
        } else if (attackT<.115f) f.hpLabel[i]=t.hpAfterSupply;
        if (elapsed<moveTime && !t.points.empty()) {
            // 所有车辆同步推进，提前停止的车保持最后一个已确认的采样。
            const float step=elapsed/moveTime*steps;
            const int last=int(t.points.size())-1;
            const int a=std::min(int(step),last), b=std::min(a+1,last);
            const Pose& p=t.points[a];
            f.box[i]=r.getCollisionOBBAt(p.p,p.angle);
            if (a!=b) {
                // 仅在相邻已验证采样间平滑平移；不合成新的坡角或越过高度突变。
                const auto& q=t.points[b];
                if (std::abs(q.p.z-p.p.z)<=50) {
                    Vector3 d=(metres(q.p)-metres(p.p))*((step-a)/mm);
                    f.box[i].center.x+=d.x;
                    f.box[i].center.y+=d.y;
                    f.box[i].center.z+=d.z;
                }
            }
        }
        float start=Lerp(float(t.hpBefore),float(t.hpAfterSupply),blend(repairT/.34f));
        f.hp[i]=Lerp(start,float(r.getHp()),damage);
        if (t.supplied && repairT>0) f.repair[i]=std::max(0.f,1.f-repairT/.65f);
        if (r.getHp()<t.hpAfterSupply) f.flash[i]=flash;
    }
    for(int s : {0,1}) {
        int before=m.last().baseBefore[s], after=m.base(s).getHp();
        f.baseLabel[s]=replay && attackT<.115f ? before : after;
        f.baseHp[s]=Lerp(float(before),float(after),damage);
        if (replay && before>after) f.impact[s]=flash;
    }
    return f;
}

void EffectsRenderer::draw(const Match& m,const Frame& f) const {
    if (m.phase()!=Phase::Replay) return;
    for(int i=0;i<units;++i) {
        const Vector3 p=center(f.box[i]);
        if (f.repair[i]>0) {
            float a=1-f.repair[i];
            for(int j=0;j<3;j++) pulse(p+Z*(a*.76f-.31f+j*.075f),.39f,Color{83,255,177,255},a);
        }
        if (f.shot<0 || !m.last().tracks[i].hit) continue;
        const Choice& c=m.order(i);
        const bool base=c.action==Action::BaseStrike;
        const int s=1-side(i);
        const Vector3 q=base ? metres(m.base(s).getPosition())+Z*.52f : center(f.box[c.enemy]);
        if (f.shot<.22f) {
            const Vector3 a=p+Z*.09f;
            DrawCylinderEx(world(a),world(q),.023f,.011f,8,Fade(teamColor(side(i)),.72f));
            DrawLine3D(world(a+Z*.021f),world(q+Z*.021f),pearl);
        }
        const bool destroyed=base && m.base(s).isDestroyed();
        float t=(f.shot-.095f)/(destroyed?1.15f:.45f);
        if (t<=0 || t>=1) continue;
        // 粒子只表示命中和摧毁，不推算弹道、伤害或击中部位。
        for(int j=0;j<(destroyed?44:15);++j) {
            float a=j*2.4f, spread=destroyed?1.35f:.7f;
            Vector3 dir{std::cos(a),std::sin(a),.35f+.19f*float(j%8)};
            Vector3 e=q+dir*(spread*t)-Z*(t*t*spread);
            DrawLine3D(world(e),world(e-dir*.127f),Fade(j%2?gold:pearl,1-t));
        }
        if(destroyed) pulse(q-Z*.48f,t*1.36f,gold,t);
        DrawSphere(world(q),(.18f+.27f*t)*(destroyed?1.8f:1),Fade(gold,.6f*(1-t)));
    }
}
}
