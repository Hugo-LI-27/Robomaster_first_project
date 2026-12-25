#include "BattleHUD.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <set>
#include <stdexcept>

namespace rm {
namespace {
constexpr Color paper{234,241,249,255},muted{146,165,184,255},quiet{98,120,143,255};
constexpr Color glass{17,26,37,247},border{47,64,80,255},black{8,15,23,255};
constexpr Color mint{79,224,180,255},aqua{89,211,224,255},danger{255,128,95,255};
const char* names[]={"重装","步兵","哨兵"};
const char* actions[]={"选择行动","移动","攻击","攻基地","补给","跳过"};

std::string two(int n) { return (n<10?"0":"")+std::to_string(n); }
std::string number(int n) { return std::to_string(n); }
std::string xyz(Position p) { return number(p.x)+" / "+number(p.y)+" / "+number(p.z); }
Rectangle pad(Rectangle r,float a) { return {r.x+a,r.y+a,r.width-2*a,r.height-2*a}; }
bool hot(Rectangle r,const InputController& ctrl) {
    return !ctrl.logOpen && CheckCollisionPointRec(ctrl.pointer,r);
}
}

BattleHUD::BattleHUD(const std::string& path) {
    // 仅从 Windows 已安装字体读取所需字符；不复制或分发系统字体。
    std::ifstream in(path+"glyphs.txt",std::ios::binary);
    std::string chars{std::istreambuf_iterator<char>(in),{}};
    std::set<int> codes;
    for(int i=32;i<127;++i) codes.insert(i);
    for(const char* p=chars.c_str(); *p;) {
        int bytes=0;
        int code=GetCodepointNext(p,&bytes);
        if (bytes<=0) break;
        if (code>=0x3000 && code<=0xffff) codes.insert(code);
        p+=bytes;
    }
    const std::vector<int> points(codes.begin(),codes.end());
    for(const char* file : {"C:/Windows/Fonts/Dengb.ttf","C:/Windows/Fonts/simhei.ttf","C:/Windows/Fonts/msyh.ttc"}) {
        if(!FileExists(file)) continue;
        font=LoadFontEx(file,40,points.data(),int(points.size()));
        if(IsFontValid(font) && font.texture.id!=GetFontDefault().texture.id) break;
    }
    if (codes.size()<120 || !IsFontValid(font) || font.texture.id==GetFontDefault().texture.id)
        throw std::runtime_error("Chinese font or glyph list unavailable");
    constexpr int latinCount='z'-' '+1;
    digits=LoadFontEx("C:/Windows/Fonts/bahnschrift.ttf",52,points.data(),latinCount);
    if(!IsFontValid(digits) || digits.texture.id==GetFontDefault().texture.id) digits=font;
    for(Font* f : {&font,&digits}) SetTextureFilter(f->texture,TEXTURE_FILTER_BILINEAR);
}
BattleHUD::~BattleHUD() {
    if (digits.texture.id!=font.texture.id) UnloadFont(digits);
    UnloadFont(font);
}

void BattleHUD::rect(Rectangle r,Color c,float radius) const {
    if(r.width<=0 || r.height<=0) return;
    if (radius<=0) DrawRectangleRec(ui.pixels(r),c);
    else DrawRectangleRounded(ui.pixels(r),std::min(1.f,radius*2/std::min(r.width,r.height)),6,c);
}
void BattleHUD::line(Vector2 a,Vector2 b,float thick,Color c) const {
    DrawLineEx(ui.screen(a),ui.screen(b),thick*ui.scale,c);
}
void BattleHUD::dot(Vector2 p,float r,Color c) const {
    DrawCircleV(ui.screen(p),r*ui.scale,c);
}
void BattleHUD::ring(Vector2 p,float r,float width,Color c) const {
    DrawRing(ui.screen(p),(r-width)*ui.scale,r*ui.scale,0,360,40,c);
}

void BattleHUD::text(const std::string& value,float x,float y,float size,Color c,
                     float align,float maxWidth,bool latin) const {
    // 文本以垂直中心定位。对来自核心的提示保留宽度上限，避免跨按钮绘制。
    if(value.empty()) return;
    Font f=latin ? digits : font;
    float px=size*ui.scale, spacing=.55f*ui.scale;
    auto measure=[&](){ return MeasureTextEx(f,value.c_str(),px,spacing).x; };
    float width=measure();
    if(maxWidth>0 && width>maxWidth*ui.scale) {
        px*=maxWidth*ui.scale/width;
        spacing=0;
        width=measure();
    }
    Vector2 at{std::round(x*ui.scale-width*align),std::round(y*ui.scale-px*.5f)};
    DrawTextEx(f,value.c_str(),at,px,spacing,c);
}
void BattleHUD::bar(Rectangle r,float fraction,Color c,int ticks) const {
    rect(r,Color{46,61,76,255},2);
    Rectangle fill=r;
    fill.width*=std::clamp(fraction,0.f,1.f);
    rect(fill,c,2);
    for(int i=1;i<ticks;++i)
        rect({r.x+r.width*i/ticks,r.y,1.5f,r.height},Fade(black,.63f));
}
void BattleHUD::panel(Rectangle r,Color c) const {
    rect({r.x,r.y+3,r.width,r.height},Fade(BLACK,.16f),8);
    rect(r,border,8);
    rect(pad(r,1),c,7);
}

// 手工矢量图标，每种行动都有独立轮廓。
void BattleHUD::symbol(int k,Vector2 p,float factor,Color c) const {
    auto seg=[&](float a,float b,float x,float y,float t=1.8f) {
        line(p+Vector2{a,b}*factor,p+Vector2{x,y}*factor,t*factor,c);
    };
    if (k==1) {
        seg(-9,0,9,-9);seg(9,-9,2,10);seg(2,10,-1,2);seg(-1,2,-9,0);seg(-1,2,4,-3);
    } else if(k==2) {
        ring(p,8.6f*factor,1.6f*factor,c);
        dot(p,2.1f*factor,c);
        for(float s:{-1.f,1.f}) {seg(s*6,0,s*12,0);seg(0,s*6,0,s*12);}
    } else if(k==3) {
        seg(-9,-6,0,-10); seg(0,-10,9,-6);seg(-9,-6,-7,5);seg(9,-6,7,5);
        seg(-7,5,0,10);seg(7,5,0,10);seg(-4,1,0,-3);seg(0,-3,4,1);seg(0,-3,0,5);
    } else if(k==4) {
        seg(-8,0,8,0,5);seg(0,-8,0,8,5);
        seg(-11,-10,-6,-10);seg(-10,-10,-10,-5);seg(11,10,6,10);seg(10,10,10,5);
    } else if(k==5) {
        seg(-8,-8,3,0);seg(3,0,-8,8);seg(-8,-8,-8,8);seg(8,-8,8,8,2.6f);
    } else if(k==6) {
        seg(-9,0,-3,6,2.5f);seg(-3,6,9,-7,2.5f);
    } else if(k==7) {
        for(int i:{-1,1}) {seg(-5+i*4,-8,4+i*4,0,2.4f);seg(4+i*4,0,-5+i*4,8,2.4f);}
    } else if(k==8) {
        for(int i:{-1,1}) {seg(i*4,-6,i*4,7,5);seg(i*4,-9,i*4,-6,2);}
    }
}

void BattleHUD::background(const Layout& layout) {
    ui=layout;
    ClearBackground(black);
    DrawRectangleGradientV(0,0,GetScreenWidth(),GetScreenHeight(),Color{12,19,29,255},Color{25,36,47,255});
    // 舞台外使用低对比度参考网格，保证视线落在场内。
    for(float x=std::fmod(ui.w*.5f,34.f);x<ui.w;x+=34)
        for(float y=0;y<ui.h;y+=34) dot({x,y},.86f,Color{46,60,74,185});
    DrawRectangleGradientH(0,0,int(310*ui.scale),GetScreenHeight(),Fade(paint(0),.095f),BLANK);
    DrawRectangleGradientH(int((ui.w-310)*ui.scale),0,int(310*ui.scale),GetScreenHeight(),BLANK,Fade(paint(1),.075f));
}

void BattleHUD::score(const Match& m,const Frame& f,const InputController& ctrl) const {
    float midX=ui.w*.5f;
    rect({0,0,ui.w,72},Color{12,19,28,255});
    rect({0,71,ui.w,1},border);
    for(int s:{0,1}) {
        Color c=teamColor(s);
        float dir=s?-1.f:1.f;
        auto edge=[&](float x){ return s?ui.w-x:x; };
        float l=midX-265;
        const auto& base=m.base(s);
        // 两侧基地盾徽与分段生命条。
        symbol(3,{edge(40),35},1.55f,c);
        text(s?"红方基地":"蓝方基地",edge(67),28,20,paper,float(s));
        text(s?"RED":"BLUE",edge(67),49,13,c,float(s),0,true);
        float start=s?midX+122:152;
        float width=l-9;
        float hpX=s?ui.w-278:152;
        text(number(f.baseLabel[s]),hpX,28,27,f.impact[s]>0?gold:c,0,0,true);
        text("/ "+number(base.getMaxHp())+" HP",hpX+52,30,15,muted,0,0,true);
        bar({start,46,width,7},f.baseHp[s]/base.getMaxHp(),c,14);
        line({edge(0),70},{edge(149),70},2,c);
        for(int i=0;i<3;++i) {
            float x=midX-dir*(107+7*i);
            line({x-5*dir,17},{x+6*dir,53},3,Fade(c,.76f-.2f*i));
        }
    }
    text("回合",midX-34,24,17,muted,1);
    text(two(m.phase()==Phase::Replay?m.last().number:m.round()),midX-9,24,34,paper,.5f,0,true);
    text("/  "+number(m.limit()),midX+18,27,17,muted,0,0,true);
    const char* status=m.planning()?(m.active()?"红方行动":"蓝方行动"):
                       m.phase()==Phase::Replay?"同步结算":"比赛结束";
    Color active=m.planning()?teamColor(m.active()):gold;
    rect({midX-65,44,130,22},Fade(active,.13f),5);
    dot({midX-46,55},3.1f,active);
    text(status,midX+4,55,16,active,.5f);
    if(!m.recording()) text("记录写入失败",midX,82,16,danger,.5f);
    (void)ctrl;
}

void BattleHUD::roster(const Match& m,const Frame& f,const InputController& ctrl,int s) const {
    const Rectangle area=ui.panel(s);
    const Color c=teamColor(s);
    panel(area,glass);
    rect({area.x+13,area.y+13,3,14},c);
    text(s?"红方编队":"蓝方编队",area.x+24,area.y+20,17,paper);
    int alive=0;
    for(int i=0;i<perSide;++i) if(f.hpLabel[s*perSide+i]>0) ++alive;
    text(two(alive)+" / 03",area.x+164,area.y+20,14,muted,1,0,true);
    for(int j=0;j<perSide;++j) {
        int id=s*perSide+j;
        const auto& r=m.robot(id);
        const auto a=ui.row(id);
        const bool selected=m.planning() && (ctrl.selected==id || ctrl.choice.enemy==id);
        bool dead=f.hpLabel[id]<=0;
        Color label=dead?quiet:paper;
        rect(a,selected?c:hot(a,ctrl)?quiet:Color{37,50,65,255},5);
        rect(pad(a,1),selected?(s?Color{60,36,43,255}:Color{21,49,74,255}):Color{24,35,48,255},4);
        if(selected) rect({a.x,a.y+14,3,a.height-28},c,1.5f);
        float x=a.x+11,y=a.y;
        text(tag(id),x,y+17,17,dead?quiet:c,0,0,true);
        text(names[j],x+39,y+17,16,label);
        const bool acted=m.order(id).action!=Action::None || r.getActionState()==ActionState::Acted;
        const char* state=dead?"阵亡":m.phase()==Phase::Finished?"结束":m.phase()==Phase::Replay?"结算":
                          acted?(m.order(id).action==Action::Skip?"跳过":"已提交"):m.active()==s?"就绪":"待命";
        Color status=dead?danger:acted?muted:m.ready(id)?mint:muted;
        text(state,a.x+154,y+17,14,status,1);
        bar({x,y+34,143,5},f.hp[id]/r.getMaxHp(),f.flash[id]>0?gold:f.repair[id]>0?mint:c);
        text("HP",x,y+57,13,muted,0,0,true);
        text(number(f.hpLabel[id]),x+22,y+57,18,label,0,0,true);
        text("/"+number(r.getMaxHp()),x+54,y+58,13,muted,0,0,true);
        symbol(8,{x+107,y+57},.62f,muted);
        text(two(f.ammoLabel[id]),a.x+154,y+57,18,label,1,0,true);
    }
}

void BattleHUD::actionPanel(const Match& m,const Frame& f,const InputController& ctrl,const RobotRenderer& bots) const {
    const int id=ctrl.selected;
    const Robot& r=m.robot(id);
    const bool ready=m.ready(id);
    Color c=teamColor(side(id));
    const float y=ui.h-129;
    panel(ui.orders(),glass);
    bots.portrait(id,ui.pixels({19,y+17,106,89}),f.hpLabel[id]?WHITE:GRAY);
    text(tag(id),127,y+23,19,c,0,0,true);
    text(r.getRobotType(),174,y+23,20,paper,0,105,true);
    if (m.phase()==Phase::Replay) text("回合结算中",127,y+49,15,muted);
    else text(xyz(r.getPosition())+" mm",127,y+49,15,muted,0,153,true);
    text("机动 "+number(r.getMoveRange())+" m   射程 "+number(r.getAttackRange())+" m",127,y+73,15,paper,0,153);
    text("伤害 "+number(r.getAttackDamage())+"    弹药 "+number(f.ammoLabel[id])+"/"+number(r.getMaxAmmo()),127,y+94,15,muted,0,153);
    line({287,y+15},{287,y+102},1,border);

    const Choice& a=ctrl.choice;
    std::string hint;
    Color hintColor=paper;
    if (!m.planning()) hint=m.phase()==Phase::Replay?"正在回放实际结算结果":"对局已结束";
    else if (!m.remaining()) hint="本方指令已全部确认";
    else if (ctrl.asking) { hint="再次点击结束，跳过剩余单位"; hintColor=gold; }
    else if (!ready) hint="请选择就绪单位";
    else if (a.action==Action::Move) {
        if(auto p=a.ground ? a.ground : ctrl.hover) {
            const bool fits=ctrl.onMap(m,*p);
            hint=xyz(*p)+(fits?"    静态站位可用":"    静态站位受阻");
            hintColor=fits?aqua:gold;
        } else hint="点击地面选择目标，按住 Shift 取消吸附";
    } else if (a.action==Action::Attack || a.action==Action::BaseStrike) {
        if (!a.complete()) hint="点击敌方机器人或敌方名单";
        else {
            const bool base=a.action==Action::BaseStrike;
            const bool range=base?r.isPositionInRange(m.base(1-m.active()).getPosition()):r.isTargetInRange(m.robot(a.enemy));
            hint=std::string(base?"敌方基地":tag(a.enemy))+(range?"   当前在射程内":"   当前超出射程")
                +"   提交即耗弹，移动后判定";
            hintColor=range?paper:gold;
        }
    } else if (a.action==Action::Supply) hint="在己方补给区内恢复生命及弹药";
    else if (a.action==Action::Skip) hint="本回合跳过该单位";
    else hint="选择行动，或直接点击地面与敌方目标";
    text(hint,301,y+23,16,hintColor,0,ui.w-783);
    if (m.planning()) text("待行动  "+number(m.remaining())+" / 3",ui.w-241,y+23,15,muted,1);
    for(int i=0;i<7;++i) {
        auto b=i<5?ui.action(i):i==5?ui.confirm():ui.end();
        bool active=i<5 && int(a.action)==i+1;
        bool enabled=i<5?ready:i==5?ready && a.complete():m.planning();
        const bool hover=enabled && hot(b,ctrl);
        const bool primary=enabled && (i==5 || (i==6 && !m.remaining()));
        Color tone=ctrl.asking && i==6?gold:c;
        Color edge=active || primary || hover ? tone : i==6 && enabled ? quiet : border;
        Color fill=primary?tone:active || hover ? (side(id)?Color{72,43,46,255}:Color{27,57,83,255}):
                   Color{26,38,51,255};
        Color fg=primary?black:active?tone:enabled?paper:quiet;
        rect(b,edge,6);
        rect(pad(b,1),fill,5);
        if (hover) rect(pad(b,1),Fade(WHITE,.08f),5);
        const float centerX=middle(b).x;
        symbol(i+1,{centerX,b.y+19},.87f,fg);
        if (i<5) text(number(i+1),b.x+8,b.y+11,12,active?c:quiet,0,0,true);
        std::string label=i<5?actions[i+1]:i==5?"确认指令":ctrl.asking?"确认结束":"结束本方";
        text(label,centerX,b.y+45,16,fg,.5f,b.width-8);
    }
    // 状态行和展开日志分别显示当前反馈及本轮全部事件。
    auto feed=ui.feed();
    panel(feed,glass);
    std::string event="蓝方先下令，红方结束操作后统一结算";
    if (ctrl.messageLife>0) event=ctrl.message;
    else if (!m.last().events.empty()) event="第 "+number(m.last().number)+" 回合   "+m.last().events.back();
    text("战报",feed.x+16,feed.y+17,15,aqua);
    line({feed.x+62,feed.y+10},{feed.x+62,feed.y+25},1,border);
    text(event,feed.x+78,feed.y+17,15,ctrl.messageLife>0 && ctrl.error?danger:paper,0,feed.width-214);
    text("全部事件   L",feed.x+feed.width-14,feed.y+17,14,hot(feed,ctrl)?aqua:muted,1);
}

void BattleHUD::minimap(const Match& m,const Field& field,const Frame& f,const InputController& ctrl) const {
    auto r=ui.mini();
    panel(r,glass);
    text("战术地图",r.x+12,r.y+17,15,paper);
    text("12 x 8 m",r.x+r.width-12,r.y+17,14,muted,1,0,true);
    float k=14.65f;
    Vector2 origin{r.x+13,r.y+149};
    auto at=[&](Vector3 v){ return origin+Vector2{v.x,-v.y}*k; };
    auto block=[&](Vector3 a,Vector3 b,Color c) {
        Vector2 p=at(a),q=at(b);
        rect({p.x,q.y,q.x-p.x,p.y-q.y},c);
    };
    block({},{field.length,field.width,0},Color{39,54,68,255});
    for(int i=1;i<12;++i) line(at(X*float(i)),at(X*float(i)+Y*8.f),.6f,border);
    for(int j=1;j<8;++j) line(at(Y*float(j)),at(Y*float(j)+X*12.f),.6f,border);
    for(auto d:field.decks) {
        block(d.a,d.c,d.kind==TerrainType::Tunnel?iron:d.kind==TerrainType::Ramp?quiet:steel);
        if (d.kind==TerrainType::Tunnel) {
            line(at(d.a),at(d.b),1,gold);
            line(at(d.c),at(d.d),1,gold);
        }
    }
    for(auto b:field.walls) block(mid(b)-sizeOf(b)*.5f,mid(b)+sizeOf(b)*.5f,gold);
    for(auto z:field.zones) {
        auto b=z.bounds;
        block(mid(b)-sizeOf(b)*.5f,mid(b)+sizeOf(b)*.5f,Fade(teamColor(z.owner==TeamColor::Red),.29f));
    }
    for(int s:{0,1}) {
        auto p=at(metres(m.base(s).getPosition()));
        rect({p.x-4,p.y-4,8,8},f.baseLabel[s]<=0?quiet:teamColor(s));
        rect({p.x-2,p.y-2,4,4},black);
    }
    for(int i=0;i<units;++i) {
        Vector2 p=at(fromBox(f.box[i],0,0,-float(f.box[i].halfExtents[2])*mm));
        dot(p,4.65f,black);
        dot(p,3.6f,f.hp[i]<=0?quiet:teamColor(side(i)));
        if(i==ctrl.selected && m.planning()) ring(p,6,1.1f,WHITE);
    }
}

void BattleHUD::markers(const Match& m,const Frame& f,const InputController& ctrl) const {
    auto cam=ctrl.camera.camera();
    auto project=[&](Vector3 q){ return ui.logical(GetWorldToScreen(world(q),cam)); };
    auto marker=[&](Position pos,Color col,float radius) {
        auto p=project(metres(pos));
        if(!ui.field(p)) return;
        ring(p,radius,1.65f,col);
        for(float s : {-1.f,1.f}) {
            line({p.x+radius*s*.75f,p.y},{p.x+(radius+5)*s,p.y},1.8f,col);
            line({p.x,p.y+radius*s*.75f},{p.x,p.y+(radius+5)*s},1.8f,col);
        }
    };
    if(ctrl.choice.ground) marker(*ctrl.choice.ground,gold,11);
    if(ctrl.hover && !ctrl.choice.ground)
        marker(*ctrl.hover,ctrl.onMap(m,*ctrl.hover)?aqua:danger,8);
    if(ctrl.choice.action==Action::BaseStrike) {
        const auto p=project(metres(m.base(1-m.active()).getPosition())+Z*.44f);
        if(ui.field(p)) symbol(2,p,2.8f,gold);
    }
    for(int i=0;i<units;++i) {
        auto r=ctrl.labels[i];
        if(!r.width) continue;
        Color c=f.hp[i]<=0?quiet:teamColor(side(i));
        bool selected=i==ctrl.selected && m.planning();
        if(ctrl.choice.enemy==i) c=gold;
        rect(r,selected?c:Fade(black,.94f),4);
        text(tag(i),middle(r).x,r.y+8,15,selected?black:c,.5f,0,true);
        bar({r.x+4,r.y+15,38,2},f.hp[i]/m.robot(i).getMaxHp(),selected?paper:c);
        if(f.flash[i]>0 || f.repair[i]>0) {
            const bool heal=f.repair[i]>0;
            text(heal?"补给":"受击",middle(r).x,r.y-11,15,heal?mint:gold,.5f);
        }
        if(ctrl.choice.enemy==i) {
            auto p=project(center(f.box[i]));
            ring(p,26,1.5f,gold);
        }
    }
    for(int s:{0,1}) {
        auto pos=project(metres(m.base(s).getPosition())+Z*1.03f);
        if (ui.field(pos) && m.base(s).isDestroyed() && f.baseHp[s]<=0)
            text("基地摧毁",pos.x,pos.y,18,gold,.5f);
    }
}

void BattleHUD::overlays(const Match& m,const InputController& ctrl) const {
    if (m.phase()==Phase::Finished || ctrl.logOpen) {
        rect({0,0,ui.w,ui.h},Fade(black,.6f));
        const float x=ui.w*.5f,y=ui.h*.5f;
        if(ctrl.logOpen) {
            Rectangle a=ui.events();
            panel(a,glass);
            text("回合战报",a.x+24,a.y+29,22,paper);
            text("点击关闭   ESC",a.x+a.width-24,a.y+29,14,muted,1);
            line({a.x+24,a.y+56},{a.x+a.width-24,a.y+56},1,border);
            text(m.last().number?"第 "+number(m.last().number)+" 回合":"等待首次结算",a.x+24,a.y+78,17,aqua);
            float row=0;
            for(const auto& event:m.last().events) {
                text(event,a.x+26,a.y+105+row*21,16,paper,0,460);
                row++;
            }
        } else {
            const auto result=m.result();
            const bool blue=result=="Blue Team wins!",red=result=="Red Team wins!";
            Color c=blue?teamColor(0):red?teamColor(1):gold;
            panel({x-209,y-113,418,216},glass);
            rect({x-64,y-113,128,3},c);
            text("终局    /    第 "+number(m.round())+" 回合",x,y-79,17,muted,.5f);
            text(blue?"蓝方获胜":red?"红方获胜":"平局",x,y-34,37,c,.5f);
            text("基地生命    "+number(m.base(0).getHp())+"   /   "+number(m.base(1).getHp()),x,y+7,18,paper,.5f);
            rect(ui.restart(),hot(ui.restart(),ctrl)?pearl:c,6);
            text("重新开始   Enter",x,y+58,18,black,.5f);
            text("L   查看最后一回合",x,y+126,16,paper,.5f);
        }
    }
}

void BattleHUD::draw(const Match& m,const Field& field,const Frame& f,
                    const InputController& ctrl,const RobotRenderer& bots) {
    // 净空取自地形读数。车体或标签经过时让出位置，避免用提示覆盖单位。
    if(ctrl.roof && !ctrl.debug) for(const Deck& d:field.decks) {
        if(d.kind!=TerrainType::Tunnel) continue;
        auto camera=ctrl.camera.camera();
        auto q=(d.a+d.c)*.5f;
        q.z=d.ceiling+.106f;
        const Vector2 p=ui.logical(GetWorldToScreen(world(q),camera));
        Rectangle plate{p.x-42,p.y-9,84,18};
        if(!ui.field({plate.x,plate.y}) || !ui.field({plate.x+84,plate.y+18})) continue;
        bool clear=true;
        for (int i=0;i<units;++i) {
            const auto v=ui.logical(GetWorldToScreen(world(center(f.box[i])),camera));
            if(CheckCollisionRecs(plate,ctrl.labels[i]) || CheckCollisionRecs(plate,{v.x-29,v.y-28,58,56}))
                clear=false;
        }
        if(clear && Vector3Distance(camera.position,camera.target)>15) {
            rect(plate,Fade(black,.90f),3);
            text("净空 "+number(int(std::lround((d.ceiling-d.a.z)/mm)))+" mm",p.x,p.y,13,paper,.5f,78);
        }
    }
    markers(m,f,ctrl);
    score(m,f,ctrl);
    roster(m,f,ctrl,0);
    roster(m,f,ctrl,1);
    const char* tools[]={"F  聚焦","R  复位","T  顶盖","B  碰撞盒"};
    for(int i=0;i<4;++i) {
        auto r=ui.tool(i);
        bool on=(i==2 && ctrl.roof) || (i==3 && ctrl.debug);
        rect(r,hot(r,ctrl)?iron:glass,5);
        text(tools[i],middle(r).x,middle(r).y,15,on?aqua:paper,.5f,80);
    }
    panel({14,475,177,55},glass);
    text("右键旋转    滚轮缩放",27,491,15,muted);
    text("中键或 WASD 平移",27,513,15,muted);
    panel({ui.w-191,401,177,129},glass);
    float x=ui.w-177;
    if (ctrl.debug) {
        text("OBB   车体",x,422,16,mint);
        text("AABB   地形参考",x,449,16,gold);
        text("AABB   旋转外接",x,476,16,Color{235,111,218,255});
        text("重合时仅见最上层",x,506,14,muted);
    } else {
        line({x,423},{x+23,423},2,aqua);
        for(int i=0;i<3;++i) line({x+i*9,450},{x+i*9+5,450},2,gold);
        text("移动半径",x+34,423,16,paper);
        text("射程投影",x+34,450,16,paper);
        line({x,470},{x+148,470},1,border);
        text("范围仅作距离提示",x,488,15,muted);
        text("通行与命中以结算为准",x,510,15,muted);
    }
    actionPanel(m,f,ctrl,bots);
    minimap(m,field,f,ctrl);
    overlays(m,ctrl);
}
}
