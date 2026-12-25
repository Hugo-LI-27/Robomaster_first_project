#ifndef RM_VIS_GEOMETRY_H
#define RM_VIS_GEOMETRY_H
#include "Field.h"
#include <string>

namespace rm {
constexpr Vector3 X{1,0,0}, Y{0,1,0}, Z{0,0,1};
constexpr Color steel{129,147,161,255}, pearl{219,229,232,255}, carbon{28,36,45,255};
constexpr Color iron{67,82,96,255}, ink{12,18,26,255}, gold{246,178,69,255};
inline Color teamColor(int s) { return s ? Color{255,99,94,255} : Color{63,168,255,255}; }
inline Color paint(int s) { return s ? Color{212,53,53,255} : Color{30,111,218,255}; }
inline Color lightColor(int s) { return s ? Color{255,138,118,255} : Color{109,218,255,255}; }
inline Vector3 cross(Vector3 a,Vector3 b) { return Vector3CrossProduct(a,b); }
inline Vector3 unit(Vector3 a) { return Vector3Normalize(a); }
inline Matrix frame(Vector3 p={}, Vector3 x=X, Vector3 y=Y, Vector3 z=Z) {
    // 项目局部三轴作为矩阵的列，最后一列是世界平移。所有网格统一在此换轴。
    return Matrix{x.x,y.x,z.x,p.x, x.z,y.z,z.z,p.z, -x.y,-y.y,-z.y,-p.y, 0,0,0,1};
}
inline Vector3 mid(const AABB& a) {
    return {(a.minX+a.maxX)*mm*.5f,(a.minY+a.maxY)*mm*.5f,(a.minZ+a.maxZ)*mm*.5f};
}
inline Vector3 sizeOf(const AABB& a) {
    return {(a.maxX-a.minX)*mm,(a.maxY-a.minY)*mm,(a.maxZ-a.minZ)*mm};
}

// 程序化装配时汇总同一物体的各个零件，整台车只需一次 DrawMesh。
struct Shape {
    std::vector<float> pos, norm, uv;
    std::vector<unsigned char> rgba;
    void tri(Vector3 a,Vector3 b,Vector3 c,Color color,float glow=0,float surface=0);
    void quad(Vector3 a,Vector3 b,Vector3 c,Vector3 d,Color color,float glow=0,float surface=0);
    void box(Vector3 p,Vector3 size,Color color,float glow=0);
    void beam(Vector3 a,Vector3 b,float width,float thick,Color color,float glow=0,Vector3 up=Z);
    void block(Vector3 p,Vector3 halfX,Vector3 halfY,Vector3 halfZ,Color color,float glow=0);
    void plate(Vector3 p,Vector3 size,float cut,Color color,float glow=0,float bevel=.006f);
    void tube(Vector3 a,Vector3 b,float radius,Color color,int segments=16,float glow=0);
    void ring(Vector3 p,float radius,float width,Color color,float glow=0,int segments=48);
    void fit(Vector3 size);
};
class Part {
    Mesh mesh{};
public:
    Part() = default;
    Part(const Part&) = delete;
    Part& operator=(const Part&) = delete;
    ~Part();
    void upload(const Shape& shape);
    void draw(Material material, Matrix transform=frame()) const;
};

class Metal {
    Material material{};
    int eye, shadow, fixtures, guide, selector, state;
    RenderTexture2D depth{};
    Texture2D blank{};
    int lightMatrix, lightPass;
public:
    Metal(const std::string& path, const Field& field);
    Metal(const Metal&) = delete;
    ~Metal();
    void beginShadows();
    void endShadows();
    void view(Vector3 position);
    void ground(const Vector3* shadows, Vector4 ranges, Vector4 selected);
    void draw(const Part& part, Matrix transform=frame(), float darken=0, float flash=0);
};
}
#endif
