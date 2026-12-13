#pragma once
#include "mesh.hpp"
namespace Sculpt {
inline float sq(float t){return t*t;}
inline float bell(float x,float w){return expf(-sq(x/w));}
inline float smooth(float u){u=clamp(u,0.f,1.f);return u*u*(3-2*u);}
inline float mix(float x,float y,float t){return x+(y-x)*t;}
inline V cubic(V a,V b,V c,V d,float t){
    float k=1-t;return a*(k*k*k)+b*(3*k*k*t)+c*(3*k*t*t)+d*(t*t*t);
}
// Parametric patch with smooth normals from the surface derivatives.
template<class F> void patch(Mesh& m,int w,int h,V color,int mat,F pos,bool flip=false){
    vector<Vertex> previous(w+1),current(w+1);
    for(int j=0;j<=h;j++){
        float v=float(j)/h;
        for(int i=0;i<=w;i++){
            float u=float(i)/w;
            V a=pos(u+.0003f,v)-pos(u-.0003f,v);
            V b=pos(u,v+.0004f)-pos(u,v-.0004f);
            V n=cross(a,b);
            n=n*(1.f/max(1.e-14f,length(n)));
            current[i]={pos(u,v),flip?n*-1:n,color,float(mat),u,v};
            if(i && j)m.vertices.insert(m.vertices.end(),{previous[i-1],previous[i],current[i],previous[i-1],current[i],current[i-1]});
        }
        current.swap(previous);
    }
}
// Sweep an ellipse using a rotation-minimizing frame. 'reference' is the first radial axis.
template<class F,class R> void sweep(Mesh& m,int steps,int sides,F path,R radius,V reference,V color,int mat){
    vector<Vertex> old(sides),row(sides);
    V axis=reference;
    for(int j=0;j<=steps;j++){
        float t=float(j)/steps;
        V p=path(t),tangent=norm(path(min(1.f,t+.001f))-path(max(0.f,t-.001f)));
        axis=norm(axis-tangent*dot(axis,tangent));
        if(dot(axis,axis)<.01f)axis=norm(cross(tangent,fabsf(tangent.y)<.8f?Y:Z));
        V other=cross(tangent,axis),r=radius(t);
        for(int k=0;k<sides;k++){
            float a=tau*k/sides;
            V x=axis*cosf(a),y=other*sinf(a);
            row[k]={p+x*r.x+y*r.y,norm(x*r.y+y*r.x),color,float(mat),float(k)/sides,t};
        }
        if(j)for(int k=0;k<sides;k++){
            int i=(k+1)%sides;
            m.vertices.insert(m.vertices.end(),{old[k],old[i],row[i],old[k],row[i],row[k]});
        }
        old.swap(row);
    }
}
template<class F> void wire(Mesh& m,int steps,F path,float r,V color,int mat=7,int sides=7,V axis=X){
    sweep(m,steps,sides,path,[&](float){return V{r,r,0};},axis,color,mat);
}
inline void scroll(Mesh& m,V center,V axis,V up,float radius,float start,float turns,float gauge,V color){
    auto path=[&](float t){
        float a=start+tau*turns*t;
        return center+(axis*cosf(a)+up*sinf(a))*(radius*(1-.93f*t));
    };
    sweep(m,32,7,path,[&](float t){return V{gauge,gauge*.81f,0}*(1-.53f*t);},cross(axis,up),color,7);
    m.oval(path(1),white*(gauge*1.24f),color,7,7,4);
}
// Bake hemisphere visibility into the model once. Project its triangles along a
// Fibonacci sphere of directions; unrelated city geometry never enters this pass.
inline void bake(Mesh& m){
    constexpr int N=224, samples=22;
    const size_t count=m.vertices.size();
    vector<float> depths(N*N),occluded(count),weights(count);
    vector<V> pts(count);
    for(int j=0;j<samples;j++){
        float y=2*(j+.5f)/samples-1,t=j*2.3999632f,r=sqrtf(1-y*y);
        V axis={r*cosf(t),y,r*sinf(t)},right=norm(cross(axis,Y)),up=cross(right,axis);
        std::fill(depths.begin(),depths.end(),-10.f);
        for(size_t k=0;k<count;k++){
            V p=m.vertices[k].p-Y*1.33f;
            pts[k]={N*.5f+dot(right,p)*43,N*.5f+dot(up,p)*43,dot(axis,p)};
        }
        for(size_t k=0;k<count;k+=3){
            V a=pts[k],b=pts[k+1],c=pts[k+2],u=b-a,v=c-a;
            float det=u.x*v.y-v.x*u.y;
            if(fabsf(det)<.005f)continue;
            int x0=max(0,int(ceilf(min({a.x,b.x,c.x})))),x1=min(N-1,int(max({a.x,b.x,c.x})));
            int y0=max(0,int(ceilf(min({a.y,b.y,c.y})))),y1=min(N-1,int(max({a.y,b.y,c.y})));
            for(int yy=y0;yy<=y1;yy++)for(int xx=x0;xx<=x1;xx++){
                float t0=((xx-a.x)*v.y-(yy-a.y)*v.x)/det,t1=((yy-a.y)*u.x-(xx-a.x)*u.y)/det;
                if(t0<0||t1<0||t0+t1>1)continue;
                auto& z=depths[yy*N+xx];z=max(z,a.z+t0*u.z+t1*v.z);
            }
        }
        for(size_t k=0;k<count;k++){
            V p=pts[k];float weight=max(0.f,dot(m.vertices[k].n,axis));
            int x=clamp(int(p.x+.5f),0,N-1),yy=clamp(int(p.y+.5f),0,N-1);
            float dz=depths[yy*N+x]-p.z;
            if(dz>.012f)occluded[k]+=weight*smooth((dz-.012f)*49)/(1+dz*1.6f);
            weights[k]+=weight;
        }
    }
    for(size_t i=0;i<count;i++){
        auto& v=m.vertices[i];
        if(int(v.mat)%100!=6)v.c=v.c*(1-.73f*occluded[i]/max(1.f,weights[i]));
        v.mat+=100; // Distinguish local coordinates from regular world vertices.
    }
}
}
