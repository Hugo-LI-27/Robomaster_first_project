#ifndef RM_VIS_APP_H
#define RM_VIS_APP_H
#include "BattleHUD.h"
#include "SceneRenderer.h"
#include <memory>

namespace rm {
// 窗口在 main 中创建和销毁，确保所有 GPU 资源先于 OpenGL 上下文释放。
class VisualizationApp {
    std::ostream& record;
    std::unique_ptr<Match> match;
    Field field;
    Metal metal;
    SceneRenderer scene;
    RobotRenderer bots;
    BattleHUD hud;
    EffectsRenderer effects;
    InputController input;
    Layout ui;
    bool animating=false;
    bool needsShadow=true, previousRoof=true;
    void tick(float dt);
    void render(const std::string& capture="");
public:
    VisualizationApp(std::ostream& output,const std::string& assets);
    void run(bool demo);
#ifdef RM_VERIFY
    void verify();
#endif
};
}
#endif
