#ifndef RM_VIS_CAMERA_H
#define RM_VIS_CAMERA_H
#include "Field.h"
namespace rm {
// 窗口缩放只改变像素密度，默认视野按场地宽度与可用高度共同约束。
class CameraController {
    Vector3 target{6,0,-4};
    float yaw=0, tilt=51, zoom=1;
public:
    void reset();
    void focus(Position p);
    void pan(Vector2 delta);
    void update(float dt, bool overField);
    Camera3D camera() const;
};
}
#endif
