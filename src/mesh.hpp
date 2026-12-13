#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <cstdint>

using std::min, std::max, std::clamp, std::vector;
constexpr float pi=3.14159265f, tau=pi*2;
struct V {
    float x=0,y=0,z=0;
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator*(float f)const{return {x*f,y*f,z*f};}
    V operator*(V b)const{return {x*b.x,y*b.y,z*b.z};}
};
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float length(V a){return sqrtf(dot(a,a));}
V norm(V a){return a*(1/max(.000001f,length(a)));}
V lerp(V a,V b,float t){return a+(b-a)*t;}
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1},white{1,1,1};
V rgb(int h){return V{float(h>>16&255),float(h>>8&255),float(h&255)}*(1.f/255);}
struct Random {
    unsigned s;
    float f(){s=s*1664525+1013904223;return float(s>>8)/16777216;}
    float between(float l,float r){return l+f()*(r-l);}
    int pick(int n){return int(f()*n);}
};
struct Sprite {V p;float r;V color;float type;};
struct Flight {
    V p,v,target,launch;
    float time,remaining,distance,gift,feedback,missed;
    int delivered,score,streak,state,inRange,free,last,boost;
};
extern "C" {
    size_t night_init(Flight*,int);
    void night_tick(Flight*,int,bool);
    void night_snow(Sprite*,size_t,V,float);
}
struct Vertex {V p,n,c; float mat,u,v;};
struct Mesh {
    vector<Vertex> vertices;
    vector<Sprite> sprites;
    void quad(V a,V b,V c,V d,V color,float mat=0,V normal={}){
        V n=dot(normal,normal)>0?normal:norm(cross(b-a,d-a));
        Vertex A{a,n,color,mat,0,1}, B{b,n,color,mat,1,1},
               C{c,n,color,mat,1,0}, D{d,n,color,mat,0,0};
        vertices.insert(vertices.end(),{A,B,C,A,C,D});
    }
    void box(V center,V size,V color,float mat=0){
        V h=size*.5f;
        auto face=[&](V n,V u,V v){
            V p=center+h*n; u=h*u; v=h*v;
            quad(p-u-v,p+u-v,p+u+v,p-u+v,color,mat,n);
        };
        face(Z,X,Y);face(Z*-1,X*-1,Y);face(X,Z*-1,Y);face(X*-1,Z,Y);
        face(Y,X,Z*-1);face(Y*-1,X,Z);
    }
    void beam(V a,V b,float r,V color,float mat=0,int sides=6,float tip=-1){
        if(tip<0) tip=r;
        V d=norm(b-a), u=norm(cross(d,fabsf(d.y)<.9f?Y:Z)), v=cross(u,d);
        V n=u;
        for(int j=1;j<=sides;j++){
            float t=tau*j/sides;V m=u*cosf(t)+v*sinf(t);
            quad(a+n*r,a+m*r,b+m*tip,b+n*tip,color,mat,norm(n+m+d*((r-tip)/max(.001f,length(b-a)))));
            n=m;
        }
    }
    void oval(V p,V size,V color,float mat=0,int sides=10,int stacks=7){
        auto vertex=[&](int i,int j){
            float u=float(i)/sides, v=float(j)/stacks, a=u*tau,b=(v-.5f)*pi;
            V n={cosf(a)*cosf(b),sinf(b),sinf(a)*cosf(b)};
            return Vertex{p+n*size,norm({n.x/size.x,n.y/size.y,n.z/size.z}),color,mat,u,v};
        };
        for(int j=0;j<stacks;++j){
            Vertex a=vertex(0,j),d=vertex(0,j+1);
            for(int i=1;i<=sides;++i){
                Vertex b=vertex(i,j),c=vertex(i,j+1);
                vertices.insert(vertices.end(),{a,b,c,a,c,d}); a=b;d=c;
            }
        }
    }
    void glow(V p,float r,V c,float type=0){sprites.push_back({p,r,c,type});}
    void shadow(V p,float w,float l,float amount=.78f){
        glow(p,w,{amount,l,0},3);
    }
    void turn(size_t from,V center,float yaw,float roll=0,float lean=0){
        auto rotate=[&](V p){
            V q={p.x,p.y*cosf(lean)-p.z*sinf(lean),p.z*cosf(lean)+p.y*sinf(lean)};
            V k={q.x*cosf(roll)-q.y*sinf(roll),q.y*cosf(roll)+q.x*sinf(roll),q.z};
            return V{k.x*cosf(yaw)+k.z*sinf(yaw),k.y,k.z*cosf(yaw)-k.x*sinf(yaw)};
        };
        for(size_t i=from;i<vertices.size();++i){
            auto& v=vertices[i];v.p=center+rotate(v.p-center);v.n=rotate(v.n);
        }
    }
};
const V gold=rgb(0xcd9149), iron=rgb(0x302f2d), snow=rgb(0xdfe7ee), bulb={4.8,2.25,.64};
struct Camera {
    V eye,forward,right,up;
    float scale,aspect;
    void look(V pos,V aim,float fov,float ratio){
        eye=pos;forward=norm(aim-pos);right=norm(cross(Y,forward));up=cross(forward,right);
        scale=1/tanf(fov*pi/360);aspect=ratio;
    }
    V screen(V p)const{
        V d=p-eye;float depth=dot(d,forward);
        return {.5f+.5f*dot(d,right)*scale/(aspect*max(.01f,depth)),
                .5f-.5f*dot(d,up)*scale/max(.01f,depth),depth};
    }
};
