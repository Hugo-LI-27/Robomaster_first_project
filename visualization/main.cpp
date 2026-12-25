#include "VisualizationApp.h"
#include <fstream>
#include <iostream>
#include <stdexcept>

// Raylib 与控制台共用核心对象文件；从不调用原 main 或写入源码目录。
int main(int argc,char** argv) {
    const std::string arg=argc>1?argv[1]:"";
    bool verify=false;
#ifdef RM_VERIFY
    verify=arg=="--verify";
#endif
    if(argc>2 || (!arg.empty() && arg!="--demo" && !verify)) return 2;
    std::ofstream log(verify?"verification_records.txt":arg=="--demo"?"demo_records.txt":"battle_records.txt",
                      std::ios::app);
    if(!log) { std::cerr<<"Cannot append match record\n"; return 1; }
    // 在本机 Intel 驱动上，窗口的 4 倍 MSAA 可能让桌面只显示背景，
    // 即便交换前读回的图像完整。正式窗口和测试窗口统一使用单采样。
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | (verify?int(FLAG_WINDOW_HIDDEN):0));
    InitWindow(1280,720,"RM / Tactical Command");
    if(!IsWindowReady()) return 1;
    SetExitKey(KEY_NULL);
    SetWindowMinSize(1120,630);
    SetTargetFPS(verify ? 0 : 60);
    int rc=0;
    try {
        rm::VisualizationApp app(log,std::string(GetApplicationDirectory())+"assets/");
#ifdef RM_VERIFY
        if(verify) app.verify();
        else
#endif
        app.run(arg=="--demo");
        if(!log.good()) rc=1;
    } catch(const std::exception& e) {
        std::cerr<<"RM command: "<<e.what()<<'\n';
        rc=1;
    }
    CloseWindow();
    return rc;
}
