#pragma once
#include "santa.hpp"
namespace Actors {
void parcel(Mesh& m,V p,V size,int pattern,float yaw,float roll){
    V paper[]={rgb(0x992228),rgb(0x104337),rgb(0xdcb980),rgb(0x63242a),rgb(0xe2c6a1)};
    V ribbon=pattern>=2?wine:brass;
    int finish=pattern>=2?12:7;
    auto start=m.vertices.size();
    m.box(p,size,paper[pattern],15);
    m.box(p+Y*(.404f*size.y),size*V{1.034,.204,1.034},paper[pattern]*1.04f,15);
    m.box(p,size*V{1.045,1.03,.135},ribbon,finish);
    m.box(p,size*V{.114,1.026,1.049},ribbon,finish);
    V knot=p+Y*(size.y*.549f);
    for(float s:{-1.f,1.f}){
        patch(m,20,3,ribbon,finish,[&](float t,float v){
            return knot+V{.124f*s*(1-cosf(t*tau)),.11f*sinf(t*tau)+.063f*(1-cosf(t*tau)),.17f*(v-.5f)+.057f*sinf(t*tau)}*size;
        });
        patch(m,10,3,ribbon,finish,[&](float t,float v){
            return knot+V{s*(t*.37f+.062f*(v-.5f)),.064f*sinf(pi*t)-.021f,.139f*(v-.5f)+s*.287f*t}*size;
        });
    }
    m.oval(knot,size*.075f,ribbon,finish);
    m.turn(start,p,yaw,roll);
}
void cargo(Mesh& m){
    V p={0,.87,-.836},canvas=rgb(0xaa845a);
    auto bag=[&](float u,float v){
        float a=u*tau;
        float r=.72f+.29f*sinf(v*pi)+.08f*v+.037f*sinf(12*a+4*v)+.016f*sinf(24*a-v*5)+.026f*sinf(v*28+4*cosf(a));
        return p+V{.649f*r*sinf(a),.601f*v+.034f*sinf(a*3+1)+.028f*cosf(5*a),.541f*r*cosf(a)};
    };
    patch(m,92,30,canvas,28,bag);
    m.oval(p+Y*.558f,{.516,.076,.396},canvas*.64f,28,28,9);
    wire(m,108,[&](float u){return bag(u,.969f);},.057f,canvas*1.11f,28,12,Y);
    for(float v:{.818f,.851f})wire(m,96,[&](float u){return bag(u,v);},.017f,leather,14,7,Y);
    for(float d:{-1.f,1.f}){
        V a=bag(.51f,.83f)-Z*.026f;
        wire(m,18,[&](float t){return cubic(a,a+V{d*.146f,.038f,-.072f},a+V{d*.146f,-.073f,-.068f},a,t);},.014f,leather,14,6,Z);
        wire(m,16,[&](float t){return cubic(a,a+V{d*.026f,-.116f,-.08f},a+V{d*.16f,-.19f,-.052f},a+V{d*.098f,-.28f,-.046f},t);},.012f,leather,14,6,Z);
    }
    parcel(m,{-.329,1.49,-.985},{.301,.265,.332},1,.127f,.071f);
    parcel(m,{.035,1.493,-1.064},{.376,.216,.259},4,-.128f,-.04f);
    parcel(m,{.373,1.498,-.889},{.256,.243,.33},0,.16f,-.12f);
    parcel(m,{-.213,1.58,-.658},{.331,.352,.27},0,.202f,-.089f);
    parcel(m,{.132,1.645,-.721},{.306,.341,.303},2,-.116f,-.21f);
}
V radial(float u){
    float x=sinf(u*tau),z=cosf(u*tau);
    float k=powf(sq(sq(x))*sq(x)+sq(sq(z))*sq(z),-1.f/6);
    return {k*x,0,k*z};
}
V hull(float u,float v){
    V dir=radial(u);
    float f=dir.z;
    float rise=.73f+.21f*smooth((-f+.42f)*2.25f)+.42f*smooth((f-.647f)*2.84f)+.114f*powf(fabsf(f),6);
    rise-=.237f*bell(f-.481f,.246f);
    float flare=.77f+.191f*sinf(v*1.59f)+.047f*v;
    float belly=.082f*powf(fabsf(f),5);
    return {dir.x*.778f*flare,.415f+belly+rise*v,dir.z*(1.183f+.41f*sinf(1.28f*v)+.029f*v)};
}
void lantern(Mesh& m,V p){
    // Tapered chimney, parallel brass hoops, crossed wire cage and bail.
    patch(m,24,12,white,29,[&](float u,float v){
        float a=tau*u,r=.069f+.024f*sinf(v*pi)-.013f*v;
        return p+V{r*sinf(a),.237f*(v-.5f),r*cosf(a)};
    });
    for(float d:{-1.f,1.f}){
        m.beam(p+Y*(d*.102f),p+Y*(d*.157f),.105f,bronze,7,20,.083f);
        m.beam(p+Y*(d*.157f),p+Y*(d*.18f),.082f,brass,7,20,.025f);
        for(float v:{.104f,.134f,.15f}){
            wire(m,24,[&](float t){return p+V{.104f*sinf(t*tau),d*v,.104f*cosf(t*tau)};},.008f,brass,7,6,Y);
        }
        wire(m,20,[&](float t){return p+V{d*.132f*sinf(pi*(.14f+.72f*t)),.282f*(t-.5f),0};},.011f,bronze,7,7,Z);
        for(int j=0;j<2;j++){
            wire(m,14,[&](float t){
                float a=j*pi+d*(t-.5f)*2.44f;
                return p+V{.094f*sinf(a),.21f*(t-.5f),.094f*cosf(a)};
            },.0039f,bronze,7,4,Y);
        }
    }
    wire(m,24,[&](float t){return p+V{.094f*cosf(pi*t),.15f+.133f*sinf(pi*t),0};},.008f,brass,7,6,Z);
    m.glow(p-Z*.102f,.45f,bulb*.32f);m.glow(p+Z*.102f,.37f,bulb*.29f);
}
void runners(Mesh& m,float d){
    V start={.65f*d,.021f,-1.39f};
    V end={.65f*d,.021f,1.315f};
    auto rail=[&](float t){
        return t<.23f?cubic(start+V{0,.23f,-.293f},start+V{0,.066f,-.394f},start-Z*.16f,start,t/.23f):
        t<.68f?lerp(start,end,(t-.23f)/.45f):cubic(end,end+Z*.93f,end+V{0,.78f,.656f},end+V{0,.989f,.293f},(t-.68f)/.32f);
    };
    sweep(m,92,10,rail,[](float){return V{.039f,.061f,0};},X,bronze,7);
    for(float y:{-.025f,.025f})wire(m,92,[&](float t){return rail(t)+X*(d*.036f)+Y*y;},.008f,brass,7,5);
    scroll(m,end+V{0,.978f,.199f},Z,Y,.102f,.11f,1.19f,.024f,brass);
    scroll(m,rail(0)+Z*.091f,Z,Y,.094f,pi,-1.31f,.031f,brass);
    m.oval(rail(0),{.041,.063,.059},bronze,7,14,9);
    for(float k:{-1.f,1.f}){
        V p={.65f*d,.04f,.861f*k};
        auto leg=[&](float t){return cubic(p,p+V{0,.138f,-.081f*k},p+V{0,.346f,-.079f*k},p+V{0,.448f,.08f*k},t);};
        wire(m,14,leg,.047f,bronze,7,9);
        wire(m,14,[&](float t){return leg(t)+X*(.046f*d);},.012f,brass);
        for(float b:{-1.f,1.f}){
            V a=p+Z*(.413f*b);
            wire(m,19,[&](float t){return cubic(a,a+Y*.048f-Z*(.205f*b),leg(.542f)+Z*(.057f*b),leg(.851f),t);},.017f,brass);
            scroll(m,a+Y*.097f,Z*b,Y,.089f,-pi*.5f,1.14f,.016f,brass);
        }
        for(float v:{.088f,.382f})m.oval(p+V{0,v,-.026f*k},{.071,.027,.071},brass,7);
    }
}
void panel(Mesh& m){
    patch(m,144,26,wine,27,hull);
    patch(m,96,14,leather,14,[](float u,float v){return hull(u,v)-radial(u)*.047f;},true);
    patch(m,88,6,oak,14,[](float u,float v){return hull(u,0)*V{v,1,v};});
    for(float h:{0.f,.077f,.83f,.944f,1.f}){
        float r=h==1?.047f:h==0?.034f:.011f;
        wire(m,162,[&](float u){return hull(u,h)+radial(u)*.007f;},r,(h>.1f&&h<1)?brass:bronze,7,10,Y);
    }
    wire(m,160,[](float u){return hull(u,1)+Y*.042f;},.013f,brass,7,7,Y);
    for(int i=0;i<122;i++){
        float u=i/122.f;
        m.oval(hull(u,.89f)+radial(u)*.004f,white*.014f,brass,7,7,4);
    }
    for(float d:{-1.f,1.f}){
        // Swept raised ribs and carved acanthus scrolls down both flanks.
        for(float a:{.17f,.314f,.396f}){
            auto rib=[&](float v){float u=d*(a+.042f*(v-1));return hull(u,v)+radial(u)*.012f;};
            wire(m,32,rib,.023f,bronze,7,9,Z);
            wire(m,32,[&](float v){return rib(v)+X*(.018f*d);},.008f,brass,7,5,Z);
        }
        for(float h:{.17f,.74f}){
            for(int j=0;j<9;j++){
                float u0=.193f+j*.019f;
                wire(m,25,[&](float t){
                    float a=t*2.31f*pi,r=1-.92f*t;
                    float u=(u0+.0081f*r*sinf(a))*d;
                    return hull(u,h+(h<.5f?-.084f:.083f)*r*cosf(a))+radial(u)*.013f;
                },.0086f,brass,7,5,X);
            }
        }
    }
    // Compass rose medallions and symmetrical handrails on prow and transom.
    for(float end:{0.f,.5f}){
        float s=end==0?1.f:-1.f;
        auto panelAt=[&](float x,float y){
            float u=end+s*x*.098f,v=.47f+y*.902f;
            return hull(u,v)+Z*(s*.028f);
        };
        for(float d:{-1.f,1.f}){
            for(float dir:{1.f,-1.f}){
                wire(m,40,[&](float t){
                    float a=2.41f*pi*t,r=1-t*.92f;
                    return panelAt(d*(.404f-.204f*r*cosf(a)),dir*(.139f+.12f*r*sinf(a)));
                },.013f,brass,7,7,Z);
                wire(m,28,[&](float t){return panelAt(d*(.112f+t*.536f),dir*(.139f+.126f*sinf(t*3.19f)));},.008f,brass,7,5,Z);
            }
        }
        for(float r:{.143f,.171f})wire(m,46,[&](float t){return panelAt(r*cosf(tau*t),r*sinf(tau*t));},.012f,brass,7,7,Z);
        for(int j=0;j<8;j++){
            float a=tau*j/8;
            V o=panelAt(0,0)+Z*(s*.028f);
            m.beam(o,panelAt(.131f*cosf(a),.131f*sinf(a)),.031f,brass,7,7,.002f);
        }
        m.oval(panelAt(0,0)+Z*(s*.047f),{.052,.052,.046},rgb(0x196154),27,18,10);
    }
    // Rolled lip of the dashboard.
    wire(m,46,[](float t){return hull((t-.5f)*.135f,1)+Y*.035f;},.083f,oak,27,16,Y);
    for(float d:{-1.f,1.f}){
        V o=hull(d*.0675f,1)+Y*.036f;
        scroll(m,o,Z,Y,.091f,0,1.46f,.017f,brass);
    }
}
Mesh sleigh(){
    Mesh m;
    m.vertices.reserve(560000);
    panel(m);
    m.oval({0,.711,.241},{.622,.156,.548},leather,14,44,16);
    for(int i=-4;i<=4;i++){
        float x=i*.143f;
        m.oval({x,1.123f,-.218f+.162f*x*x},{.124,.435,.124},wine*.72f,14,17,12);
        for(int j=0;j<3;j++)m.oval({x,.948f+j*.214f,-.097f+.162f*x*x},white*.022f,bronze,7);
    }
    for(float s:{-1.f,1.f}){
        runners(m,s);
        V p={s*.896f,1.157f,-1.329f};
        wire(m,22,[&](float t){return cubic(p+Y*.283f,p+V{0,.433f,0},p+V{-.178f*s,.412f,0},hull(.5f-.069f*s,1),t);},.021f,bronze);
        lantern(m,p);
        V front={.874f*s,1.019f,1.097f};
        wire(m,16,[&](float t){return lerp(front+Y*.283f,hull(s*.111f,1),t)+Y*(.083f*sinf(pi*t));},.019f,bronze);
        lantern(m,front);
    }
    m.beam({-.65,.376,1.932},{.65,.376,1.932},.033f,bronze,7,12);
    for(float d:{-1.f,1.f})m.oval({.65f*d,.376f,1.932f},white*.065f,brass,7,14,9);
    cargo(m);santa(m);
    bake(m);
    return m;
}
}
