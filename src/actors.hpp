#pragma once
#include "carriage.hpp"
namespace Actors {
void present(Mesh& m,V p,V size,int id,float angle=0){
    parcel(m,p,size,id%5,angle,.06f*sinf(id*27.f));
}
void people(Mesh& m,V eye,float t){
    int block=int(floorf(eye.z/28));
    V colors[]={rgb(0x291e1c),rgb(0x1d222d),rgb(0x604237),rgb(0x85634b),rgb(0x882a23),rgb(0x203232),rgb(0x9e8e7d),rgb(0x252121)};
    for(int j=block-3;j<=block+3;j++){
        Random r{unsigned(j+200)*1943269u};
        for(int i=0;i<10;i++){
            float s=i%2?-1.f:1.f;
            float z=j*28+(i/2+.5f)*5.6f+r.between(-.4f,.4f),x=s*r.between(7.62f,8.02f);
            float a=t*r.between(.68f,.98f)+r.f()*tau;
            float dir=cosf(a*.51f)>0?1.f:-1.f;
            z+=1.98f*sinf(a*.51f);
            V p={x,fabsf(x)>6.51f?.17f:.01f,z};
            float scale=r.between(.84f,1.09f),stride=sinf(5.3f*a)*.265f;
            V cloth=colors[r.pick(8)],scarf=colors[r.pick(8)];
            if(length(p-eye)>68)continue;
            m.shadow(p+Y*.017f,.65f,.85f,.89f);
            V hip=p+Y*(.84f*scale+.04f*fabsf(sinf(a*5.3f)));
            V collar=hip+Y*(.554f*scale);
            float hem=i%3==0?.28f:.115f;
            m.beam(hip-Y*hem,hip+Y*.16f,.242f,cloth,0,10,.175f);
            m.beam(hip+Y*.16f,collar,.176f,cloth,0,10,.213f);
            m.oval(collar,{.236,.096,.176},cloth,0,10,6);
            V head=collar+Y*.187f,skin=rgb(0xc28767);
            m.oval(head,{.106,.142,.111},skin,0,10,7);
            m.oval(head+V{0,.036f,-.037f*dir},{.116,.143,.093},iron*.83f,0,10,7);
            if(i%4!=1){
                m.oval(head+Y*.108f,{.127,.099,.129},scarf,0,10,6);
                m.beam(head+Y*.057f,head+Y*.108f,.135f,scarf*1.3f,0,10,.132f);
                if(i%3==0)m.oval(head+Y*.207f,{.049,.047,.051},scarf*1.4f,0,7,4);
            }
            m.oval(collar+Y*.068f,{.151,.072,.154},scarf,0,10,6);
            if(length(eye-p)<27){
                V axis=Z*dir;
                m.beam(collar+Y*.051f+axis*.127f,hip+V{.079f,.249f,dir*.198f},.058f,scarf,0,7);
                m.oval(head+axis*.107f,{.019,.024,.02},skin,0,6,4);
                for(int k=0;k<5;k++)m.oval(hip+Y*(k*.103f)+axis*.19f,{.011,.011,.011},gold,7,6,4);
                for(int d:{-1,1}){
                    m.oval(head+V{d*.038f,.028f,dir*.104f},{.013,.006,.008},iron,0,5,3);
                    m.oval(head+X*(d*.104f),{.018,.037,.018},skin,0,6,4);
                }
            }
            for(int d:{-1,1}){
                V foot=p+V{d*.098f,.071f+.086f*max(0.f,cosf(5.3f*a)*dir*d),d*stride};
                V knee=lerp(hip,foot,.55f)+V{.04f*d,0,.073f*dir};
                m.beam(hip+X*(d*.104f),knee,.102f,iron*.65f,0,6,.071f);
                m.beam(knee,foot,.074f,iron*.66f,0,6,.061f);
                m.oval(foot+Z*(dir*.042f),{.067,.069,.144},leather*.62f,0,8,4);
                V arm=hip+V{d*.219f,.51f*scale,0},hand=arm+V{.083f*d,-.568f*scale,-.67f*stride*d};
                V elbow=lerp(arm,hand,.54f)+V{d*.035f,.015f,-dir*.061f};
                m.oval(arm,{.092,.089,.095},cloth,0,7,4);
                m.beam(arm,elbow,.089f,cloth,0,8,.076f);
                m.oval(elbow,{.078,.077,.077},cloth,0,7,4);
                m.beam(elbow,hand,.076f,cloth,0,8,.061f);
                m.oval(hand,{.061,.078,.061},leather,0,6,4);
                if(i%4==0 && d==1){
                    m.box(hand-Y*.283f,{.134,.28,.306},rgb(0x976347),15);
                    for(int k:{-1,1})m.beam(hand,hand-Y*.152f+Z*(k*.093f),.009f,leather);
                }
            }
        }
    }
}
}
