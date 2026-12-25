#include "assets/Arena.h"
#include <cmath>

namespace rm {
namespace {
constexpr Color concrete{84,97,109,255}, line{166,180,185,255}, ochre{211,152,67,255};

void boundary(Shape& g,float w,float h) {
    // 基座、嵌入式导光带和场外护边均在有效地面以外。
    g.plate({w/2,h/2,-.222f},{w+.45f,h+.45f,.432f},.165f,carbon,0,.03f);
    g.plate({w/2,h/2,-.433f},{w+.26f,h+.26f,.12f},.10f,iron);
    g.quad({0,0,0},{w,0,0},{w,h,0},{0,h,0},concrete,0,1);
    for(int side=0;side<2;++side) {
        float s=side?1.f:-1.f;
        float y=side?h:0, x=side?w:0;
        for(int i=0;i<12;++i) {
            float u=i+.5f;
            Color c=teamColor(i>=6);
            g.plate({u,y+.109f*s,-.022f},{.98f,.21f,.145f},.038f,iron);
            g.box({u,y+.044f*s,.055f},{.88f,.022f,.012f},i==5||i==6?pearl:c,.94f);
            g.box({u,y+.226f*s,-.21f},{.887f,.028f,.187f},ink);
            g.box({u,y+.244f*s,-.17f},{.49f,.009f,.027f},c,.91f);
            for(float sign : {-1.f,1.f})
                g.box({u+.388f*sign,y+.151f*s,.054f},{.058f,.028f,.009f},steel);
        }
        for(int i=0;i<8;++i) {
            g.plate({x+.106f*s,i+.5f,-.021f},{.207f,.977f,.147f},.039f,iron);
            g.box({x+.061f*s,i+.5f,.055f},{.046f,.839f,.013f},teamColor(side),.94f);
        }
        // 主边线、米刻度和两队防区的断续线。
        g.box({w/2,y-.125f*s,.002f},{w-.25f,.02f,.003f},line);
        g.box({x-.125f*s,h/2,.002f},{.02f,h-.25f,.003f},line);
        for(int i=1;i<60;++i)
            g.box({i*.2f,y-.16f*s,.004f},{.013f,i%5?.065f:.141f,.004f},i%5?steel:pearl);
        for(int i=1;i<40;++i)
            g.box({x-.16f*s,i*.2f,.004f},{i%5?.065f:.141f,.013f,.004f},i%5?steel:pearl);
        for(int i=0;i<22;++i) {
            g.box({x-3*s,.36f+i*.346f,.004f},{.023f,.17f,.004f},line);
            if (i<6 || i>15)
                g.box({x-.37f*s,.38f+i*.344f,.004f},{.17f,.115f,.005f},paint(side));
        }
    }
}

void supply(Shape& g,const SupplyZone& z) {
    const auto d=sizeOf(z.bounds);
    const int team=z.owner==TeamColor::Red;
    auto p=mid(z.bounds);
    p.z=z.bounds.minZ*mm+.006f;
    const float x=d.x*.5f, y=d.y*.5f;
    // 薄标线以内为补给投影，边缘光带分层向内收窄。
    g.quad(p-X*x-Y*y,p+X*x-Y*y,p+X*x+Y*y,p-X*x+Y*y,
           team?Color{119,56,62,255}:Color{38,86,127,255},0,2);
    for(float s : {-1.f,1.f}) {
        for(int i=0;i<3;++i) {
            const float a=.095f-i*.035f;
            auto c=i==2?lightColor(team):paint(team);
            g.box(p+Vector3{s*(x-a/2),0,.005f+.003f*i},{a,d.y,.003f},c,.38f+i*.3f);
            g.box(p+Vector3{0,s*(y-a/2),.005f+.003f*i},{d.x,a,.003f},c,.38f+i*.3f);
        }
        for(float k : {-1.f,1.f}) {
            const Vector3 q=p+Vector3{(x-.204f)*s,(y-.202f)*k,.013f};
            g.box(q,{.182f,.047f,.004f},pearl,.8f);
            g.box(q,{.047f,.183f,.004f},pearl,.8f);
        }
    }
    g.ring(p+Z*.014f,.438f,.012f,teamColor(team),.8f);
    g.box(p+Z*.016f,{.145f,.512f,.004f},pearl,.6f);
    g.box(p+Z*.016f,{.512f,.145f,.004f},pearl,.6f);
}

void barricade(Shape& g,const AABB& b,int index) {
    // 外廓严格等于核心 AABB。将高度和矩形编号交给材质，警示条不增加几何厚度。
    const auto begin=g.uv.size();
    g.box(mid(b),sizeOf(b),carbon);
    for(auto i=begin;i<g.uv.size();i+=2) {
        g.uv[i]=sizeOf(b).z;
        g.uv[i+1]=3.f+index;
    }
}
void raised(Shape& g,const Deck& d) {
    // 斜坡用实际角点组成实心楔体，取样高度来自 Terrain，侧面封闭至地面。
    bool slope=d.kind==TerrainType::Ramp;
    g.quad(d.a,d.b,d.c,d.d,slope?Color{114,130,141,255}:Color{98,115,129,255},0,2);
    Vector3 corners[]={d.a,d.b,d.c,d.d};
    for(int i=0;i<4;++i) {
        Vector3 a=corners[i],b=corners[(i+1)%4];
        Vector3 lo{a.x,a.y,0},hi{b.x,b.y,0};
        if(a.z>0) g.tri(lo,b,a,iron);
        if(b.z>0) g.tri(lo,hi,b,iron);
        if (i%2==0) {
            g.beam(a+Z*.003f,b+Z*.003f,.045f,.008f,carbon);
            g.beam(a+Z*.01f,b+Z*.01f,.017f,.003f,gold,.56f);
            if (!slope) {
                g.beam(a-Z*.092f,b-Z*.092f,.007f,.064f,carbon);
                for (int j=1;j<10;++j)
                    g.box(Vector3Lerp(a,b,j*.1f)-Z*.237f,{.031f,.011f,.411f},steel);
            }
        }
    }
    Vector3 p=(d.a+d.c)*.5f;
    if (slope) {
        for(int i=1;i<13;++i) {
            auto a=Vector3Lerp(d.a,d.b,i/13.f)+Z*.003f;
            auto b=Vector3Lerp(d.d,d.c,i/13.f)+Z*.003f;
            g.beam(a+Y*.09f,b-Y*.09f,.015f,.004f,iron);
        }
        for (float j : {.28f,.59f}) {
            auto c=(d.a.z<d.b.z ? Vector3Lerp(d.a,d.b,j) : Vector3Lerp(d.b,d.a,j))+Y*((d.d.y-d.a.y)/2)+Z*.012f;
            for(float s : {-1.f,1.f})
                g.beam(c+Y*(s*.27f),c+Vector3{d.a.z<d.b.z?.162f:-.162f,0,.081f},.06f,.008f,pearl);
        }
    } else {
        g.ring(p+Z*.004f,.706f,.021f,line);
        g.ring(p+Z*.005f,.57f,.009f,line);
        for (int i=0;i<12;++i) {
            Vector3 v{std::cos(i*PI/6),std::sin(i*PI/6),0};
            g.beam(p+v*.658f+Z*.006f,p+v*(i%3?.738f:.837f)+Z*.006f,.028f,.007f,i%3?line:gold);
        }
        for (float s : {-1.f,1.f}) for(int i=0;i<3;++i) {
            auto q=p+Vector3{s*(.058f+i*.125f),0,.008f};
            g.beam(q-Y*.19f-X*.073f,q+Y*.19f+X*.073f,.062f,.004f,i==0?pearl:steel);
        }
    }
}

void tunnel(Shape& g,Shape& roof,const Deck& d) {
    // 核心只限制净空，没有不可穿越的侧墙。顶梁底面等于净空。
    float x=(d.a.x+d.c.x)*.5f,y=(d.a.y+d.c.y)*.5f;
    float w=d.c.x-d.a.x,h=d.c.y-d.a.y,z=d.ceiling;
    for(float s : {-1.f,1.f}) {
        float edge=y+s*h*.5f;
        g.box({x,edge,.009f},{w,.037f,.012f},ochre);
        g.box({x+s*w*.5f,y,.008f},{.023f,h,.01f},line);
        roof.box({x,edge-.034f*s,z+.049f},{w,.068f,.098f},steel);
        roof.box({x,edge,z+.046f},{w,.006f,.042f},carbon);
        // 顶盖的四个窄角撑是可隐藏的视觉标识，隧道侧面保持通透。
        for(float k : {-1.f,1.f}) {
            Vector3 corner{x+k*(w*.5f-.044f),edge-.032f*s,0};
            roof.box(corner+Z*(z*.5f),{.064f,.053f,z},iron);
            roof.box(corner+Z*.067f,{.086f,.065f,.134f},ochre);
            roof.box(corner+Z*(z-.095f)+Y*(.027f*s),{.029f,.008f,.144f},pearl,.80f);
        }
        for(int j=0;j<3;++j)
            roof.box({x+(j-1)*.96f,edge+.004f*s,z+.049f},{.61f,.009f,.018f},pearl,.88f);
        for (int i=0;i<9;++i) {
            float u=d.a.x+.165f+i*.33f;
            g.box({u,edge-s*.114f,.005f},{.156f,.047f,.008f},line);
        }
        // 场地标线引导观察入口，不表示车辆一定可以穿过。
        for(float t : {0.f,.17f}) for(float a : {-1.f,1.f}) {
            Vector3 tip{x+s*(w*.5f+.106f+t),y,.009f};
            g.beam(tip,tip+Vector3{s*.085f,a*.12f,0},.027f,.005f,line);
        }
    }
    for(int i=0;i<=4;++i) {
        float u=d.a.x+.061f+(w-.122f)*i/4;
        roof.plate({u,y,z+.052f},{.121f,h,.104f},.024f,i==0||i==4?ochre:iron);
        roof.box({u,y,z+.105f},{.043f,h*.76f,.004f},carbon);
        if (i>0) {
            float s=i%2?1.f:-1.f;
            roof.beam({u-.69f,y-s*.533f,z+.061f},{u,y+s*.533f,z+.061f},.055f,.052f,steel);
        }
    }
}

Shape beacon(int team) {
    Shape g;
    const Color c=paint(team),e=lightColor(team);
    g.tube({0,0,.006f},{0,0,.073f},.465f,carbon,12);
    g.tube({0,0,.072f},{0,0,.144f},.397f,steel,12);
    g.tube({0,0,.143f},{0,0,.181f},.331f,c,12);
    g.tube({0,0,.18f},{0,0,.726f},.214f,ink,12);
    for(int i=0;i<7;++i) {
        float z=.236f+i*.064f;
        g.tube({0,0,z},{0,0,z+.037f},.225f,e,12,.8f);
    }
    for(float s : {-1.f,1.f}) for(float k : {-1.f,1.f}) {
        g.beam({.25f*s,.25f*k,.115f},{.159f*s,.159f*k,.708f},.12f,.115f,c);
    }
    g.plate({0,0,.756f},{.521f,.521f,.115f},.102f,iron);
    g.plate({0,0,.823f},{.445f,.445f,.061f},.092f,c);
    g.ring({0,0,.855f},.16f,.04f,e,1);
    g.tube({0,0,.855f},{0,0,.877f},.071f,pearl,12,.85f);
    g.ring({0,0,.074f},.436f,.013f,e,.86f,12);
    for(int i=0;i<4;++i) {
        Vector3 u{std::cos(i*PI/2),std::sin(i*PI/2),0};
        Vector3 v=cross(Z,u);
        g.block(u*.266f+Z*.756f,v*.084f,u*.01f,Z*.027f,ink);
        g.block(u*.279f+Z*.756f,v*.055f,u*.004f,Z*.011f,e,.90f);
        for(float k:{-1.f,1.f}) {
            auto pin=u*.183f+v*(k*.128f);
            g.tube(pin+Z*.854f,pin+Z*.858f,.011f,steel,6);
        }
    }
    return g;
}
}
void buildArena(const Field& field,Shape& floor,Shape& roof) {
    boundary(floor,field.length,field.width);
    for (const auto& zone : field.zones) supply(floor,zone);
    int index=0;
    for (const auto& b : field.walls) barricade(floor,b,index++);
    for (const auto& d : field.decks)
        if (d.kind==TerrainType::Tunnel) tunnel(floor,roof,d);
        else raised(floor,d);
}
Shape buildBase(int team) { return beacon(team); }
}
