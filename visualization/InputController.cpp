#include "InputController.h"
#include <algorithm>
#include <cmath>

namespace rm {
Layout::Layout() {
    float width=float(std::max(GetScreenWidth(),1)),height=float(std::max(GetScreenHeight(),1));
    scale=std::min(width/1280,height/720);
    w=width/scale;
    h=height/scale;
}
bool Layout::field(Vector2 p) const {
    if (p.y<76 || p.y>=h-177 || CheckCollisionPointRec(p,mini())) return false;
    if ((p.x<=195 || p.x>=w-195) && p.y<534) return false;
    return true;
}

void InputController::reset(const Match& m) {
    *this=InputController{};
    next(m);
}
void InputController::next(const Match& m) {
    choice={};
    asking=false;
    hover.reset();
    selected=m.firstReady();
    if (selected<0) selected=m.active()*perSide;
}
void InputController::feedback(std::string text,bool failure) {
    message=std::move(text); messageLife=3.4f; error=failure;
}

void InputController::select(Match& m,int id) {
    asking=false;
    if (side(id)==m.active()) {
        choice={}; selected=id;
        if (!m.ready(id)) feedback("该单位本轮无法再次行动",true);
        else messageLife=0;
    } else if (m.ready(selected)) {
        choice={Action::Attack,id,{}};
        messageLife=0;
    } else feedback("请先选择可行动的己方单位",true);
}
void InputController::choose(Match& m,Action a) {
    if (!m.ready(selected)) { feedback("请先选择可行动的单位",true); return; }
    messageLife=0;
    asking=false;
    if (choice.action!=a) choice={a,-1,{}};
}
void InputController::confirm(Match& m) {
    if (!m.planning()) return;
    asking=false;
    if (!choice.complete()) { feedback("请先选择行动和目标",true); return; }
    std::string text;
    if (m.submit(selected,choice,text)) {
        feedback(text);
        int prev=selected;
        next(m);
        if (!m.remaining()) selected=prev;
    } else {
        if (text=="The target position is too far!") text="目标超出本回合移动距离";
        else if (text=="The robot is already at this position!") text="目标与当前位置相同";
        else if (text=="The robot is not in its own supply zone!") text="需要位于己方补给区内";
        else if (text=="HP and ammo are already full!") text="生命和弹药均已满";
        else if (text=="Not enough ammo!") text="弹药不足";
        else if (text=="The target has died!") text="目标已阵亡";
        feedback(text,true);
    }
}
void InputController::end(Match& m) {
    if (!m.planning()) return;
    if (m.remaining()>0 && !asking) {
        asking=true;
        feedback("还有 "+std::to_string(m.remaining())+" 台未行动，再次结束将跳过剩余单位");
        return;
    }
    m.endSide();
    messageLife=0;
    next(m);
}

// 范围圈不承担地图判定。此处只检查目标的静态站位，不推算整条路径和其他车辆。
bool InputController::onMap(const Match& m,Position p) const {
    const auto& r=m.robot(selected);
    auto a=m.map().getTerrain().getOrientationAt(p);
    a.yaw=r.getOrientation().yaw;
    return m.map().canRobotStandAt(r.getCollisionOBBAt(p,a),r.getCollisionBoxAt(p));
}
std::optional<Position> InputController::floor(const Match& m,const Field& field,const Layout& ui,Vector2 mouse) const {
    auto p=field.pickFloor(GetScreenToWorldRay(ui.screen(mouse),camera.camera()),m.map());
    if (p && !IsKeyDown(KEY_LEFT_SHIFT) && !IsKeyDown(KEY_RIGHT_SHIFT)) {
        p->x=int(std::lround(p->x/50.))*50;
        p->y=int(std::lround(p->y/50.))*50;
        p->z=m.map().getTerrain().getSurfaceHeight(*p);
    }
    return p;
}

void InputController::key(Match& m,int code) {
    if (code==KEY_L) { logOpen=!logOpen; return; }
    if (code==KEY_ESCAPE) { logOpen=false; asking=false; choice={}; messageLife=0; return; }
    if (logOpen) return;
    switch (code) {
        case KEY_R: camera.reset(); return;
        case KEY_T: roof=!roof; return;
        case KEY_B: debug=!debug; return;
        case KEY_F: camera.focus(m.robot(selected).getPosition()); return;
        default: break;
    }
    if (m.phase()==Phase::Finished && code==KEY_ENTER) { restart=true; return; }
    if (!m.planning()) return;
    if (code>=KEY_ONE && code<=KEY_FIVE) choose(m,Action(code-KEY_ONE+1));
    if (code==KEY_ENTER) confirm(m);
    if (code==KEY_SPACE) end(m);
    if (code==KEY_TAB) {
        for(int k=1;k<=perSide;++k) {
            int i=m.active()*perSide+(selected+k)%perSide;
            if (m.ready(i)) { select(m,i); break; }
        }
    }
}
void InputController::click(Match& m,const Field& field,const Layout& ui,Vector2 p) {
    auto in=[&](Rectangle r) { return CheckCollisionPointRec(p,r); };
    if (logOpen) { logOpen=false; return; }
    if (in(ui.feed())) { logOpen=true; return; }
    if (m.phase()==Phase::Finished) { restart=in(ui.restart()); return; }
    constexpr int keys[]={KEY_F,KEY_R,KEY_T,KEY_B};
    for(int i=0;i<4;++i) if(in(ui.tool(i))) { key(m,keys[i]); return; }
    if (!m.planning()) return;
    if (in(ui.end())) { end(m); return; }
    asking=false;
    if (in(ui.confirm())) { confirm(m); return; }
    for(int i=0;i<5;++i) if(in(ui.action(i))) { choose(m,Action(i+1)); return; }
    for(int i=0;i<units;++i) if(in(ui.row(i))) { select(m,i); return; }
    if (!ui.field(p)) return;
    for(int i=0;i<units;++i)
        if(labels[i].width && in(labels[i])) { select(m,i); return; }
    Ray ray=GetScreenToWorldRay(ui.screen(p),camera.camera());
    int hit=pickUnit(ray,m);
    if(hit>=0) { select(m,hit); return; }
    const int base=pickBase(ray,m);
    if (base==1-m.active() && choice.action!=Action::Move) { choose(m,Action::BaseStrike); return; }
    if (choice.action==Action::Attack) { feedback("请点击敌方机器人或敌方名单",true); return; }
    if (auto dest=floor(m,field,ui,p);dest && m.ready(selected)) {
        choose(m,Action::Move);
        choice.ground=dest;
    }
}
void InputController::prepare(const Match& m,const Frame& f,const Layout& ui) {
    // 屏幕标签向上寻找不与其他标签、模型中心或 HUD 相交的位置。
    labels={};
    const Camera3D cam=camera.camera();
    std::array<Vector2,units> projected{};
    for(int i=0;i<units;++i)
        projected[i]=ui.logical(GetWorldToScreen(world(center(f.box[i])),cam));
    for(int k=0;k<units;++k) {
        int i=(selected+k)%units;
        const auto& b=f.box[i];
        auto top=ui.logical(GetWorldToScreen(world(fromBox(b,0,0,float(b.halfExtents[2])*mm)),cam));
        if (!ui.field(projected[i]) || Vector3DotProduct(world(center(b))-cam.position,cam.target-cam.position)<=0) continue;
        Rectangle rect{top.x-23,top.y-34,46,19};
        for(int tries=0;tries<5;++tries,rect.y-=21) {
            if (!ui.field({rect.x,rect.y}) || !ui.field({rect.x+rect.width,rect.y+rect.height})) break;
            bool free=true;
            for(int j=0;j<units;++j) {
                const Vector2 pos=projected[j];
                if ((labels[j].width>0 && CheckCollisionRecs(rect,labels[j])) ||
                    (j!=i && CheckCollisionRecs(rect,{pos.x-21,pos.y-20,42,40}))) free=false;
            }
            if(free) { labels[i]=rect; break; }
        }
    }
    (void)m;
}
void InputController::update(Match& m,const Field& field,const Layout& ui,float dt) {
    messageLife=std::max(0.f,messageLife-dt);
    pointer=ui.logical(GetMousePosition());
    if (!logOpen) camera.update(dt,ui.field(pointer));
    hover.reset();
    if (ui.field(pointer) && !logOpen && choice.action==Action::Move && m.ready(selected))
        hover=floor(m,field,ui,pointer);
    const int code=GetKeyPressed();
    if (code) key(m,code);
    else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) click(m,field,ui,pointer);
}
}
