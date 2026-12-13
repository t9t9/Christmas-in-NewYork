#pragma once
#include "mesh.hpp"
#include "street.hpp"

namespace City {
constexpr float pitch=28;
const V wood=rgb(0x864127),stone=rgb(0x82756a),fir=rgb(0x153b2b);
void tank(Mesh& m,V p,float r){
    for(int j=0;j<4;j++){
        V u={cosf(pi*.5f*j),0,sinf(pi*.5f*j)},v={-u.z,0,u.x};
        m.beam(p+u*r,p+u*(r*.79f)+Y*2,.09f,iron);
        m.beam(p+u*r,p+v*(r*.79f)+Y*2,.044f,iron);
    }
    m.beam(p+Y*2,p+Y*(2+2*r),r,rgb(0x513831),11,18);
    for(int j=0;j<5;j++){
        float y=2+j*r*.47f;
        m.beam(p+Y*y,p+Y*(y+.075f),r+.035f,iron,0,18);
    }
    m.beam(p+Y*(2+2*r),p+Y*(2+2.55f*r),r+.15f,snow,5,18,.01f);
}
void escape(Mesh& m,float x,float z,float y,int side,int floor){
    float s=float(side);
    V p={x-s*.77f,y,z};
    m.box(p,{1.65,.11,5.2},iron);
    m.box(p+V{-.82f*s,.94,0},{.062,.06,5.2},iron);
    m.box(p+V{-.82f*s,.978,0},{.07,.026,5.21},snow,5);
    m.box(p+V{-.82f*s,.19,0},{.045,.043,5.2},iron);
    for(int i=-12;i<=12;i++){
        float t=i*.212f;
        m.box(p+V{-.82f*s,.47,t},{.028,.94,.029},iron);
    }
    for(int d:{-1,1}){
        m.box(p+V{0,.94,2.55f*d},{1.68,.05,.05},iron);
        m.beam(p+V{s*.77f,-.94f,2.35f*d},p+V{-s*.72f,0,2.35f*d},.058f,iron);
        if(floor>0){
            float dir=floor%2?1.f:-1.f;
            V a=p+V{-s*.33f+.36f*d,0,1.86f*dir};
            m.beam(a,a+V{0,-3.5f,-2.54f*dir},.055f,iron,0,4);
            m.beam(a+Y*.8f,a+V{0,-2.7f,-2.54f*dir},.032f,iron);
            for(int i=0;i<4;i++)m.box(a+V{0,.4f-.875f*i,-.635f*dir*i},{.032,.8,.032},iron);
        }
    }
    if(floor>0)for(int j=1;j<=12;j++)
        m.box(p+V{-s*.33f,-3.5f*j/13,(floor%2?1.f:-1.f)*(1.86f-2.54f*j/13)},{.75,.045,.2},iron);
}
void roofPlant(Mesh& m,V p,float s){
    const V zinc=rgb(0x69747a);
    m.box(p+Y*.19f,{4.3,.36,2.6},iron);
    m.box(p+Y*.89f,{3.96,1.22,2.28},zinc);
    m.box(p+Y*1.54f,{4.07,.1,2.37},snow,5);
    m.shadow(p+Y*.02f,4.3f,2.7f);
    for(int d:{-1,1}){
        V fan=p+V{d*.98f,1.6f,0};
        m.oval(fan,{.82,.048,.82},iron,0,20,4);
        for(int k=-4;k<=4;k++){
            float u=.17f*k,v=sqrtf(.655f-u*u);
            m.beam(fan+V{u,.059f,-v},fan+V{u,.059f,v},.019f,zinc,0,4);
        }
        for(int k=0;k<8;k++)
            m.box(p+V{0,.52f+.119f*k,d*1.15f},{3.58,.067,.05},iron);
    }
    for(int j=0;j<2;j++){
        V start=p+V{0,.28f,1.7f+j*.37f},bend=start-X*(s*(5.3f+j*.42f));
        m.beam(start,bend,.12f,zinc,7,10);
        m.beam(bend,bend+Z*5,.12f,zinc,7,10);
        m.beam(bend+Z*5,bend+Z*5-Y*.28f,.12f,zinc,7,10);
    }
    V hatch=p+Z*9;
    m.box(hatch+Y*1.37f,{3.7,2.74,3.95},rgb(0x704638),2);
    m.box(hatch+Y*2.8f,{3.96,.19,4.17},snow,5);
    m.box(hatch+V{0,1.1,-2},{1.2,2.2,.11},iron);
    m.box(hatch+V{0,2.39,-2.12},{.49,.14,.19},bulb,6);
    m.glow(hatch+V{0,2.39,-2.28},.87f,bulb*.57f);
    m.glow(hatch-Z*2.63f+Y*.07f,2.8f,{.37,.16,.045},4);
    m.shadow(hatch+Y*.02f,3.9f,4.5f);
}
void building(Mesh& m,int i,int side,Random& rnd,const Street::Plan& plan){
    float s=float(side),x=13*s,z=i*pitch-1.75f;
    int floors=5+rnd.pick(5);
    if(i==1 && side<0)floors=6;
    if(i==10 && side>0)floors=7;
    if(i==20 && side<0)floors=8;
    float h=4+floors*3.5f;
    bool alley=(i%3==2);
    int bays=alley?6:8;
    float len=bays*3.5f,mid=z+len*.5f;
    V tint=lerp(rgb(0x94857b),white,rnd.f()),brick=lerp(rgb(0x87503b),rgb(0x493633),rnd.f());
    m.box({x+9.06f*s,h/2,mid},{18,h,len},brick,2);
    for(int j=0;j<bays;j++){
        float center=z+j*3.5f+1.75f,a=center-s*1.75f,b=center+s*1.75f;
        // Ground floor storefront and sloped canvas awning.
        auto kind=plan.lots[j/4];
        float brightness=rnd.between(.72f,1.27f);
        if(kind==Street::Brownstone){
            if(j%4!=2){
                m.quad({x,.55f,a},{x,.55f,b},{x,3.87f,b},{x,3.87f,a},{brightness,.88,.1},1,X*-s);
                m.box({x-.16f*s,1.02f,center},{.33,.17,1.85},stone);
            }
        }else{
            int mat=kind==Street::Bistro?33:(kind==Street::Market?3:32);
            m.quad({x,0,a},{x,0,b},{x,3.82f,b},{x,3.82f,a},white*brightness,mat);
            m.box({x-s*.12f,2,a},{.27,4,.25},rgb(0x24332b));
            V canvas=((i+j/3)%2)?rgb(0x711e22):rgb(0x164234);
            m.quad({x-s*1.16f,3,a},{x-s*1.16f,3,b},{x,3.63f,b},{x,3.63f,a},snow,5,Y);
            if(kind==Street::Bistro)
                m.quad({x-s*1.15f,2.58f,a},{x-s*1.15f,2.58f,b},{x-s*1.15f,3,b},{x-s*1.15f,3,a},white,34);
            else m.box({x-s*1.15f,2.89f,center},{.06,.23,3.52},canvas);
        }
        for(int f=0;f<floors;++f){
            float y=4+f*3.5f;
            V light=white*rnd.between(.72f,1.3f);
            if(rnd.f()<.56f)light=V{.11f,.14f,.19f}*rnd.between(.27f,1.25f);
            // Tint and brightness of each interior vary separately from the masonry.
            m.quad({x,y,a},{x,y,b},{x,y+3.5f,b},{x,y+3.5f,a},
                   {light.x,tint.x,rnd.f()},1,X*-s);
            m.box({x-s*.158f,y+.49f,center},{.33,.14,1.85},stone);
            m.box({x-s*.175f,y+.572f,center},{.36,.05,1.89},snow,5);
            m.box({x-s*.102f,y+2.99f,center},{.25,.16,2.03},stone*tint);
            if((i+j)%4==0)m.box({x-s*.1f,y+1.65f,a},{.26,3.5,.24},stone*tint);
            if(j==2+(i+3)%3 || (j==6 && bays==8 && i%4==0))escape(m,x,center,y+.04f,side,f);
        }
    }
    for(float y:{4.f,h-1.f,h}){
        m.box({x-s*.18f,y,mid},{.56,.31,len+.04f},stone*tint);
        m.box({x-s*.21f,y+.19f,mid},{.68,.083,.69},stone);
        m.box({x-s*.23f,y+.21f,mid},{.67,.07,len},snow,5);
    }
    m.box({x+s*9,h+.03f,mid},{18,.14,len},snow,22);
    roofPlant(m,{x+s*13,h+.103f,mid-4.5f},s);
    for(int d:{-1,1}){
        m.box({x+s*9,h+.2f,mid+d*(len/2-.1f)},{18,.47,.28},stone);
        m.box({x+s*9,h+.46f,mid+d*(len/2-.1f)},{18,.061,.3},snow,5);
    }
    if(rnd.f()<.81f)tank(m,{x+6*s,h,mid+4},rnd.between(1.35f,2.12f));
    for(int j=0;j<5;j++){
        float cx=x+s*rnd.between(1.7f,9.5f),cz=mid+rnd.between(-8,8);
        if(fabsf(cz-mid-4)<2.6f)cx=x+s*2.3f;
        m.shadow({cx,h+.13f,cz},1.31f,1.66f);
        m.box({cx,h+.85f,cz},{.8,1.7,1.23},brick,2);
        m.box({cx,h+1.7f,cz},{.96,.18,1.43},stone);
        m.box({cx,h+1.84f,cz},{.99,.11,1.47},snow,5);
        if(j<2) m.glow({cx,h+1.9f,cz},1.45f,{.35f,.39f,.42f},2);
    }
    {
        float hei=rnd.between(15,36);
        float xx=s*(41+rnd.between(-2,2)),zz=mid+rnd.between(-5,5);
        m.box({xx,hei*.5f,zz},{15,hei,21},rgb(0x453831),9);
        m.box({xx,hei+.04f,zz},{15,.1,21},snow,22);
        m.box({xx,hei+1.9f,zz},{8,3.8,10},iron,20);
        m.box({xx,hei+3.87f,zz},{8.36,.16,10.36},snow,22);
        for(int k=-1;k<=1;k++){
            V fan={xx+1.8f*k,hei+4.07f,zz};
            m.box(fan,{1.61,.36,2.27},iron);
            m.oval(fan+Y*.17f,{.7,.12,.7},rgb(0x54595b),0,12,4);
        }
        if(i%3!=side)tank(m,{xx+3,hei,zz+7},1.57f);
    }
}
// Distant blocks share one cached mesh per cross street. Dimensions in metres.
void skyline(Mesh& m,int row){
    Random r{unsigned(row+103)*374761393u};
    float z=row*42.f;
    if(row==20 || row==-17){
        float y=0,w=59;
        for(float rise:{42.f,23.f,109.f,16.f,14.f,13.f,9.f}){
            m.box({0,y+rise*.5f,z},{w,rise,w},rgb(0x947d63),20);
            for(int j=-3;j<=3;j++){
                float u=j*w*.138f;
                for(float d:{-1.f,1.f}){
                    V col=y>165?bulb*.53f:rgb(0x9f8a71);
                    m.box({u,y+rise*.5f,z+w*.5f*d},{w*.032f,rise,.85f},col,y>165?6:0);
                }
            }
            y+=rise;m.box({0,y,z},{w+.5f,.82f,w+.5f},bulb*(y>160?.78f:.26f),6);
            w*=.814f;
        }
        m.beam({0,y,z},{0,y+24,z},5,bulb*.62f,6,12,2.1f);
        m.beam({0,y+24,z},{0,y+61,z},1.28f,white*1.45f,6,8,.21f);
        m.glow({0,y+61,z},4,{6,.07,.02});
    }
    for(int side:{-1,1})for(int j=0;j<20;j++){
        float x=side*(73+j*43+r.between(-3,3)),cz=z+r.between(-3,3);
        float w=r.between(21,35),l=r.between(22,35);
        float h=18+powf(r.f(),3.5f)*(j==0?51:166);
        bool deco=r.f()<.45f;
        if(j==1 && (row+24)%8==(side>0?5:3)){h=142;deco=true;}
        if(j==3 && (row+side)%9==0){h=206;deco=false;}
        if(j<3 && (row+side+24)%5==0)h*=.47f;
        V color=deco?lerp(rgb(0x654a3e),rgb(0xbaac95),r.f()):lerp(rgb(0x243241),rgb(0x567686),r.f());
        float mat=deco?20:21;
        auto floor=[&](float y,float rise){
            m.box({x,y+rise*.5f,cz},{w,rise,l},color,mat);
            m.box({x,y+rise+.06f,cz},{w+.29f,.13f,l+.29f},snow,22);
        };
        floor(0,h);
        if(deco && h>68){
            for(int k=0;k<3;k++){
                w*=.79f;l*=.79f;
                float rise=k==0?13:8;
                floor(h,rise);h+=rise;
                m.box({x,h-.6f,cz},{w+.32f,.68,l+.32f},bulb*.51f,6);
            }
            m.beam({x,h,cz},{x,h+11,cz},w*.43f,gold,7,8,.83f);
            m.beam({x,h+10,cz},{x,h+27,cz},.42f,bulb*.55f,6,6,.12f);
            h+=27;
        }else{
            if(h>90)m.box({x,h-.94f,cz},{w+.1f,.38,l+.1f},V{.9f,1.36f,1.73f},6);
            w*=.53f;l*=.52f;floor(h,4);h+=4;
        }
        if(h>110)m.glow({x,h+.26f,cz},1.47f,{6,.045f,.02f});
    }
}
void avenueLOD(Mesh& m,int i){
    float z=i*28.f+12;
    m.box({0,-.36f,z},{110,.62,28.1},iron,23);
    for(int d:{-1,1}){
        float h=24+3.5f*((i+64+d)%4);
        m.box({d*22.f,h/2,z},{18,h,26},stone,20);
        m.box({d*22.f,h+.06f,z},{18,.15,26},snow,22);
        m.box({d*42.f,h*.62f,z},{16,h*1.24f,24},iron,21);
        for(float offset:{-7.f,7.f}){
            m.box({d*9.f,1.6f,z+offset},{3.2f,3.2f,6.4f},wood,11);
            m.box({d*9.f,3.26f,z+offset},{3.4f,.15f,6.6f},snow,5);
            m.box({d*7.33f,1.68f,z+offset},{.12f,1.1f,6.f},bulb*.72f,6);
            m.glow({d*6.7f,5.4f,z+offset},2.5f,bulb,9);
        }
    }
}
void tree(Mesh& m,V base,float h,Random& r){
    m.shadow(base+Y*.032f,h*.32f,h*.32f);
    m.glow(base+Y*(h*.49f),h*.56f,{.083,.037,.007},5);
    m.beam(base,base+Y*h,h*.038f,wood,11,8,.04f);
    int tiers=int(8+h*.98f);
    for(int j=0;j<tiers;j++){
        float t=j/float(tiers),y=h*(.09f+.86f*t),rad=h*.243f*(1-t);
        V c=base+Y*y;
        m.beam(c,c+Y*(h*.22f*(1-.56f*t)),rad*.89f,fir*r.between(.67f,1.03f),10,15,.02f);
        int n=int(14+rad*12);
        for(int k=0;k<n;k++){
            float a=tau*(k+r.f())/n;
            V d={cosf(a),0,sinf(a)},u={-d.z,0,d.x};
            V p=c+d*rad*r.between(.76f,1.08f)-Y*r.between(0,h*.04f);
            V q=c+d*.43f*rad+Y*h*.063f;
            V w=u*(.06f+rad*.21f);
            m.quad(p-w,p+w,q+w*.27f,q-w*.27f,fir*r.between(.63f,1.37f),10,norm(d+Y));
            if(k%3==0)m.oval(p,{.067,.078,.067},r.f()<.6f?rgb(0xc00718):gold,7,5,3);
            if(k%2==0)m.glow(p+d*.062f,.14f,bulb*r.between(.4f,1.36f));
        }
    }
    for(int j=0;j<h*26;j++){
        float t=j/(h*26),a=t*tau*6,rad=h*.247f*(1-t);
        V p=base+V{cosf(a)*rad,h*(.11f+.84f*t),sinf(a)*rad};
        m.glow(p,.134f,bulb*r.between(.62f,1.7f));
    }
    V crown=base+Y*(h*1.04f);
    for(int j=0;j<5;j++){
        float a=j*tau/5;
        m.beam(crown,crown+V{sinf(a),cosf(a),0}*(h*.062f),h*.019f,bulb,6,5,.001f);
    }
    m.glow(crown,h*.16f,bulb*.84f);
}
void kiosk(Mesh& m,float s,float z,Random& rnd){
    float x=s*8.6f;
    V p={x,.18f,z},u=X*s,oak=wood*rnd.between(.76f,1.28f);
    m.shadow(p+Y*.025f,2.6f,3.6f);
    m.box(p+u*1.2f+Y*.52f,{2.4,1.04,4.6},oak,11);
    m.box(p+u*2.3f+Y*1.28f,{.18,2.56,4.6},oak,11);
    m.box(p+u*1.f+Y*1.04f,{2.32,.09,4.65},wood,11);
    V mid=p+u*.32f;
    m.glow(p-u*.18f+Y*1.72f,2.93f,{.154,.062,.011},5);
    for(int i=0;i<8;i++){
        float y=.112f+i*.115f;
        m.box(p-u*.005f+Y*y,{.031,.009,4.58},iron);
    }
    for(int i=0;i<11;i++){
        float pos=rnd.between(-2.f,2.f),height=rnd.between(.12f,.25f);
        V item=p+Y*1.09f+Z*pos;
        m.beam(item,item+Y*height,.081f,i%3==0?gold:rgb(0x6a2418),7,8,.07f);
        m.beam(item+Y*height,item+Y*(height+.041f),.077f,gold,7,8,.032f);
    }
    m.quad(mid-Z*2.24f+Y,mid+Z*2.24f+Y,mid+Z*2.24f+Y*2.59f,mid-Z*2.24f+Y*2.59f,white*1.2f,4);
    for(int d:{-1,1}){
        V end=p+Z*(2.25f*d);
        m.box(end+u*1.2f+Y*1.25f,{2.4,2.5,.11},oak,11);
        for(int k=0;k<10;k++)m.box(end+u*(k*.25f)+Y*1.24f,{.032,2.48,.127},oak*.67f);
        for(float y:{.32f,2.28f})m.box(end+u*1.21f+Y*y,{2.51,.123,.176},oak*.9f);
        for(int k=0;k<20;k++){
            float a=tau*k/20;
            V wreath=end+u*(1.2f+.42f*sinf(a))+Y*(1.47f+.42f*cosf(a))+Z*(d*.143f);
            m.oval(wreath,{.155,.141,.126},fir,10,5,4);
            if(k%2==0)m.glow(wreath+Z*(.123f*d),.119f,bulb*.61f);
        }
        m.box(end+u*1.2f+Y*1.928f+Z*(d*.272f),{.371,.14,.057},rgb(0x98191b));
        V a=p-u*.47f+Y*3.79f,b=p-u*.47f+Y*2.55f+Z*(2.67f*d);
        m.quad(a,b,b+u*3.31f,a+u*3.31f,snow,5,norm(Y+Z*(.46f*d)));
        m.beam(a-Y*.075f,b-Y*.075f,.118f,wood,11,5);
        m.beam(a-u*.09f-Y*.17f,b-u*.09f-Y*.17f,.11f,fir,10,6);
        for(int k=0;k<15;k++)
            m.glow(lerp(a,b,k/15.f)-u*.2f-Y*.17f,.149f,bulb*rnd.between(.35f,.9f));
        for(int k=0;k<8;k++) m.glow(b+u*(k*.4f),.15f,bulb*.43f);
    }
    for(int k=0;k<19;k++){
        float t=k/18.f;
        V pt=p-u*.03f+Z*(4.5f*t-2.25f)+Y*(.97f-.41f*sinf(pi*t));
        m.oval(pt,{.12,.14,.19},fir,10,5,3);
        m.glow(pt-u*.125f,.125f,bulb*.51f);
    }
}
void lamp(Mesh& m,float s,float z){
    V p={s*6.72f,.18f,z},top=p+Y*5.7f;
    m.beam(p,top,.097f,iron,7,8,.049f);
    m.beam(p,p+Y*.68f,.2f,iron,7,8,.124f);
    Sculpt::wire(m,24,[&](float t){
        return top+V{-.36f*s*(1-cosf(t*pi)),.74f*sinf(t*pi)+.23f*t,0};
    },.052f,iron,7,7,Z);
    Sculpt::scroll(m,top+V{-.306f*s,.448f,0},X*(-s),Y,.259f,pi,-1.41f,.033f,iron);
    for(float h:{.178f,.638f,.776f,5.39f})
        m.beam(p+Y*h,p+Y*(h+.071f),h>1?.092f:.171f,iron,7,12);
    V light=top+V{-.72f*s,-.1,0};
    m.beam(light+Y*.32f,light+Y*.15f,.1f,iron,7,8,.33f);
    m.oval(light,{.18,.25,.18},bulb*2,6);
    m.glow(p+Y*.102f,4.1f,{.109,.045,.016},4);
    m.glow(light,4.1f,{.132,.063,.021},5);
    m.glow(light-Z*.17f,1.36f,bulb*.44f);
    m.glow(light+Z*.17f,1.21f,bulb*.33f);
}
void strand(Mesh& m,float z,float y,int n){
    V prev;
    for(int j=0;j<=96;j++){
        float t=j/96.f,x=t*26-13;
        V q={x,y-(1.5f+.55f*n)*sinf(t*pi)+.38f*n*n,z+n*4*sinf(t*pi)};
        if(j>0 && j%4==0)m.beam(prev,q,.016f,iron,18,3);
        if(j%4==0)prev=q;
        m.glow(q-Y*.04f,.143f,bulb*(j%3==0?.88f:.56f),6);
    }
}
void block(Mesh& m,int i,unsigned seed){
    Random rnd{10032+unsigned(i+12)*3956707u};
    float z=i*pitch;
    m.quad({-6.5,0,z},{6.5,0,z},{6.5,0,z+28},{-6.5,0,z+28},white,8,Y);
    for(int side:{-1,1}){
        float s=float(side);
        auto plan=Street::plan(seed,i,side);
        building(m,i,side,rnd,plan);
        Street::sidewalk(m,i,side,plan);
        m.box({s*9.75f,.079f,z+14},{6.5,.16,28},snow,5);
        lamp(m,s,z+6);
        lamp(m,s,z+20);
        Random decor{plan.seed};
        for(int j=0;j<2;j++){
            float cz=z+9+14*j;
            if(plan.lots[j]==Street::Fir)tree(m,{s*10.5f,.17f,cz-2},decor.between(5,9),decor);
            else if(plan.lots[j]==Street::Market)kiosk(m,s,cz,decor);
        }
        if(i==0||decor.pick(3))tree(m,{s*10.3f,.17f,z+14},decor.between(2.45f,4.9f),decor);
        if(side==1 && i%2==0){
            for(int j=0;j<4;j++)m.glow({4.56f,.06f,z+6+.27f*j},1.17f,{.53,.43,.35},2);
            m.beam({4.61f,.001f,z+6.4f},{4.61f,.032f,z+6.4f},.38f,iron,7,14,.01f);
        }
        m.glow({s*5.2f,3.6f,z+14},9.9f,{.055,.025,.008},5);
        if(i%3==1){
            V p={s*6.69f,0,z+26};
            m.beam(p,p+Y*5.8f,.09f,iron);
            m.beam(p+Y*5.65f,p+Y*5.65f-X*(s*3.3f),.06f,iron);
            V light=p+Y*5.1f-X*(s*3.24f);
            m.box(light,{.42,1.18,.45},rgb(0xb27616));
            for(int j=-1;j<2;j++){
                V col=j==1?V{5,.043f,.014f}:iron*.4f;
                m.oval(light+Y*(.34f*j)-Z*.22f,{.131,.131,.05},col,j==1?6:0);
            }
            m.glow(light+Y*.34f-Z*.26f,.67f,{4,.055,.012});
        }
    }
    for(int n=-1;n<2;n++)strand(m,z+2,9.75f,n);
    strand(m,z+16,9.35f,0);
}
}
