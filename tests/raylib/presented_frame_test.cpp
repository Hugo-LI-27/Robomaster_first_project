// 此项必须使用可见窗口和 OpenGL。运行目录为临时目录，参数为构建后的 assets 路径。
// 链接正式版的渲染、输入与核心对象，排除 main 和 VisualCheck。
#include "VisualizationApp.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define NOUSER
#define NOGDI
#endif
#include <GL/gl.h>
#include <iostream>
#include <sstream>
#include <vector>

namespace {
Color readPixel(GLenum buffer) {
    GLint previous = 0;
    glGetIntegerv(GL_READ_BUFFER, &previous);
    glReadBuffer(buffer);
    Color pixel{};
    glReadPixels(GetRenderWidth()/2, GetRenderHeight()/2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, &pixel);
    glReadBuffer(previous);
    return pixel;
}

bool checkControl() {
    // 用相同上下文显示与项目无关的固定色。只有对照读数可靠时才能把前缓冲异常归因于项目。
    const Color expected{43, 96, 153, 255};
    Color back{}, front{};
    for (int i = 0; i < 10; ++i) {
        BeginDrawing();
        ClearBackground(expected);
        back = readPixel(GL_BACK);
        EndDrawing();
        glFinish();
        front = readPixel(GL_FRONT);
    }
    auto rgb = [](Color c) {
        return std::to_string(c.r) + "," + std::to_string(c.g) + "," + std::to_string(c.b);
    };
    std::cout << "Control RGB " << rgb(expected) << " back=" << rgb(back)
              << " front=" << rgb(front) << " focused=" << IsWindowFocused() << '\n';
    return glGetError() == GL_NO_ERROR && rgb(back) == rgb(expected) && rgb(front) == rgb(expected);
}

bool checkPresentedFrame() {
    // EndDrawing 已经完成缓冲交换。单独检查前缓冲，不把交换前的 F12 当成显示证据。
    const int w = GetRenderWidth();
    const int h = GetRenderHeight();
    if (w < 1 || h < 1) return false;
    std::vector<Color> pixels(w * h);
    GLint previous = 0;
    glGetIntegerv(GL_READ_BUFFER, &previous);
    glReadBuffer(GL_FRONT);
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
    glReadBuffer(previous);
    const auto error = glGetError();
    if (error != GL_NO_ERROR) {
        std::cerr << "OpenGL read error " << error << '\n';
        return false;
    }
    // OpenGL 从左下角起算，按图像行序保存本次独立读数。
    for (int y = 0; y < h / 2; ++y) {
        for (int x = 0; x < w; ++x) std::swap(pixels[y*w + x], pixels[(h-1-y)*w + x]);
    }
    int blue = 0, red = 0, bright = 0, dark = 0;
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            auto& c = pixels[y*w + x];
            c.a = 255;
            if (y < h/8 || y > h*3/4 || x < w/6 || x > w*5/6) continue;
            if (x < w/2 && c.b > 160 && c.b > c.r + 60) ++blue;
            if (x > w/2 && c.r > 160 && c.r > c.b + 60) ++red;
            if (c.r > 130 && c.g > 130 && c.b > 130) ++bright;
            if (c.r < 65 && c.g < 65 && c.b < 65) ++dark;
        }
    }
    std::cout << "GL_FRONT " << w << "x" << h << " blue=" << blue << " red=" << red
              << " bright=" << bright << " dark=" << dark << '\n';
    Image result{pixels.data(), w, h, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    return ExportImage(result, "presented.png") && blue > 300 && red > 300 && bright > 500 && dark > 500;
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "RM / Presentation check");
    if (!IsWindowReady()) return 2;
    SetExitKey(KEY_NULL);
    SetWindowMinSize(1120, 630);
    SetTargetFPS(60);
    int rc = 1;
    try {
        std::ostringstream log;
        rm::VisualizationApp app(log, std::string(argv[1]) + "/");
        app.run(true);
        if (!WindowShouldClose()) {
            const bool scene = checkPresentedFrame();
            const bool control = checkControl();
            if (!control) std::cerr << "Control failed: GL_FRONT verification is inconclusive.\n";
            if (scene && control) rc = 0;
        }
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
    }
    CloseWindow();
    return rc;
}
