#include "Robots.h"
#include <cmath>

namespace rm {
namespace {
constexpr Color rubber{17,22,28,255}, composite{43,53,66,255}, copper{209,109,53,255};
constexpr Color lens{83,226,232,255};

void wheel(Shape& g,Vector3 p,float r,float half,float side,float hand,int team) {
    // 内侧无刷电机、双侧轮毂以及交错安装的斜辊，前后轮的旋向相反。
    auto ax=[&](float a,float b,float k,Color c) {
        g.tube(p+Y*(a*side),p+Y*(b*side),k*r,c,20);
    };
    ax(-half-.064f,-half,.42f,iron);
    ax(-half-.043f,-half-.028f,.44f,copper);
    ax(-half,half,.66f,carbon);
    ax(half,half+.007f,.58f,steel);
    ax(half+.007f,half+.011f,.45f,ink);
    ax(half+.011f,half+.020f,.24f,paint(team));
    ax(half+.020f,half+.023f,.12f,pearl);
    for(int i=0;i<10;++i) {
        const float a=i*PI/5.f;
        const Vector3 radial{std::cos(a),0,std::sin(a)};
        const Vector3 along{-radial.z,0,radial.x};
        Vector3 q=p+radial*(r*.78f);
        Vector3 d=Y*(half*.92f)+along*(hand*half*.76f);
        g.tube(q-d,q+d,r*.138f,rubber,8);
        g.tube(q-d*.72f,q+d*.72f,r*.184f,composite,10);
        g.tube(q-d*.40f,q+d*.40f,r*.19f,rubber,8);
        if (i%2==0) {
            const Vector3 bolt=p+radial*(r*.36f)+Y*((half+.011f)*side);
            g.tube(bolt,bolt+Y*(.005f*side),.006f,pearl,6);
        }
    }
}

void armor(Shape& g,Vector3 center,Vector3 out,int team,int number) {
    // 竞赛辨识板：黑底、白色编号、双竖灯和上缘保护条。
    Vector3 u=cross(Z,out);
    auto slab=[&](float x,float z,float depth,float w,float h,float t,Color c,float light=0.f) {
        g.block(center+u*x+Z*z+out*depth,u*(w*.5f),out*(t*.5f),Z*(h*.5f),c,light);
    };
    slab(0,0,0,.239f,.136f,.024f,iron);
    slab(0,0,.015f,.222f,.12f,.008f,ink);
    slab(0,.066f,.013f,.184f,.009f,.018f,pearl);
    for (float k : {-1.f,1.f}) {
        slab(.093f*k,0,.021f,.027f,.115f,.007f,paint(team));
        slab(.093f*k,0,.026f,.014f,.102f,.004f,teamColor(team),1);
        slab(.093f*k,0,.029f,.006f,.085f,.003f,lightColor(team),1);
    }
    for(float s : {-1.f,1.f}) for(float k : {-1.f,1.f}) {
        Vector3 p=center+u*(s*.065f)+Z*(k*.044f)+out*.019f;
        g.tube(p,p+out*.003f,.004f,steel,6);
    }
    if(number==1) slab(0,0,.021f,.014f,.084f,.005f,pearl,.45f);
    else {
        for(float z : {-.038f,0.f,.038f}) slab(0,z,.021f,.05f,.011f,.004f,pearl,.45f);
        slab(.020f,.018f,.021f,.011f,.038f,.004f,pearl,.45f);
        slab(number==2?-.020f:.020f,-.018f,.021f,.011f,.038f,.004f,pearl,.45f);
    }
}

void chassis(Shape& g,int team,int id,float length,float width,float radius) {
    const float half=radius*.43f;
    const float front=length*.5f, flank=width*.5f;
    const float rail=flank-2*half-.038f;
    g.plate({0,0,.115f},{length*.74f,rail*1.94f,.10f},.043f,carbon);
    g.plate({0,0,.198f},{length*.80f,rail*2,.085f},.062f,iron);
    g.plate({0,0,.244f},{length*.79f,rail*1.94f,.017f},.045f,ink);
    for (float s : {-1.f,1.f}) {
        const float axle=front-radius-.01f;
        g.box({0,s*rail,.19f},{length*.77f,.032f,.052f},steel);
        g.box({0,s*rail,.222f},{length*.75f,.033f,.012f},paint(team));
        for(float f : {-1.f,1.f}) {
            wheel(g,{axle*f,(flank-half-.023f)*s,radius*.98f},radius,half,s,f*s,team);
            // 悬架连杆和电机固定耳。
            g.beam({axle*.50f*f,s*rail,.225f},{axle*f,s*(rail+.03f),radius},.026f,.03f,pearl);
            g.beam({axle*1.21f*f,s*rail,.198f},{axle*f,s*(rail+.03f),radius},.021f,.022f,steel);
            g.tube({axle*f,s*rail,.241f},{axle*f,s*rail,.25f},.013f,pearl,8);
            // 顶板固定座和前后轮的横向线槽。
            g.box({.66f*axle*f,s*(rail-.028f),.259f},{.091f,.047f,.015f},iron);
            for(float k : {-1.f,1.f}) {
                const Vector3 pin{.66f*axle*f+.029f*k,s*(rail-.028f),.261f};
                g.tube(pin,pin+Z*.009f,.007f,steel,6);
            }
        }
        g.box({0,(flank-.087f)*s,.185f},{.215f,.141f,.062f},carbon);
        g.box({(front-.076f)*s,0,.166f},{.119f,.21f,.059f},carbon);
        armor(g,{0,(flank-.03f)*s,.197f},Y*s,team,id);
        armor(g,{(front-.03f)*s,0,.176f},X*s,team,id);
    }
}

void optic(Shape& g,Vector3 p,float r) {
    g.box(p,{r*2.2f,r*2.45f,r*2.25f},ink);
    g.tube(p+X*r,p+X*(r*1.48f),r,steel);
    g.tube(p+X*(r*1.48f),p+X*(r*1.8f),r*.84f,ink);
    g.tube(p+X*(r*1.8f),p+X*(r*1.84f),r*.65f,lens,16,.85f);
    g.tube(p+X*(r*1.84f),p+X*(r*1.87f),r*.42f,Color{24,74,100,255},16);
    auto reflection=p+X*(r*1.87f)+Y*(r*.18f)+Z*(r*.24f);
    g.tube(reflection,reflection+X*.001f,r*.17f,pearl,10,.92f);
}
void launcher(Shape& g,Vector3 p,float length,float r, int team) {
    // 前段为短护筒及摩擦轮壳，背部连接供弹机构。
    g.tube(p,p+X*(length*.82f),r,carbon,16);
    g.tube(p+X*(length*.25f),p+X*(length*.68f),r*1.22f,steel);
    for (int i=0;i<4;++i) {
        const Vector3 a=p+X*((.27f+i*.10f)*length);
        g.tube(a,a+X*.008f,r*1.26f,iron);
    }
    g.tube(p+X*(length*.78f),p+X*(length*.94f),r*1.23f,paint(team));
    g.tube(p+X*(length*.94f),p+X*length,r*1.23f,pearl);
    g.tube(p+X*length,p+X*(length+.002f),r*.81f,ink);
}
void bearing(Shape& g,float z,float radius,int team) {
    g.tube({0,0,z},{0,0,z+.035f},radius,iron,24);
    g.tube({0,0,z+.035f},{0,0,z+.054f},radius*.94f,paint(team),24);
    g.tube({0,0,z+.054f},{0,0,z+.080f},radius*.86f,ink,24);
    g.ring({0,0,z+.081f},radius*.77f,.008f,steel);
}
void infantry(Shape& g,int team) {
    chassis(g,team,2,.70f,.60f,.111f);
    bearing(g,.247f,.135f,team);
    // 开放式双侧云台支架，能看到两侧俯仰电机、弹仓和相机。
    g.plate({-.178f,0,.346f},{.194f,.285f,.165f},.036f,composite);
    g.plate({-.181f,0,.433f},{.19f,.28f,.023f},.03f,paint(team));
    g.plate({-.182f,0,.452f},{.118f,.162f,.015f},.02f,carbon);
    for(int i=-2;i<=2;++i) g.box({-.178f,i*.026f,.461f},{.085f,.009f,.004f},steel);
    for(float s : {-1.f,1.f}) {
        g.beam({-.094f,.119f*s,.291f},{.047f,.119f*s,.484f},.031f,.052f,pearl);
        g.beam({.115f,.119f*s,.294f},{.047f,.119f*s,.484f},.034f,.035f,iron);
        g.tube({.046f,.067f*s,.466f},{.046f,.159f*s,.466f},.061f,carbon,20);
        g.tube({.046f,.158f*s,.466f},{.046f,.168f*s,.466f},.052f,steel,20);
        g.tube({.046f,.168f*s,.466f},{.046f,.173f*s,.466f},.035f,paint(team));
        g.plate({.139f,.06f*s,.466f},{.190f,.083f,.106f},.025f,paint(team));
        g.box({.155f,.061f*s,.521f},{.095f,.018f,.007f},pearl);
    }
    g.plate({.04f,0,.476f},{.235f,.169f,.09f},.021f,iron);
    g.plate({.179f,0,.27f},{.127f,.172f,.029f},.021f,iron);
    for(int i=-2;i<=2;++i)
        g.box({.18f,i*.026f,.286f},{.082f,.014f,.005f},ink);
    for(float s : {-1.f,1.f}) {
        // 外露的供电线束、紧固件与前端状态灯。
        Vector3 anchor={-.16f,.143f*s,.315f};
        Vector3 bend={-.113f,.168f*s,.361f};
        Vector3 end={.017f,.142f*s,.438f};
        g.tube(anchor,bend,.0065f,copper,8);
        g.tube(bend,end,.0065f,copper,8);
        g.box({.251f,.079f*s,.25f},{.025f,.04f,.014f},lightColor(team),.85f);
        g.tube({.046f,.173f*s,.466f},{.046f,.178f*s,.466f},.016f,ink);
        for(int i=0;i<4;++i) {
            Vector3 p{.046f+std::cos(i*PI/2)*.043f,.168f*s,.466f+std::sin(i*PI/2)*.043f};
            g.tube(p,p+Y*(s*.003f),.0045f,pearl,6);
        }
    }
    g.box({.073f,0,.531f},{.14f,.110f,.024f},carbon);
    optic(g,{.113f,0,.57f},.027f);
    launcher(g,{.152f,0,.457f},.193f,.031f,team);
    g.tube({-.253f,.091f,.44f},{-.253f,.091f,.582f},.006f,ink,8);
    g.box({-.253f,.091f,.588f},{.019f,.019f,.024f},teamColor(team),1);
}
void heavy(Shape& g,int team) {
    chassis(g,team,1,.9f,.8f,.141f);
    // 重装的宽肩、分层防护和加厚轮罩，保留竞技机器人四面识别板。
    for(float s : {-1.f,1.f}) {
        g.plate({0,.282f*s,.307f},{.80f,.201f,.081f},.052f,composite,0,.015f);
        g.plate({-.018f,.282f*s,.361f},{.773f,.183f,.074f},.042f,paint(team),0,.013f);
        g.plate({-.187f,.282f*s,.405f},{.265f,.134f,.024f},.024f,ink);
        for(int i=0;i<7;++i)
            g.box({-.289f+.034f*i,.282f*s,.422f},{.012f,.101f,.012f},steel);
        g.beam({.069f,.277f*s,.40f},{.292f,.277f*s,.40f},.048f,.005f,pearl);
        g.box({.37f,.278f*s,.323f},{.074f,.083f,.017f},lightColor(team),1);
        g.beam({.299f,.197f*s,.33f},{.409f,.119f*s,.248f},.06f,.056f,steel);
    }
    g.plate({-.065f,0,.309f},{.665f,.476f,.115f},.069f,iron);
    bearing(g,.36f,.222f,team);
    g.plate({-.082f,0,.51f},{.505f,.397f,.165f},.075f,carbon,0,.021f);
    for(float s : {-1.f,1.f}) {
        g.plate({-.093f,.183f*s,.545f},{.44f,.118f,.16f},.039f,paint(team),0,.014f);
        g.tube({.017f,.213f*s,.523f},{.017f,.255f*s,.523f},.078f,steel,20);
        g.tube({.017f,.255f*s,.523f},{.017f,.261f*s,.523f},.057f,ink,20);
        g.tube({.017f,.261f*s,.523f},{.017f,.265f*s,.523f},.037f,copper);
        g.box({-.115f,.18f*s,.627f},{.237f,.022f,.004f},teamColor(team),.7f);
        g.beam({.095f,.148f*s,.458f},{.226f,.117f*s,.535f},.057f,.078f,pearl);
        g.tube({-.25f,.052f*s,.61f},{-.25f,.052f*s,.683f},.04f,iron);
        g.tube({-.25f,.052f*s,.683f},{-.25f,.052f*s,.691f},.032f,carbon);
        g.tube({-.25f,.052f*s,.691f},{-.25f,.052f*s,.695f},.019f,ink);
        for(int i=0;i<4;++i) {
            const Vector3 a{-.295f+i*.031f,.243f*s,.527f};
            g.beam(a,a+Vector3{.026f,0,.058f},.012f,.008f,ink);
        }
        g.box({.012f,.279f*s,.403f},{.039f,.049f,.007f},gold);
    }
    g.plate({-.067f,0,.601f},{.312f,.234f,.067f},.044f,steel);
    g.plate({.073f,0,.647f},{.192f,.20f,.071f},.025f,paint(team));
    optic(g,{.147f,-.046f,.659f},.033f);
    optic(g,{.15f,.043f,.659f},.026f);
    launcher(g,{.128f,0,.52f},.32f,.067f,team);
}
void sentry(Shape& g,int team) {
    chassis(g,team,3,.80f,.80f,.11f);
    g.plate({-.05f,0,.286f},{.53f,.49f,.088f},.108f,composite);
    bearing(g,.32f,.146f,team);
    // 高位双头观测架、左右独立云台与中心激光雷达，线束从背部返回底盘。
    g.box({0,0,.404f},{.144f,.576f,.052f},steel);
    for (float s : {-1.f,1.f}) {
        g.plate({-.068f,s*.213f,.325f},{.359f,.145f,.08f},.04f,paint(team));
        g.beam({-.17f,s*.156f,.301f},{0,s*.26f,.401f},.033f,.042f,pearl);
        g.tube({0,s*.238f,.421f},{0,s*.238f,.471f},.096f,ink,20);
        g.plate({-.025f,s*.238f,.512f},{.278f,.177f,.119f},.036f,paint(team));
        g.plate({-.049f,s*.238f,.578f},{.177f,.17f,.024f},.022f,pearl);
        for(int j=0;j<4;++j)
            g.box({-.1f+j*.025f,s*.238f,.592f},{.012f,.095f,.005f},iron);
        g.box({.145f,s*.171f,.256f},{.117f,.11f,.042f},iron);
        optic(g,{.215f,s*.171f,.268f},.022f);
        g.tube({-.02f,s*.317f,.512f},{-.02f,s*.35f,.512f},.053f,carbon);
        g.tube({-.02f,s*.35f,.512f},{-.02f,s*.355f,.512f},.036f,steel);
        optic(g,{.091f,.238f*s,.583f},.03f);
        launcher(g,{.104f,.238f*s,.501f},.191f,.029f,team);
        g.tube({-.14f,s*.24f,.506f},{-.238f,s*.20f,.448f},.012f,gold,8);
        g.tube({-.238f,s*.20f,.448f},{-.21f,s*.112f,.321f},.012f,gold,8);
        g.tube({-.218f,s*.104f,.32f},{-.218f,s*.104f,.53f},.005f,carbon,8);
    }
    g.tube({0,0,.43f},{0,0,.564f},.058f,iron);
    g.tube({0,0,.535f},{0,0,.643f},.09f,ink,24);
    g.tube({0,0,.566f},{0,0,.594f},.092f,lens,24,.83f);
    g.tube({0,0,.619f},{0,0,.65f},.099f,pearl,24);
    g.ring({0,0,.651f},.077f,.012f,iron);
    for(int i=0;i<8;++i) {
        Vector3 a{.085f*std::cos(i*PI/4),.085f*std::sin(i*PI/4),.65f};
        g.tube(a,a+Z*.003f,.006f,carbon,6);
    }
}
}
Shape buildRobot(const Robot& r,int team) {
    Shape g;
    if (r.getRobotType()=="Heavy") heavy(g,team);
    else if (r.getRobotType()=="Sentry") sentry(g,team);
    else infantry(g,team);
    g.fit({r.getRobotLength()*mm,r.getRobotWidth()*mm,r.getRobotHeight()*mm});
    return g;
}
}
