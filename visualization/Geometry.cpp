#include "Geometry.h"
#include <rlgl.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>

namespace rm {
void Shape::tri(Vector3 a, Vector3 b, Vector3 c, Color col, float glow, float surface) {
    const Vector3 n = unit(cross(b-a,c-a));
    for (Vector3 v : {a,b,c}) {
        pos.insert(pos.end(), {v.x,v.y,v.z});
        norm.insert(norm.end(), {n.x,n.y,n.z});
        rgba.insert(rgba.end(), {col.r,col.g,col.b,col.a});
        uv.insert(uv.end(), {glow,surface}); // 无贴图，UV 保存自发光强度与地表标记。
    }
}
void Shape::quad(Vector3 a,Vector3 b,Vector3 c,Vector3 d,Color col,float glow,float surface) {
    tri(a,b,c,col,glow,surface);
    tri(a,c,d,col,glow,surface);
}
void Shape::block(Vector3 p,Vector3 x,Vector3 y,Vector3 z,Color col,float glow) {
    if (Vector3DotProduct(cross(x,y),z)<0) y=y*(-1.f);
    for (float k : {-1.f,1.f}) {
        auto side = [&](Vector3 a, Vector3 b, Vector3 c) {
            a=a*k;
            Vector3 q=p+c*k;
            quad(q-a-b,q+a-b,q+a+b,q-a+b,col,glow);
        };
        side(x,y,z);
        side(y,z,x);
        side(z,x,y);
    }
}
void Shape::box(Vector3 p,Vector3 size,Color col,float glow) {
    block(p,X*(size.x*.5f),Y*(size.y*.5f),Z*(size.z*.5f),col,glow);
}
void Shape::beam(Vector3 a,Vector3 b,float width,float thick,Color col,float glow,Vector3 up) {
    const Vector3 dir=unit(b-a);
    if (std::abs(Vector3DotProduct(dir,up))>.999f) up=X;
    const Vector3 across=unit(cross(up,dir));
    block((a+b)*.5f,(b-a)*.5f,across*(width*.5f),cross(dir,across)*(thick*.5f),col,glow);
}
void Shape::plate(Vector3 p,Vector3 size,float cut,Color col,float glow,float bevel) {
    // 八角切边钣金，顶面和立面之间做窄倒角以保留高光。
    float a=size.x*.5f,b=size.y*.5f,h=size.z*.5f;
    bevel=std::min({bevel,h*.7f,a*.25f,b*.25f});
    const float c=std::min({cut,a-bevel,b-bevel});
    auto loop = [&](float x,float y,float z) {
        return std::array<Vector3,8>{Vector3{-x+c,-y,z},{x-c,-y,z},{x,-y+c,z},{x,y-c,z},
                                      {x-c,y,z},{-x+c,y,z},{-x,y-c,z},{-x,-y+c,z}};
    };
    auto low=loop(a,b,-h),rim=loop(a,b,h-bevel),top=loop(a-bevel,b-bevel,h);
    for(int i=0;i<8;++i) {
        int j=(i+1)%8;
        tri(p+Z*h,p+top[i],p+top[j],col,glow);
        quad(p+low[i],p+low[j],p+rim[j],p+rim[i],col,glow);
        quad(p+rim[i],p+rim[j],p+top[j],p+top[i],col,glow);
        tri(p-Z*h,p+low[j],p+low[i],col,glow);
    }
}
void Shape::tube(Vector3 a,Vector3 b,float radius,Color col,int segments,float glow) {
    const Vector3 n=unit(b-a), x=unit(cross(n,std::abs(n.z)>.95f ? X : Z))*radius;
    const Vector3 y=cross(n,x);
    Vector3 u=x;
    for(int i=1;i<=segments;++i) {
        const float t=2*PI*i/segments;
        const Vector3 v=x*std::cos(t)+y*std::sin(t);
        quad(a+u,a+v,b+v,b+u,col,glow);
        tri(a,a+v,a+u,col,glow);
        tri(b,b+u,b+v,col,glow);
        u=v;
    }
}
void Shape::ring(Vector3 p,float radius,float width,Color col,float glow,int segments) {
    Vector3 u=X;
    for (int i=1;i<=segments;++i) {
        float t=2*PI*i/segments;
        Vector3 v{std::cos(t),std::sin(t),0};
        quad(p+u*(radius-width),p+u*radius,p+v*radius,p+v*(radius-width),col,glow);
        u=v;
    }
}
void Shape::fit(Vector3 size) {
    // 装配体的外廓精准缩放到机型实际长宽高，几何中心对准核心 OBB 中心。
    float dim[]={size.x,size.y,size.z};
    for(int k=0;k<3;++k) {
        float lo=1e6f,hi=-1e6f;
        for(size_t i=k;i<pos.size();i+=3) { lo=std::min(lo,pos[i]); hi=std::max(hi,pos[i]); }
        float factor=dim[k]/(hi-lo);
        for(size_t i=k;i<pos.size();i+=3) {
            pos[i]=(pos[i]-(lo+hi)*.5f)*factor;
            norm[i]/=factor;
        }
    }
}
namespace {
template<class T> T* gpuCopy(const std::vector<T>& v) {
    auto* data=static_cast<T*>(MemAlloc(static_cast<unsigned int>(v.size()*sizeof(T))));
    std::memcpy(data,v.data(),v.size()*sizeof(T));
    return data;
}
}
Part::~Part() { if (mesh.vertices) UnloadMesh(mesh); }
void Part::upload(const Shape& shape) {
    if (mesh.vertices) UnloadMesh(mesh);
    mesh={};
    if (shape.pos.empty()) return;
    mesh.vertexCount=int(shape.pos.size()/3);
    mesh.triangleCount=mesh.vertexCount/3;
    mesh.vertices=gpuCopy(shape.pos);
    mesh.normals=gpuCopy(shape.norm);
    mesh.colors=gpuCopy(shape.rgba);
    mesh.texcoords=gpuCopy(shape.uv);
    UploadMesh(&mesh,false);
}
void Part::draw(Material material,Matrix transform) const {
    if (mesh.vertices) DrawMesh(mesh,material,transform);
}

Metal::Metal(const std::string& path,const Field& field) {
    Shader shader=LoadShader((path+"metal.vs").c_str(),(path+"metal.fs").c_str());
    if (!IsShaderValid(shader) || GetShaderLocation(shader,"cameraPos")<0)
        throw std::runtime_error("Cannot load metal shader from " + path);
    material=LoadMaterialDefault();
    material.shader=shader;
    shader.locs[SHADER_LOC_MATRIX_MODEL]=GetShaderLocation(shader,"matModel");
    eye=GetShaderLocation(shader,"cameraPos");
    shadow=GetShaderLocation(shader,"bots[0]");
    fixtures=GetShaderLocation(shader,"blocks[0]");
    guide=GetShaderLocation(shader,"ranges");
    selector=GetShaderLocation(shader,"selected");
    state=GetShaderLocation(shader,"state");
    lightMatrix=GetShaderLocation(shader,"lightMatrix");
    lightPass=GetShaderLocation(shader,"lightPass");
    blank=material.maps[MATERIAL_MAP_ALBEDO].texture;
    depth=LoadRenderTexture(2048,2048);
    if (!IsRenderTextureValid(depth)) throw std::runtime_error("Shadow map unavailable");
    SetTextureFilter(depth.texture,TEXTURE_FILTER_POINT);
    // 仅烘焙静态接触阴影所需的投影矩形，不向着色器传入战斗规则。
    std::array<Vector4,9> bounds{};
    int n=0;
    for (auto b : field.walls)
        bounds[n++]={mid(b).x,mid(b).y,sizeOf(b).x*.5f,sizeOf(b).y*.5f};
    for (auto d : field.decks)
        bounds[n++]={(d.a.x+d.c.x)*.5f,(d.a.y+d.c.y)*.5f,(d.c.x-d.a.x)*.5f,(d.c.y-d.a.y)*.5f};
    SetShaderValueV(shader,fixtures,bounds.data(),SHADER_UNIFORM_VEC4,n);
}
Metal::~Metal() {
    material.maps[MATERIAL_MAP_ALBEDO].texture=blank;
    UnloadRenderTexture(depth);
    UnloadMaterial(material);
}
void Metal::beginShadows() {
    // 从平行光方向绘制一次高度图；正交投影与观察相机独立。
    const Vector3 focus{6,0,-4};
    Camera3D light{focus+Vector3{-6,13,-5},focus,Y,15.8f,CAMERA_ORTHOGRAPHIC};
    material.maps[MATERIAL_MAP_ALBEDO].texture=blank;
    BeginTextureMode(depth);
    ClearBackground(BLACK);
    BeginMode3D(light);
    Matrix vp=MatrixMultiply(rlGetMatrixModelview(),rlGetMatrixProjection());
    SetShaderValueMatrix(material.shader,lightMatrix,vp);
    int pass=1;
    SetShaderValue(material.shader,lightPass,&pass,SHADER_UNIFORM_INT);
}
void Metal::endShadows() {
    EndMode3D();
    EndTextureMode();
    material.maps[MATERIAL_MAP_ALBEDO].texture=depth.texture;
    int pass=2;
    SetShaderValue(material.shader,lightPass,&pass,SHADER_UNIFORM_INT);
}
void Metal::view(Vector3 position) {
    SetShaderValue(material.shader,eye,&position,SHADER_UNIFORM_VEC3);
}
void Metal::ground(const Vector3* shadows,Vector4 ranges,Vector4 selected) {
    SetShaderValueV(material.shader,shadow,shadows,SHADER_UNIFORM_VEC3,units);
    SetShaderValue(material.shader,guide,&ranges,SHADER_UNIFORM_VEC4);
    SetShaderValue(material.shader,selector,&selected,SHADER_UNIFORM_VEC4);
}
void Metal::draw(const Part& part,Matrix transform,float darken,float flash) {
    const Vector2 mod{darken,flash};
    SetShaderValue(material.shader,state,&mod,SHADER_UNIFORM_VEC2);
    part.draw(material,transform);
}
}
