#include <raylib.h>

#include <iostream>
#include <string_view>

// A graphics check only: a camera, a grid and a cube, with no game logic.
int main(int argc, char* argv[])
{
    const bool smoke = argc == 2 && std::string_view(argv[1]) == "--smoke";
    const bool demo = argc == 2 && std::string_view(argv[1]) == "--demo";
    if (argc > 1 && !smoke && !demo) {
        std::cerr << "Usage: raylib_environment_check [--smoke|--demo]\n";
        return 2;
    }

    if (smoke) SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(800, 450, "RoboMaster - Raylib environment check");
    if (!IsWindowReady()) {
        std::cerr << "FAIL: could not create a graphics window\n";
        return 1;
    }
    SetTargetFPS(60);

    const Camera3D camera{
        {6.0f, 5.0f, 6.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f},
        45.0f, CAMERA_PERSPECTIVE
    };
    int frames = 0;
    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(Color{24, 30, 40, 255});
        BeginMode3D(camera);
        DrawGrid(12, 1.0f);
        DrawCube(Vector3{0.0f, 1.0f, 0.0f}, 2.0f, 2.0f, 2.0f, RED);
        DrawCubeWires(Vector3{0.0f, 1.0f, 0.0f}, 2.0f, 2.0f, 2.0f, MAROON);
        EndMode3D();
        DrawText("C++17 + MSYS2 UCRT64 + raylib " RAYLIB_VERSION, 24, 24, 22, RAYWHITE);
        DrawText("Environment check only | ESC to close", 24, 405, 18, LIGHTGRAY);
        EndDrawing();
        ++frames;
        if ((smoke && frames >= 10) || (demo && frames >= 180)) break;
    }

    bool passed = frames > 0;
    if (smoke) {
        Image frame = LoadImageFromScreen();
        passed = frames >= 10 && IsImageValid(frame);
        if (passed) {
            // Read back the GPU output: a successful process exit alone is insufficient.
            int redPixels = 0;
            for (int y = 0; y < frame.height; y += 2) {
                for (int x = 0; x < frame.width; x += 2) {
                    const Color pixel = GetImageColor(frame, x, y);
                    if (pixel.r > 150 && pixel.g < 100 && pixel.b < 100) ++redPixels;
                }
            }
            passed = redPixels > 100 && ExportImage(frame, "raylib-smoke.png");
            std::cout << "Rendered red pixel samples: " << redPixels << '\n';
        }
        if (frame.data != nullptr) UnloadImage(frame);
    }

    CloseWindow();
    std::cout << (passed ? "PASS" : "FAIL") << ": raylib " RAYLIB_VERSION
              << " 3D rendering; frames=" << frames << '\n';
    return passed ? 0 : 1;
}
