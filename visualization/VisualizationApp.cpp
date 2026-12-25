#include "VisualizationApp.h"
#include <rlgl.h>
#include <algorithm>
#include <chrono>
#include <stdexcept>

namespace rm {
VisualizationApp::VisualizationApp(std::ostream& out,const std::string& assets)
    : record(out),match(std::make_unique<Match>(out)),field(match->map()),metal(assets,field),
      scene(field),bots(*match,metal),hud(assets) {
    input.reset(*match);
}

void VisualizationApp::tick(float dt) {
    // 重新开局时替换整组借用关系，静态场景和模型缓存不持有上一局的对象地址。
    if(input.restart && match->phase()==Phase::Finished) {
        match=std::make_unique<Match>(record);
        input.reset(*match);
        effects={};
        animating=false;
        needsShadow=true;
    }
    if(match->phase()==Phase::Replay) {
        if(!animating) { effects.start(*match); animating=true; }
        effects.tick(dt);
        if(effects.done()) {
            match->finishReplay();
            input.next(*match);
            animating=false;
        }
    }
}

void VisualizationApp::render(const std::string& capture) {
    ui=Layout{};
    Frame frame=effects.sample(*match);
    const Camera3D camera=input.camera.camera();
    input.prepare(*match,frame,ui);
    BeginDrawing();
    // 相机和鼠标移动时复用阴影，只有车体、基地或隧道顶盖变化才重新渲染。
    if (animating || needsShadow || input.roof!=previousRoof) {
        metal.beginShadows();
        scene.draw(metal,*match,frame,-1,input.roof,false);
        bots.draw(metal,frame);
        metal.endShadows();
        previousRoof=input.roof;
        needsShadow=animating;
    }
    hud.background(ui);
    BeginMode3D(camera);
    metal.view(camera.position);
    scene.draw(metal,*match,frame,match->planning()?input.selected:-1,input.roof,match->planning());
    bots.draw(metal,frame);
    effects.draw(*match,frame);
    if(input.debug) scene.debug(*match,field);
    EndMode3D();
    hud.draw(*match,field,frame,input,bots);
    if(!capture.empty()) {
        // 在交换缓冲前读取当前帧，避免驱动返回上一帧或空白的后台缓冲。
        rlDrawRenderBatchActive();
        Image image=LoadImageFromScreen();
        bool ok=IsImageValid(image) && image.width==GetScreenWidth() &&
                image.height==GetScreenHeight() && ExportImage(image,capture.c_str());
        if(image.data) UnloadImage(image);
        if (!ok) { EndDrawing(); throw std::runtime_error("Capture failed: "+capture); }
    }
    EndDrawing();
}
void VisualizationApp::run(bool demo) {
    int frames=0;
    while(!WindowShouldClose() && (!demo || frames<180)) {
        const float dt=std::min(.08f,GetFrameTime());
        ui=Layout{};
        input.update(*match,field,ui,dt);
        tick(dt);
        std::string name;
        if (IsKeyPressed(KEY_F12)) {
            auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(
                 std::chrono::system_clock::now().time_since_epoch()).count();
            name="rm-"+std::to_string(ms)+".png";
        }
        render(name);
        ++frames;
    }
    // 正常关闭窗口不算完赛。cancel() 只对未裁决的对局写一次中断回合与阶段。
    match->cancel();
    if (demo) std::cout<<"Demo frames="<<frames<<" FPS="<<GetFPS()<<'\n';
}
}
