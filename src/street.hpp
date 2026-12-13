#pragma once
#include "sculpt.hpp"

namespace Street {
const V enamel=rgb(0x1b302e), steel=rgb(0xb8bdba),timber=rgb(0x924421),pine=rgb(0x153f2c),red=rgb(0xb51614);
using Sculpt::wire;
enum Lot {Market, Fir, Bistro, Brownstone, Books, Park};
struct Plan {
    Lot lots[2]; int car; float carZ; unsigned seed;
};
Plan plan(unsigned seed,int block,int side){
    // Each block and curb has its own independent stream. Loading order cannot change a lot.
    unsigned key=(seed^((block+52u)*0x9e3779b9u))+(side>0?0xbdf793fu:0x38721d3u);
    Random r{key};r.f();r.f();
    Plan p{{Lot(r.pick(6)),Lot(r.pick(6))},r.pick(5),r.between(10.5f,16.5f),key};
    if(p.lots[0]==p.lots[1])p.lots[1]=Lot((p.lots[0]+2)%6);
    if(block%3==2 && (p.lots[1]==Brownstone||p.lots[1]==Bistro))p.lots[1]=Park;
    if((block==6&&side>0)||(block==15&&side<0))p.lots[0]=Market;
    if(block==1 && side>0)p.lots[0]=Fir;
    if(block==1 && side<0)p.lots[0]=Market;
    if(block==0){
        p.lots[0]=side<0?Bistro:Brownstone;
        if(side<0){p.car=0;p.carZ=r.between(11.8f,14.3f);}else {p.car=4;p.lots[1]=Fir;}
    }
    return p;
}
void rounded(Mesh& m,V p,V r,V c,int mat,float power=6){
    Sculpt::patch(m,32,16,c,mat,[&](float u,float v){
        float a=tau*u,b=pi*(v-.5f);
        V n={sinf(a)*cosf(b),sinf(b),cosf(a)*cosf(b)};
        float k=powf(powf(fabsf(n.x),power)+powf(fabsf(n.y),power)+powf(fabsf(n.z),power),-1.f/power);
        return p+n*r*k;
    });
}
void sedan(Mesh& m,V o,int kind,float dir){
    V paints[]={rgb(0xffaf16),rgb(0x34495c),rgb(0x782a24),rgb(0xb2ada5)};
    V paint=paints[kind],rubber=rgb(0x19181a);
    V f=Z*dir;
    m.shadow(o+Y*.024f,1.56f,3.52f,.98f);
    rounded(m,o+Y*.638f,{.956,.36,2.36},paint,35,8);
    rounded(m,o+Y*.94f+f*1.38f,{.873,.122,.901},paint,35,6);
    rounded(m,o+Y*1.23f-f*.125f,{.824,.374,1.344},paint,35,5);
    rounded(m,o+Y*1.256f-f*.125f,{.835,.287,1.359},rgb(0x101a23),36,5);
    rounded(m,o+Y*1.566f-f*.139f,{.754,.081,1.081},paint,35,6);
    if(kind==0){
        V box=o+Y*1.762f;
        m.box(box,{.62,.225,.28},enamel);
        for(float d:{1.f,-1.f}){
            V panel=box+Z*(d*.15f);
            m.box(panel,{.558,.167,.027},bulb*.45f,6);
            // Four small raised glyphs on each face of the roof lamp.
            constexpr int letters[]={0x7492,0x2bed,0x5aad,0x7497};
            for(int i=0;i<4;i++)for(int y=0;y<5;y++)for(int x=0;x<3;x++)
                if(letters[i]&(1<<(14-3*y-x)))m.box(panel+V{d*(.165f-.11f*i-.03f*(x-1)),.028f*(2-y),.02f*d},{.031,.029,.012},iron);
        }
    }
    for(float d:{-1.f,1.f}){
        V side=X*d;
        m.box(o+side*.955f+Y*.696f,{.02,.039,4.08},steel,7);
        m.box(o+side*.956f+Y*.413f,{.034,.044,3.99},steel,7);
        m.beam(o+side*.838f+Y*.968f,o+side*.796f+Y*1.557f,.052f,paint,35,6);
        for(float end:{-1.f,1.f}){
            V c=o+side*.84f+Y*.346f+f*(1.483f*end);
            m.oval(c,{.189,.368,.368},rubber,0,18,12);
            for(int k=0;k<3;k++){
                float r=.27f-.053f*k;
                m.oval(c+side*(.139f+k*.034f),{.053f,r,r},k==1?iron:steel,k==1?0:7,18,12);
            }
            m.beam(o+side*.767f+Y*.964f+f*(1.28f*end-.133f),
                o+side*.682f+Y*1.554f+f*(.92f*end-.133f),.051f,paint,35,7);
            m.box(o+side*.961f+Y*.858f+f*(.48f*end-.34f),{.061,.038,.19},steel,7);
            m.box(o+side*.965f+Y*.687f+f*(.937f*end),{.018,.476,.014},enamel);
        }
        if(!kind){
            for(int j=-12;j<=12;j++)
                m.box(o+side*.969f+Y*(j%2?.782f:.733f)+f*(.073f*j),{.014,.05,.072},iron);
            m.oval(o+side*.974f+Y*.588f+f*.452f,{.019,.108,.108},iron);
        }
        V light=o+side*.69f+Y*.788f+f*2.251f;
        m.oval(light,{.198,.174,.104},steel,7);
        for(float k:{-1.f,1.f}){
            V a=light+side*(k*.085f)+f*.072f;
            m.oval(a,{.081,.083,.051},bulb*.89f,6);
            m.glow(a+f*.066f,.684f,bulb*.53f);
        }
        m.glow(o+side*.61f+f*3.19f+Y*.04f,1.55f,{.57,.296,.097},4);
        m.box(o+side*.696f+Y*.731f-f*2.31f,{.251,.164,.07},{2.45,.034,.01},6);
        m.glow(o+side*.696f+Y*.731f-f*2.39f,.475f,{2.1,.015,.004});
        m.box(o+Y*.442f+f*(d*2.334f),{1.93,.116,.127},steel,7);
    }
    V grille=o+Y*.633f+f*2.38f;
    m.box(grille,{1.025,.322,.041},iron);
    for(int j=-3;j<=3;j++)m.box(grille+Y*(j*.046f)+f*.035f,{1.04,.017,.024},steel,7);
    for(int j=-2;j<=2;j++)m.box(grille+X*(j*.255f)+f*.048f,{.026,.329,.024},steel,7);
}
void hydrant(Mesh& m,V p){
    m.beam(p,p+Y*.781f,.147f,red,35,14,.127f);
    for(float h:{.05f,.567f,.718f})m.beam(p+Y*h,p+Y*(h+.048f),.183f,red,35,16);
    m.oval(p+Y*.77f,{.173,.119,.173},snow,5);
    m.beam(p+Y*.832f,p+Y*.928f,.049f,red,35);
    for(V n:{X,Z,Z*-1}){
        V c=p+Y*.417f;
        m.beam(c,c+n*.235f,.093f,red,35,12);
        m.oval(c+n*.237f,{.076,.075,.076},iron,7);
    }
    m.shadow(p+Y*.02f,.47f,.53f);
}
void bin(Mesh& m,V p){
    m.beam(p,p+Y*.824f,.22f,enamel,0,12,.283f);
    for(int k=0;k<14;k++){
        V d={cosf(k*tau/14),0,sinf(k*tau/14)};
        m.beam(p+d*.221f,p+Y*.841f+d*.283f,.018f,iron,7,4);
    }
    m.oval(p+Y*.84f,{.301,.064,.301},snow,5);
    m.oval(p+Y*.864f,{.226,.051,.226},iron*.25f);
}
void planter(Mesh& m,V p,Random& r){
    m.box(p+Y*.235f,{.64,.47,.64},enamel);
    m.box(p+Y*.45f,{.69,.11,.69},iron,7);
    for(int k=0;k<12;k++){
        float a=k*tau/12;
        V q=p+V{.233f*sinf(a),r.between(.49f,.75f),.233f*cosf(a)};
        m.oval(q,{.18,.21,.19},pine,10,7,4);
        m.oval(q+Y*.134f,{.16,.089,.155},snow,5,7,4);
        m.glow(q+X*.149f,.077f,bulb*.66f);
    }
}
void bench(Mesh& m,V p,float s){
    for(float d:{-1.f,1.f}){
        for(float a:{-1.f,1.f})m.box(p+V{a*.221f,.207f,d*.664f},{.066,.421,.061},iron);
        m.beam(p+Z*(d*.67f),p+V{.328f*s,.96f,d*.67f},.046f,iron,7,6);
    }
    for(int i=0;i<4;i++){
        m.box(p+V{s*(i*.14f-.21f),.439f,0},{.131,.081,1.83},timber,11);
        m.box(p+V{s*(i*.019f+.239f),.546f+i*.108f,0},{.084,.096,1.83},timber,11);
    }
    m.box(p+V{s*.318f,.952f,0},{.124,.058,1.84},snow,5);
    m.shadow(p+Y*.022f,.77f,1.46f);
}
void cafe(Mesh& m,V p,float s){
    for(float a:{-1.f,1.f}){
        V q=p+Z*(a*1.66f);
        m.beam(q,q+Y*.731f,.049f,iron,7);
        m.oval(q+Y*.734f,{.451,.042,.451},timber,11,16,6);
        m.oval(q+Y*.047f,{.238,.049,.238},iron);
        m.beam(q+Y*.744f,q+Y*.926f,.053f,bulb*.62f,6,9);
        m.glow(q+Y*.91f,.368f,bulb*.47f);
        for(float k:{-1.f,1.f}){
            V c=q+Z*(k*.676f);
            m.oval(c+Y*.409f,{.235,.043,.221},timber,11);
            for(float d:{1.f,-1.f})for(float b:{1.f,-1.f})
                m.beam(c+V{d*.16f,0,b*.142f},c+V{d*.127f,.411f,b*.12f},.024f,iron);
            wire(m,16,[&](float t){return c+V{.197f*cosf(pi*t),.4f+.482f*sinf(pi*t),k*.172f};},.034f,timber,11,6,Z);
            m.box(c+V{0,.718f,k*.174f},{.293,.152,.049},timber,11);
        }
    }
    V o=p-X*s*.841f;
    for(float d:{-1.f,1.f}){
        V a=o+V{d*.319f,0,0},b=o+Y*1.08f;
        for(float k:{-1.f,1.f})m.beam(a+Z*(k*.318f),b+Z*(k*.318f),.049f,timber,11,4);
        V u=X*d;
        m.quad(a-Z*.3f,a+Z*.3f,b+Z*.3f,b-Z*.3f,enamel);
        for(float h:{.162f,.98f})m.box(lerp(a,b,h),{.064,.073,.691},timber,11);
        for(int k=0;k<7;k++)m.box(lerp(a,b,.35f+.067f*k)+u*.013f,{.015,.014,k%3==0?.221f:.371f},white*.78f);
    }
}
void stoop(Mesh& m,float s,float z){
    V side=X*s,p={s*9.84f,.162f,z},stone=rgb(0x897562);
    for(int k=0;k<7;k++){
        float h=.162f*(k+1);
        V a=p+side*(.225f+.448f*k);
        m.box(a+Y*(h*.5f),{.45f,h,2.39},stone);
        m.box(a+Y*h,{.46,.035,2.41},snow,5);
    }
    V door=p+side*3.06f;
    m.box(door+Y*2.44f,{.17,2.82,1.88},timber,11);
    m.box(door+Y*2.42f-side*.089f,{.074,2.51,1.54},enamel);
    m.box(door+Y*3.415f-side*.13f,{.06,.39,1.41},bulb*.36f,6);
    for(int k=0;k<24;k++){
        float a=k*tau/24;
        V q=door-side*.239f+Y*(2.57f+.362f*cosf(a))+Z*(.362f*sinf(a));
        m.oval(q,white*.113f,pine,10,6,4);
        if(k%3==0)m.glow(q-side*.113f,.138f,bulb*.62f);
    }
    for(float d:{1.f,-1.f}){
        V q=p+Z*(1.088f*d),a=q+Y*1.096f,b=a+side*2.98f+Y*1.073f;
        m.beam(a,b,.079f,pine,10);
        m.beam(a+Y*.066f,b+Y*.066f,.041f,snow,5);
        for(int i=0;i<=16;i++){
            V top=lerp(a,b,i/16.f);
            m.beam(top-Y*1.04f,top,.023f,iron,7,5);
            m.glow(top-Z*.068f,.128f,bulb*.83f);
        }
        V lamp=door+Y*2.88f+Z*(d*1.241f)-side*.221f;
        m.box(lamp,{.187,.376,.187},bulb*.79f,6);
        m.glow(lamp-side*.149f,.823f,bulb*.53f);
        m.box(lamp+Y*.22f,{.261,.077,.261},iron);
        V fence=q+Z*(d*1.77f);
        m.box(fence+Y*.944f,{.04,.055,3.43},iron);
        for(int i=-8;i<=8;i++)m.box(fence+Z*(i*.21f)+Y*.49f,{.025,.98,.028},iron);
    }
}
void kioskBooks(Mesh& m,V p){
    for(int j=0;j<3;j++){
        V q=p+Z*(j*.81f-.81f);
        m.box(q+Y*.54f,{.58,1.08,.75},rgb(j==1?0x354b65:0x8e3320),35);
        for(float d:{-1.f,1.f}){
            m.box(q+Y*.72f+X*(.296f*d),{.04,.532,.624},iron);
            m.box(q+Y*.718f+X*(.32f*d),{.024,.456,.53},rgb(0xc5b591));
            for(int k=0;k<6;k++)m.box(q+Y*(.597f+k*.042f)+X*(.334f*d),{.009,.019,.388},iron);
        }
        m.box(q+Y*1.114f,{.605,.073,.775},snow,5);
    }
}
void sidewalk(Mesh& m,int block,int side,Plan p){
    float s=float(side),z=block*28.f;
    Random r{p.seed^42871331u};
    for(int j=0;j<2;j++){
        float center=z+7+14*j;
        V a={s*10.433f,.165f,center};
        switch(p.lots[j]){
            case Brownstone:stoop(m,s,center);break;
            case Bistro:cafe(m,a,s);break;
            case Books:kioskBooks(m,a);break;
            case Park:bench(m,a,s);break;
            default:break;
        }
        if(p.lots[j]!=Market && p.lots[j]!=Brownstone){
            planter(m,a+Z*3.34f,r);
            if(r.pick(2))planter(m,a-Z*3.34f,r);
        }
        V curb={s*6.955f,.166f,center+r.between(1.19f,4.35f)};
        if(j==0 && block==0)hydrant(m,curb);
        else switch(r.pick(4)){
            case 0:hydrant(m,curb);break;
            case 1:bin(m,curb);break;
            case 2:planter(m,curb,r);break;
            default:break;
        }
    }
    if(p.car<3)sedan(m,{s*5.06f,.008f,z+p.carZ},p.car,s);
}
}
