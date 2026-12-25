#ifndef RM_VIS_INPUT_H
#define RM_VIS_INPUT_H
#include "CameraController.h"
#include "EffectsRenderer.h"

namespace rm {
// 按钮绘制、点击测试与自动验收共用逻辑坐标系，不随分辨率改变热区。
struct Layout {
    float scale, w, h;
    Layout();
    Vector2 screen(Vector2 p) const { return p*scale; }
    Vector2 logical(Vector2 p) const { return p/scale; }
    Rectangle pixels(Rectangle r) const { return {r.x*scale,r.y*scale,r.width*scale,r.height*scale}; }
    Rectangle panel(int side) const { return {side?w-191:14,93,177,294}; }
    Rectangle row(int id) const { return {panel(side(id)).x+6,133.f+83*(id%perSide),165,78}; }
    Rectangle tool(int i) const { return {14.f+91*(i%2),401.f+36*(i/2),86,30}; }
    Rectangle mini() const { return {w-216,h-170,202,158}; }
    Rectangle feed() const { return {14,h-170,w-241,35}; }
    Rectangle orders() const { return {14,h-129,w-241,117}; }
    Rectangle action(int i) const {
        float width=(w-752)/5;
        return {299+i*width,h-86,width-7,62};
    }
    Rectangle confirm() const { return {w-448,h-86,103,62}; }
    Rectangle end() const { return {w-338,h-86,99,62}; }
    Rectangle restart() const { return {w*.5f-94,h*.5f+37,188,43}; }
    Rectangle events() const { return {w*.5f-256,h*.5f-210,512,420}; }
    bool field(Vector2 p) const;
};
inline Vector2 middle(Rectangle r) { return {r.x+r.width/2,r.y+r.height/2}; }

struct InputController {
    int selected=0;
    Choice choice;
    CameraController camera;
    bool roof=true, debug=false, logOpen=false, asking=false, restart=false;
    bool error=false;
    float messageLife=0;
    std::string message;
    Vector2 pointer{};
    std::optional<Position> hover;
    std::array<Rectangle,units> labels{};

    void reset(const Match& m);
    void update(Match& m,const Field& field,const Layout& ui,float dt);
    void click(Match& m,const Field& field,const Layout& ui,Vector2 p);
    void key(Match& m,int code);
    void prepare(const Match& m,const Frame& f,const Layout& ui);
    bool onMap(const Match& m,Position p) const;
    void next(const Match& m);
private:
    void feedback(std::string text,bool failure=false);
    void select(Match& m,int id);
    void choose(Match& m,Action action);
    void confirm(Match& m);
    void end(Match& m);
    std::optional<Position> floor(const Match& m,const Field& field,const Layout& ui,Vector2 mouse) const;
};
}
#endif
