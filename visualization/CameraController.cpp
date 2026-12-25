#include "CameraController.h"
#include <algorithm>
#include <cmath>
namespace rm {
void CameraController::reset() { *this = CameraController{}; }
void CameraController::focus(Position p) {
    target = point(p) + Vector3{0,.29f,0};
    zoom = 5.f;
    tilt = 26.f;
    yaw = .87f;
}
void CameraController::pan(Vector2 delta) {
    target.x += delta.x*std::cos(yaw) + delta.y*std::sin(yaw);
    target.z += -delta.x*std::sin(yaw) + delta.y*std::cos(yaw);
    target.x = std::clamp(target.x,0.f,12.f);
    target.z = std::clamp(target.z,-8.f,0.f);
}
void CameraController::update(float dt, bool overField) {
    const Vector2 drag = GetMouseDelta();
    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        yaw -= drag.x*.006f;
        tilt = std::clamp(tilt + drag.y*.25f,18.f,83.f);
    }
    if (overField) zoom = std::clamp(zoom*std::pow(1.14f,GetMouseWheelMove()),.65f,8.f);
    if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE))
        pan({-drag.x*.014f/zoom, -drag.y*.014f/zoom/std::sin(tilt*DEG2RAD)});
    pan(Vector2{float(IsKeyDown(KEY_D)-IsKeyDown(KEY_A)),
                float(IsKeyDown(KEY_S)-IsKeyDown(KEY_W))}*(dt*6.f/zoom));
}
Camera3D CameraController::camera() const {
    const float elevation = tilt*DEG2RAD;
    const Vector3 forward{std::sin(yaw)*std::cos(elevation),std::sin(elevation),
                          std::cos(yaw)*std::cos(elevation)};
    const Vector3 up{-std::sin(yaw)*std::sin(elevation),std::cos(elevation),
                     -std::cos(yaw)*std::sin(elevation)};
    const float aspect = GetScreenWidth()/float(std::max(GetScreenHeight(),1));
    // 适度透视，近侧边界仍留在两列机组卡片之间。
    const float height = std::max(11.12f,19.78f/aspect)/zoom;
    constexpr float fov = 22.f;
    const float dist = height/(2*std::tan(fov*.5f*DEG2RAD));
    const Vector3 aim = target - up*(height*.082f);
    return {aim + forward*dist,aim,up,fov,CAMERA_PERSPECTIVE};
}
}
