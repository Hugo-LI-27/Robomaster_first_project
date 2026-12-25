#ifndef RM_VIS_HUD_H
#define RM_VIS_HUD_H
#include "InputController.h"
#include "RobotRenderer.h"
namespace rm {
// 绘制使用与输入控制器相同的逻辑坐标。数值来自比赛与当前回放帧。
class BattleHUD {
    Font font{}, digits{};
    Layout ui;
    void rect(Rectangle r,Color c,float radius=0) const;
    void line(Vector2 a,Vector2 b,float thick,Color c) const;
    void dot(Vector2 p,float r,Color c) const;
    void ring(Vector2 p,float r,float width,Color c) const;
    void text(const std::string& value,float x,float y,float size,Color c,
              float align=0,float maxWidth=0,bool latin=false) const;
    void bar(Rectangle r,float value,Color c,int ticks=0) const;
    void panel(Rectangle r,Color c) const;
    void symbol(int kind,Vector2 p,float scale,Color c) const;
    void score(const Match& m,const Frame& f,const InputController& ctrl) const;
    void roster(const Match& m,const Frame& f,const InputController& ctrl,int s) const;
    void actionPanel(const Match& m,const Frame& f,const InputController& ctrl,const RobotRenderer& bots) const;
    void minimap(const Match& m,const Field& field,const Frame& f,const InputController& ctrl) const;
    void markers(const Match& m,const Frame& f,const InputController& ctrl) const;
    void overlays(const Match& m,const InputController& ctrl) const;
public:
    explicit BattleHUD(const std::string& path);
    ~BattleHUD();
    BattleHUD(const BattleHUD&)=delete;
    void background(const Layout& layout);
    void draw(const Match& m,const Field& field,const Frame& f,
              const InputController& ctrl,const RobotRenderer& bots);
};
}
#endif
