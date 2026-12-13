#pragma once
#include "sculpt.hpp"
namespace Actors {
using namespace Sculpt;
const V coat=rgb(0x9d1822), velvet=rgb(0x75111a),brass=rgb(0xe2ad67),trim=rgb(0x857464),leather=rgb(0x43251f);
const V ivory=rgb(0xeee2c8),oak=rgb(0x53281c),wine=rgb(0x751517),bronze=rgb(0x965d32);

// Short tapered tufts break up the silhouette of the fur bands.
void tufts(Mesh& m,Random& rng,V p,V out,float length,V color,int count){
    V u=norm(cross(out,fabsf(out.y)<.87f?Y:X)),v=cross(u,out);
    for(int j=0;j<count;j++){
        V a=p+u*rng.between(-.013f,.013f)+v*rng.between(-.011f,.011f);
        V d=out*rng.between(.66f,1.13f)+v*rng.between(-.49f,.49f)+u*rng.between(-.43f,.43f)-Y*.4f;
        V tip=a+d*length,w=(j%2?u:v)*rng.between(.0015f,.005f);
        V c=color*rng.between(.64f,1.27f);
        m.vertices.insert(m.vertices.end(),{{a-w,out,c*.67f,26,0,0},{a+w,out,c*.68f,26,1,0},{tip,norm(out+d),c,26,.5,1}});
    }
}
// Untextured sculpt. The eye openings, cheeks and brow share one continuous surface.
void head(Mesh& m){
    size_t first=m.vertices.size();
    const V ctr={0,2.056f,.354f},skin=rgb(0xffac87),blush=rgb(0xfa7762);
    const V milk=rgb(0xfffcf4),crease=rgb(0x914438);
    auto width=[](float y){
        float jaw=smooth((.092f-y)/.16f);
        return (.243f+.034f*jaw+.012f*bell(y+.063f,.071f))*sqrtf(max(.001f,1-sq(y/.311f)));
    };
    auto depth=[&](float x,float y){
        float a=fabsf(x);
        float z=.218f*sqrtf(max(.001f,1-sq(y/.298f)))*sqrtf(max(0.f,1-sq(x/width(y))));
        // Rounded cheek pads soften into the jaw below the smile.
        z+=.071f*bell(a-.144f,.086f)*bell(y+.055f,.065f)
           +.022f*bell(a-.175f,.092f)*bell(y+.117f,.092f);
        z-=.004f*bell(a-.083f+.27f*(y+.078f),.017f)*bell(y+.091f,.039f);
        z+=.027f*bell(a-.09f,.082f)*bell(y-.106f,.027f);
        z-=.035f*bell(a-.098f,.062f)*bell(y-.04f,.031f);
        z+=.071f*bell(x,.041f)*bell(y,.095f)+.026f*bell(x,.064f)*bell(y+.068f,.043f);
        z+=.032f*bell(x,.086f)*bell(y+.124f,.054f);
        for(int i=0;i<3;i++){
            z-=.0034f*bell(y-.133f-.016f*i-.008f*cosf(x*30+pi),.0045f)*bell(x,.094f);
            z-=.0027f*bell(y-.016f+.009f*i-.016f*sq((a-.098f)/.063f),.0037f)*bell(a-.127f,.047f);
        }
        return z;
    };
    patch(m,208,134,skin,24,[&](float u,float v){
        float a=(u-.5f)*tau,y=.592f*(v-.5f),x=width(y)*sinf(a);
        float back=.222f*cosf(a)*sqrtf(max(.001f,1-sq(y/.298f)));
        return ctr+V{x,y,mix(back,depth(x,y),smooth(4*cosf(a)))};
    });
    for(size_t i=first;i<m.vertices.size();i++){
        auto& vertex=m.vertices[i];V p=vertex.p-ctr;
        float x=fabsf(p.x);
        float pink=.87f*bell(x-.174f,.074f)*bell(p.y+.043f,.061f)+.26f*bell(x,.06f)*bell(p.y+.074f,.046f);
        float shadow=bell(x-.096f,.071f)*bell(p.y-.04f,.047f);
        vertex.c=lerp(lerp(skin,blush,pink),crease,shadow*.63f*smooth(p.z*7));
    }
    // The tip rolls under the bridge. A pair of lateral lobes forms the alae
    // on the same surface, so the silhouette stays round in profile.
    const size_t noseStart=m.vertices.size();
    patch(m,96,56,skin,24,[&](float u,float v){
        float a=u*tau, b=(v-.5f)*pi;
        float rise=max(0.f,sinf(b));
        float y=.056f*sinf(b)-.063f+.058f*rise*rise*rise;
        float wing=bell(y+.069f,.023f)*bell(fabsf(sinf(a))-.96f,.16f);
        float x=cosf(b)*sinf(a)*(.058f+.015f*wing);
        float z=.277f+.058f*cosf(a)*cosf(b)-.015f*wing-.012f*smooth((y+.044f)/.039f);
        // Ease the upper hemisphere into the nasal bridge.
        float root=smooth((y+.059f)/.094f);
        float face=depth(x,y);
        float fusion=.5f*(face+z+sqrtf(sq(face-z)+.00065f));
        float bridge=mix(fusion,face-.0006f,smooth((y+.023f)/.065f));
        z=mix(z,bridge,root*smooth(cosf(a)*1.4f));
        return ctr+V{x,y,z};
    });
    for(size_t i=noseStart;i<m.vertices.size();++i){
        auto& v=m.vertices[i];V p=v.p-ctr;
        v.c=lerp(skin,rgb(0xff8269),.51f*bell(p.y+.074f,.049f));
    }
    for(float d:{-1.f,1.f}){
        m.oval(ctr+V{d*.265f,0,-.01f},{.04,.083,.045},blush,24,21,15);
        m.oval(ctr+V{d*.289f,0,.012f},{.014,.046,.023},crease,24,16,10);
        m.oval(ctr+V{d*.046f,-.091f,.294f},{.01,.0045,.005},rgb(0x874532),24,16,8);
        // Convex almond-shaped sclera with inset green iris, pupils and lid rims.
        auto eye=[&](float u,float v){
            float k=2*u-1,x=.096f+.046f*k;
            float y=.038f+.002f*k+(.018f*v-.012f*(1-v))*(1-k*k);
            float z=.218f-.019f*k+.013f*(1-k*k)*(1-.58f*sq(2*v-1));
            return ctr+V{d*x,y,z};
        };
        patch(m,32,12,milk,31,eye,d<0);
        for(int lower:{0,1}){
            auto rim=[&](float t){return eye(t,float(lower))+Z*.001f;};
            auto lid=[&](float t){return rim(t)+Y*(lower?.009f:-.007f)-Z*.004f;};
            sweep(m,26,10,lid,[](float t){return white*(.004f+.0085f*sinf(pi*t));},Y,rgb(0xe58e74),24);
            wire(m,24,rim,lower?.0036f:.0019f,lower?rgb(0x592d27):crease,24,6,Y);
        }
        V iris=eye(.498f,.465f);
        auto disc=[&](float r,float dz,V color){
            auto n=m.vertices.size();
            m.oval(iris+Z*dz,{r,r,.0045f},color,31,28,12);
            m.turn(n,iris,d*.444f);
        };
        disc(.0187f,.0001f,rgb(0x123632));disc(.016f,.0018f,rgb(0x148a6c));disc(.0088f,.0046f,rgb(0x081a1a));
        m.oval(iris+V{.004f,.005f,.0102f},{.0037,.0037,.0034},white*2.3f,6,10,6);
        m.oval(iris+V{-.006f,-.003f,.0096f},white*.0017f,white,6);
        for(int j=0;j<5;j++){
            auto brow=[&](float t){
                float x=.035f+.145f*t,y=.091f+.029f*sinf(t*pi*.91f)+j*.0058f;
                return ctr+V{x*d,y,depth(x,y)+.009f};
            };
            sweep(m,28,10,brow,[&](float t){return V{.011f,.015f,0}*(.05f+.91f*powf(max(0.f,sinf(pi*t)),.5f)+.29f*(1-t));},Y,milk,30);
        }
        for(int j=0;j<13;j++){
            float a=d*(1.09f+j*.165f);
            auto lock=[&](float t){
                float b=a+d*.071f*sinf(t*pi*1.54f);
                return ctr+V{(.241f+.037f*t)*sinf(b),.15f-t*(.192f+.104f*smooth(j*.36f)),.223f*cosf(b)};
            };
            sweep(m,17,10,lock,[](float t){return V{.026,.034,0}*(1-.95f*powf(t,3));},X,milk,30);
        }
    }
    auto mouth=[&](float t){float x=.085f*(t*2-1);return ctr+V{x,-.156f+2.7f*x*x,.254f-2*x*x};};
    wire(m,24,mouth,.01f,rgb(0x622321),24,10,Y);
    for(float d:{-1.f,1.f}){
        auto lip=[&](float t){return mouth(t)+Y*(d*.012f)+Z*.002f;};
        sweep(m,26,12,lip,[](float t){return V{.012,.01,0}*(.05f+.95f*sinf(pi*t));},Y,d<0?rgb(0xeb8573):rgb(0xb74d48),24);
    }
    // Carved S-shaped flutes converge at the chin. No image sampling or hair cards.
    auto beard=[&](float u,float v){
        float a=tau*u;
        float top=-.176f+.067f*smooth(fabsf(sinf(a))*1.09f);
        float y=mix(top,-.475f,v);
        float r=sqrtf(max(.001f,1-sq((v-.333f)/.67f)));
        float wave=.078f*sinf(7.8f*v+2.6f*sinf(a))+.036f*sinf(4*a+10*v);
        float b=a+wave;
        float groove=.017f*powf(.5f+.5f*cosf(26*a),.36f)+.0034f*cosf(78*a);
        return ctr+V{(.297f+groove)*r*sinf(b),y-.008f*sinf(9*a)*r,
            .127f+.173f*v+(.15f+groove)*r*cosf(b)-.063f*bell(v,.191f)+.044f*bell(v-.56f,.28f)};
    };
    patch(m,338,47,milk,30,beard,true);
    for(float d:{1.f,-1.f}){
        for(int j=0;j<5;j++){
            auto curl=[&](float t){
                V start={d*.003f,-.104f-j*.008f,.282f-.004f*j};
                return ctr+cubic(start,{d*.09f,-.114f-j*.016f,.329f},
                          {d*.206f,-.182f-j*.011f,.284f},{d*(.227f+.003f*j),-.082f-j*.002f,.176f},t);
            };
            sweep(m,36,12,curl,[](float t){return V{.011,.021,0}*(.07f+.98f*powf(max(0.f,sinf(pi*t)),.51f));},Y,milk,30);
        }
    }
    // One folded, tapering wool stocking cap with a drooping tip and raised seams.
    V base=ctr+Y*.228f;
    auto cap=[&](float u,float t){
        float a=tau*u;
        V o=cubic(base,base+V{.025f,.48f,-.08f},base+V{.332f,.316f,-.18f},base+V{.361f,-.124f,-.193f},t);
        float angle=3.06f*smooth((t-.095f)*1.27f);
        V right={cosf(angle),-sinf(angle),0};
        float r=.258f*powf(max(.001f,1-t),1.16f)+.014f;
        r*=.772f+.228f*smooth(t*6.2f);
        r*=1+.038f*sinf(9*a+t*6)+.024f*cosf(6*a-t*9)+.041f*sinf(27*t+2*cosf(a));
        return o+(right*sinf(a)+Z*(1.04f*cosf(a)))*r;
    };
    patch(m,54,39,coat,12,cap);
    for(float u:{.29f,.51f,.77f})wire(m,36,[&](float t){return cap(u,t);},.0037f,velvet,12,5,Z);
    auto band=[&](float u,float v){
        float a=u*tau,b=tau*v;
        V out={sinf(a),0,cosf(a)};
        float r=.055f+.001f*cosf(9*a-3*b);
        return base+out*(.237f+r*cosf(b))+Y*(.095f*sinf(b)+.032f*cosf(a)-.012f*sinf(a)-.009f);
    };
    patch(m,96,32,milk,30,band);
    V pom=cap(.25f,1);
    m.oval(pom,white*.091f,milk,30,32,19);
    for(size_t i=first;i<m.vertices.size();i++)m.vertices[i].mat+=100;
}
void santa(Mesh& m){
    Random rng{1094};
    V hip={0,.955f,.22f};
    auto jacket=[&](float u,float v){
        float a=tau*u;
        float w=.447f-.041f*bell(v-.32f,.153f)+.032f*bell(v-.658f,.16f)-.202f*smooth((v-.77f)*4.4f);
        float fold=.013f*sinf(9*a+2*v)+.007f*sinf(15*a-v*5)+.012f*sinf(34*v+2*sinf(3*a))*bell(v-.34f,.26f);
        return hip+V{(w+fold)*sinf(a),.91f*v-.09f,(.344f+.068f*bell(v-.44f,.29f)+fold-.147f*smooth((v-.7f)*3.5f))*cosf(a)+.081f*v};
    };
    patch(m,72,42,coat,12,jacket);
    for(float u:{.38f,.5f,.62f}){
        wire(m,32,[&](float t){return jacket(u,.04f+t*.79f);},.005f,velvet,12,5);
    }
    patch(m,64,6,leather,14,[&](float u,float v){
        return jacket(u,.208f+.105f*v)+V{sinf(tau*u),0,cosf(tau*u)}*.019f;
    });
    m.box({0,1.10f,.646f},{.185,.118,.04},brass,7);
    m.box({0,1.10f,.673f},{.148,.075,.02},leather,14);
    for(int d:{-1,1}){
        float s=float(d);
        auto arm=[&](float t){
            V elbow={s*.548f,1.233f,.482f};
            if(t<.56f)return cubic({s*.274f,1.566f,.248f},{s*.592f,1.55f,.232f},
                                      {s*.535f,1.322f,.328f},elbow,t/.56f);
            return cubic(elbow,{s*.561f,1.144f,.636f},{s*.549f,1.268f,.741f},
                         {s*.528f,1.302f,.886f},(t-.56f)/.44f);
        };
        auto sleeve=[&](float u,float t){
            V tangent=norm(arm(t+.001f)-arm(t-.001f));
            V ref=norm(lerp(Z,Y,smooth((t-.33f)*3)));
            V across=norm(cross(tangent,ref));
            float a=tau*u;
            float crease=bell(t-.57f,.234f)*(.014f*sinf(49*t+2.85f*cosf(a))+.009f*sinf(74*t-3*sinf(a)));
            float r=.181f-.059f*t+.024f*bell(t-.24f,.15f)+crease+.006f*sinf(5*a+t*9);
            return arm(t)+(across*sinf(a)+cross(across,tangent)*cosf(a))*r;
        };
        patch(m,36,56,coat,12,sleeve);
        wire(m,38,[&](float u){return sleeve(u,.268f);},.004f,velvet,12,5,Y);
        V wrist=arm(1);
        V ax=norm({-.15f*s,.33f,1});
        m.beam(wrist-ax*.145f,wrist+ax*.022f,.152f,trim,26,24);
        for(int j=0;j<780;j++){
            float a=rng.f()*tau;
            V n=norm({sinf(a),cosf(a),-.33f*cosf(a)+.15f*s*sinf(a)});
            tufts(m,rng,wrist+ax*rng.between(-.148f,.022f)+n*.151f,n,.024f,trim,2);
        }
        V hand=wrist+ax*.086f;
        m.oval(hand,{.112,.086,.123},leather,14,18,11);
        for(int j=0;j<4;j++)m.oval(hand+V{(.061f-.041f*j)*s,-.032f,.079f},{.03,.061,.059},leather,14);
        m.oval(hand+V{-.091f*s,.02,.034},{.042,.052,.092},leather,14);
        wire(m,24,[&](float t){return cubic(hand,{.514f*s,1.13f,1.16f},{.481f*s,1.18f,1.29f},{.431f*s,1.429f,1.46f},t);},.017f,leather,14);
        m.oval({.431f*s,1.429f,1.46f},white*.041f,brass,7);
        V knee={.234f*s,.934f,.895f};
        m.beam(hip+X*(s*.235f),knee,.19f,velvet,12,22,.16f);
        m.oval(knee,{.161,.172,.17},velvet,12,15,10);
        m.beam(knee,knee+V{0,-.4f,.123f},.148f,leather,14,20,.119f);
        m.oval(knee+V{0,-.267f,.127f},{.132,.099,.157},leather,14);
        auto lapel=[&](float t){return cubic({s*.23f,1.81f,.316f},{s*.489f,1.656f,.522f},{s*.059f,1.491f,.627f},{-.101f*s,1.127f,.65f},t);};
        wire(m,24,lapel,.086f,trim*.7f,26,13);
        for(int i=0;i<640;i++){
            float t=rng.f(),a=rng.f()*pi;
            V n={cosf(a),0,sinf(a)};
            tufts(m,rng,lapel(t)+n*.082f,n,.029f,trim,2);
        }
    }
    auto collar=[&](float u,float v){
        float a=tau*u,b=tau*v;
        V n={sinf(a),0,cosf(a)};
        return V{0,1.742f,.252f}+n*(.307f+.114f*cosf(b)+.009f*sinf(18*a+b))+Y*(.13f*sinf(b)-.051f*cosf(a));
    };
    patch(m,80,22,trim*.76f,26,collar);
    for(int i=0;i<3300;i++){
        float u=rng.f(),v=rng.between(-.23f,.26f);
        V n={sinf(tau*u)*cosf(tau*v),sinf(tau*v),cosf(tau*u)*cosf(tau*v)};
        if(cosf(tau*u)<.78f)tufts(m,rng,collar(u,v),n,.031f,trim*.89f,2);
    }
    head(m);
}
}
