#include "VisualizationApp.h"
#include "assets/Robots.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace rm {
namespace {
// 此测试通过正式 HUD 的逻辑像素热区及三维射线交互，无写入核心状态的捷径。
void check(bool ok,const std::string& name) {
    if(!ok) throw std::runtime_error("check failed: "+name);
}
}
void VisualizationApp::verify() {
    auto frame=[&](const std::string& shot="") { render(shot.empty()?shot:shot+".png"); };
    auto click=[&](Vector2 p) { input.click(*match,field,ui,p); tick(0); };
    auto button=[&](Rectangle r) { click(middle(r)); };
    auto at=[&](Vector3 p) { return ui.logical(GetWorldToScreen(world(p),input.camera.camera())); };
    auto select=[&](int i) {
        button(ui.row(i));
        check(input.selected==i && match->ready(i),"select "+tag(i));
    };
    auto commit=[&]() { button(ui.confirm()); };
    auto action=[&](int n) { button(ui.action(n-1)); };
    auto finish=[&]() {
        const auto before=match->phase();
        bool ask=match->remaining()>0;
        button(ui.end());
        if(ask) button(ui.end());
        check(before!=match->phase(),"side transition");
    };
    auto settle=[&](const std::string& shot="") {
        check(match->phase()==Phase::Replay,"replay lock");
        const Frame first=effects.sample(*match);
        for(int j=0;j<units;++j) {
            const auto& track=match->last().tracks[j];
            check(track.verified,"observed movement prefix "+tag(j));
            if(!track.supplied) check(first.hpLabel[j]==track.hpBefore,"no premature damage");
        }
        int round=match->round();
        button(ui.end()); commit();
        check(match->round()==round && match->phase()==Phase::Replay,"repeat settlement");
        bool captured=false;
        for(int i=0;i<120 && match->phase()==Phase::Replay;++i) {
            tick(1.f/30);
            Frame f=effects.sample(*match);
            if(!captured && !shot.empty() && (f.shot>.12f || f.repair[1]>.4f)) {
                frame(shot);
                captured=true;
            }
            if(i%8==0) frame();
        }
        check(shot.empty() || captured,"effect "+shot);
        check(!animating && match->phase()!=Phase::Replay,"replay complete");
        frame();
    };
    auto move=[&](int i,int x,int y) {
        select(i); action(1);
        int z=match->map().getTerrain().getSurfaceHeight({x,y,0});
        click(at(metres({x,y,z})));
        check(input.choice.ground && input.choice.ground->x==x && input.choice.ground->y==y,"ground pick "+std::to_string(x));
        commit();
        check(match->order(i).action==Action::Move,"move submission");
    };

    frame(); frame("arena-720");
    check(GetScreenWidth()==1280 && GetScreenHeight()==720,"1280x720");
    for(int i=0;i<units;++i) {
        const Robot& r=match->robot(i);
        auto mesh=buildRobot(r,side(i));
        for(int a=0;a<3;++a) {
            float hi=-1,lo=1;
            for(size_t j=a;j<mesh.pos.size();j+=3) {hi=std::max(hi,mesh.pos[j]);lo=std::min(lo,mesh.pos[j]);}
            check(std::abs(hi-r.getCollisionOBB().halfExtents[a]*mm)<1e-5 && std::abs(hi+lo)<1e-5,"model bounds");
        }
        std::cout<<tag(i)<<" triangles="<<mesh.pos.size()/9<<'\n';
    }
    // 逐项核对当前场地的毫米边界。期望值仅用于验收，场景由公开查询生成。
    check(std::abs(field.length-12)<1e-5 && std::abs(field.width-8)<1e-5,"map scale");
    for(auto b:field.walls) {
        check(b.maxX-b.minX==500 && b.maxY-b.minY==400 && b.maxZ==700,"wall dimensions");
        check((b.minX==3400 || b.minX==8100) && (b.minY==2600 || b.minY==5000) && b.minZ==0,"wall positions");
    }
    for(auto z:field.zones) {
        check(z.bounds.maxX-z.bounds.minX==1400 && z.bounds.maxY-z.bounds.minY==1200,"supply dimensions");
        check(z.bounds.minX==(z.owner==TeamColor::Blue?1300:9300) && z.bounds.minY==3400 &&
              z.bounds.minZ==0 && z.bounds.maxZ==100,"supply positions");
    }
    auto equal=[](Vector3 a,Position b){ return Vector3Distance(a,metres(b))<1e-5f; };
    int tunnels=0;
    for(auto d:field.decks) {
        if(d.kind==TerrainType::Tunnel) {
            int y=d.a.y>4?5600:1200;
            check(equal(d.a,{4500,y,0}) && equal(d.c,{7500,y+1200,0}),"tunnel bounds");
            check(std::abs(d.ceiling-(d.a.y>4?.625f:.675f))<1e-5,"ceiling"); ++tunnels;
        } else if(d.kind==TerrainType::Highland) {
            check(equal(d.a,{5000,3000,500}) && equal(d.c,{7000,5000,500}),"deck bounds");
        } else if(d.a.x<6) {
            check(equal(d.a,{4000,3000,0}) && equal(d.c,{4999,5000,500}),"ascending ramp");
        } else {
            check(equal(d.a,{7001,3000,500}) && equal(d.c,{8000,5000,0}),"descending ramp");
        }
    }
    check(tunnels==2,"tunnel count");

    SetWindowSize(1120,630);
    frame(); frame("compact");
    check(GetScreenWidth()==1120 && GetScreenHeight()==630,"minimum window");
    SetWindowSize(1440,900);
    frame(); frame("arena-900");
    SetWindowSize(1920,1080);
    frame(); frame("arena-1080");
    check(GetScreenWidth()==1920 && GetScreenHeight()==1080,"1920x1080");
    for (int i=0;i<3;++i) {
        select(i);button(ui.tool(0));frame("unit-"+match->robot(i).getRobotType());
        button(ui.tool(1));frame();
    }
    click(at(center(match->robot(1).getCollisionOBB())));
    check(input.selected==1,"unit ray");
    action(4);commit();
    check(match->ready(1) && input.error,"reject full supply");
    action(2);click(at(center(match->robot(4).getCollisionOBB())));
    check(input.choice.enemy==4,"enemy ray");
    frame("aim");
    commit(); check(match->robot(1).getAmmo()==19,"ammo on submit");
    button(ui.row(1));commit();
    check(match->robot(1).getAmmo()==19,"duplicate order");
    move(0,1000,2000);
    select(2);action(5);commit();
    check(match->remaining()==0,"skip");
    finish();finish();settle();
    check(match->last().tracks[1].missed && match->robot(4).getHp()==140,"recorded miss");

    select(1); action(4);commit();
    check(match->robot(1).getAmmo()==19,"deferred supply");
    move(0,0,2000); finish();finish();settle("supply");
    check(match->robot(1).getAmmo()==20 && match->last().tracks[1].supplied,"resupply");
    check(match->robot(0).getPosition().x==450 && match->last().tracks[0].verified &&
          match->last().tracks[0].points.size()==12,"verified partial movement");
    move(1,3900,4000);finish();finish();settle();
    move(1,4500,4000);finish();finish();settle();
    check(match->robot(1).getOrientation().pitch>0 && match->robot(1).getPosition().z==250,"uphill");
    const OBB inclined=match->robot(1).getCollisionOBB();
    const Matrix pose=rm::frame(center(inclined),axis(inclined.axes[0]),axis(inclined.axes[1]),axis(inclined.axes[2]));
    for(int i=0;i<8;++i) {
        auto edge=[&](int k){ return float(inclined.halfExtents[k])*mm*((i&(1<<k))?1.f:-1.f); };
        Vector3 p{edge(0),edge(1),edge(2)};
        check(Vector3Distance(Vector3Transform(p,pose),world(fromBox(inclined,p.x,p.y,p.z)))<1e-5,"rendered OBB corners");
    }
    select(1);button(ui.tool(2));button(ui.tool(3));frame("debug");
    button(ui.tool(0));frame("ramp-debug");button(ui.tool(3));frame("ramp");button(ui.tool(1));frame();
    move(1,6400,4000);finish();finish();settle();
    check(match->robot(1).getPosition().z==500,"highland");
    move(1,8200,4000);finish();
    select(4);action(2);button(ui.row(1));commit();
    finish();settle("hit");
    check(match->robot(1).getHp()==120 && match->last().tracks[4].hit,"hit moving unit");
    button(ui.feed());frame("events");button(ui.feed());
    for(int shot=0;shot<5;++shot) {
        select(1);
        if (shot==0) click(at(metres(match->base(1).getPosition())+Z*.35f));
        else action(3);
        check(input.choice.action==Action::BaseStrike,"base selection");
        commit();finish();finish();settle(shot==4?"destroyed":"");
        check(match->base(1).getHp()==80-20*shot,"base HP");
    }
    check(match->phase()==Phase::Finished && match->result()=="Blue Team wins!" && match->round()==11,"winner");
    frame("victory");
    button(ui.restart());
    check(match->phase()==Phase::Blue && match->round()==1 && match->base(1).getHp()==100,"restart");
    frame();
    std::cout<<"PASS: click-driven match, 11 rounds, Blue Team wins!, restart, both resolutions\n";
    // 第二场实测红方行动和阵亡占位，并让核心完成到限裁决。
    move(1,3900,4000);finish();finish();settle();
    move(1,5800,4000);finish();finish();settle();
    move(1,7700,4000);finish();finish();settle();
    for (int i=0;i<7;++i) {
        finish();select(4);action(2);button(ui.row(1));commit();finish();settle();
    }
    check(match->robot(1).getHp()==0 && !match->ready(1),"destroyed unit");
    frame("disabled");
    // 此后全跳过，动画锁仍由正常时钟路径解除。
    while (match->phase()!=Phase::Finished) {
        check(match->round()<=match->limit(),"round overflow");
        finish(); finish(); tick(1);
        check(match->phase()!=Phase::Replay,"idle round replay");
    }
    check(match->round()==40 && match->result()=="Red Team wins!","limit and HP tiebreaker");
    std::cout<<"PASS: destroyed unit, round 40 tiebreaker, Red Team wins!\n";
    frame("limit");
    // 第三场让步兵与重装同时驶向不同净空的入口，哨兵从后方让出通道。
    button(ui.restart()); frame();
    move(0,3000,2000); move(1,2600,5800); move(2,1200,6000);
    finish(); finish(); settle();
    move(0,4000,2000); move(1,4500,6100);
    finish(); finish(); settle();
    move(0,5000,2000); move(1,6000,6100);
    finish(); finish(); settle();
    check(match->robot(0).getPosition().x==4050 && match->last().tracks[0].verified,"heavy stopped by 675 mm roof");
    const Position inside=match->robot(1).getPosition();
    check(inside.x==6000 && inside.y==6100 && inside.z==0 && match->last().tracks[1].verified,"infantry enters 625 mm tunnel");
    select(1); button(ui.tool(0)); frame("tunnel-roof");
    button(ui.tool(2)); frame("tunnel");
    check(!input.roof && match->robot(1).getPosition().x==6000,"hide roof only");
    button(ui.tool(1));
    for(int i=0;i<40 && match->phase()!=Phase::Finished;++i) {
        finish(); finish(); tick(1);
    }
    check(match->round()==40 && match->result()=="Draw!","limit draw");
    frame("draw");
    std::cout<<"PASS: simultaneous movement, both tunnels, roof toggle, round 40 draw\n";
}
}
