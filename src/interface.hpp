#pragma once
#include "renderer.hpp"
#include <cwchar>
using namespace Gdiplus;
using std::wstring;

struct Session {
    Flight s{};
    bool title=true,paused=false,help=false,hud=true,mute=false,quit=false,shot=false;
    int select=0,view=0;
    float clock=0,orbit=0,tilt=0,zoom=1;
    bool held[256]{},drop=false,drag=false,full=false;
    int mouseX=0,mouseY=0;
    void start(bool free){
        night_init(&s,free);
        paused=title=help=drop=drag=false;hud=true;view=0;orbit=tilt=0;zoom=1;clock=0;
    }
    void press(int k){
        if(k==VK_F12)shot=true;
        if(k=='M')mute=!mute;
        if(title){
            if(k==VK_ESCAPE)quit=true;
            if(k==VK_UP || k==VK_DOWN || k=='W'||k=='S')select=1-select;
            if(k==VK_RETURN || k==VK_SPACE || k=='F')start(k=='F'||select);
        }else if(s.state!=0){
            if(k==VK_RETURN||k=='R') start(false);
            if(k==VK_ESCAPE)title=true;
            if(k=='F')start(true);
        }else{
            if(k==VK_ESCAPE||k=='P'){paused=!paused;drop=false;}
            if(k=='R')start(s.free);
            if(paused){if(k=='T'){title=true;paused=false;}return;}
            if(k=='C'){view=(view+1)%3;orbit=tilt=0;zoom=1;}
            if(k=='H'){help=!help;hud=true;}
            if(k=='V')hud=!hud;
            if(k==VK_SPACE)drop=true;
        }
    }
    int input()const{
        return (held['A']||held[VK_LEFT]?1:0)|(held['D']||held[VK_RIGHT]?2:0)|
            (held['W']?4:0)|(held['S']?8:0)|(held['E']||held[VK_UP]?16:0)|
            (held['Q']||held[VK_DOWN]?32:0)|(held[VK_SHIFT]?64:0)|(held[VK_CONTROL]?128:0);
    }
    Camera camera(float aspect)const{
        Camera cam;
        if(title){cam.look({0,8,0},{0,8,1},57,aspect);return cam;}
        V p=s.p;
        float yaw=(view==2?.69f:.298f)+orbit;
        float radius=(view==2?10.2f:7.85f)*zoom;
        float elevate=(view==2?.38f:.266f)+tilt;
        V origin=p+Y*1.24f;
        V pos=origin+V{sinf(yaw)*cosf(elevate),sinf(elevate),-cosf(yaw)*cosf(elevate)}*radius;
        float bound=10.83f+clamp(p.y-36.f,0.f,32.f);
        pos.x=clamp(pos.x,-bound,bound);pos.y=max(1.11f,pos.y);
        float pullback=clamp((zoom-.49f)/.51f,0.f,1.f);
        V aim=origin+V{.54f*cosf(yaw),.77f,.65f*sinf(yaw)}*pullback;
        if(view==1){
            pos=p+V{0,1.02f,.86f};
            aim=pos+V{-sinf(orbit)*cosf(tilt),-.027f-sinf(tilt),cosf(orbit)*cosf(tilt)};
        }
        if(pos.y<8)pos.x=clamp(pos.x,-5.33f,5.33f);
        cam.look(pos,aim,(view==1?64.f:55.f)+max(0.f,s.v.z-10)*.21f,aspect);return cam;
    }
};
struct Interface {
    const Color cream{255,255,245,223},amber{255,241,202,132},dim{214,224,226,215},ink{255,28,26,22},mint{255,148,255,200};
    const wchar_t* sans=L"Malgun Gothic";
    const wchar_t* serif=L"Georgia";
    int w,h;
    vector<UINT> pixels;
    Bitmap bitmap;
    Graphics g;
    Interface(int width,int height):w(width),h(height),pixels(w*h),bitmap(w,h,4*w,PixelFormat32bppPARGB,(BYTE*)pixels.data()),g(&bitmap){
        g.SetSmoothingMode(SmoothingModeAntiAlias);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        g.ScaleTransform(w/1600.f,h/900.f);
    }
    void text(const wstring& t,float x,float y,float size,Color col,const wchar_t* face=nullptr,int style=0,int align=1,float spacing=0){
        Font font(face?face:sans,size,style,UnitPixel);
        SolidBrush brush(col);StringFormat format(StringFormat::GenericTypographic());
        format.SetAlignment((StringAlignment)align);format.SetLineAlignment(StringAlignmentCenter);
        format.SetFormatFlags(StringFormatFlagsNoClip|StringFormatFlagsNoWrap|StringFormatFlagsMeasureTrailingSpaces);
        if(spacing==0) g.DrawString(t.c_str(),-1,&font,PointF(x,y),&format,&brush);
        else{
            vector<float> widths;float total=-spacing;
            for(auto c:t){
                RectF rect;g.MeasureString(&c,1,&font,PointF(),&format,&rect);
                widths.push_back(rect.Width);total+=rect.Width+spacing;
            }
            float pos=x-total*align*.5f;
            format.SetAlignment(StringAlignmentCenter);
            for(size_t j=0;j<t.size();j++){
                g.DrawString(&t[j],1,&font,PointF(pos+widths[j]*.5f,y),&format,&brush);pos+=widths[j]+spacing;
            }
        }
    }
    void line(float x,float y,float a,float b,Color c,float thickness=1){
        Pen pen(c,thickness);g.DrawLine(&pen,x,y,a,b);
    }
    void fill(float x,float y,float a,float b,Color c){
        SolidBrush brush(c);g.FillRectangle(&brush,x,y,a,b);
    }
    void gradient(float x,float y,float width,float height,Color a,Color b,bool vertical){
        LinearGradientBrush brush(RectF(x,y,width,height),a,b,vertical?90.f:0.f);
        brush.SetWrapMode(WrapModeTileFlipXY);g.FillRectangle(&brush,x,y,width,height);
    }
    void star(float x,float y,float r,Color c){
        PointF p[16];
        for(int i=0;i<16;i++){
            float a=i*pi/8,sz=r*(i%2?.145f:(i%4?.48f:1.f));
            p[i]={x+sz*sinf(a)*.8f,y+sz*cosf(a)};
        }
        SolidBrush b(c);g.FillPolygon(&b,p,16);
    }
    void ornament(float x,float y,float w){
        for(int d:{-1,1}){
            line(x+d*27,y,x+d*w,y,Color(160,229,194,137),1);
            star(x+d*31,y,6,amber);star(x+d*w,y,4,amber);
            line(x+d*12,y,x,y-21,amber);line(x+d*12,y,x,y+21,amber);
        }
        star(x,y,32,amber);
    }
    void gift(float x,float y,float k,Color c){
        Pen p(c,2*k);
        g.DrawRectangle(&p,x-12*k,y-2*k,24*k,15*k);
        g.DrawRectangle(&p,x-14*k,y-7*k,28*k,5*k);
        line(x,y-7*k,x,y+13*k,c,2*k);
        for(int d:{1,-1})g.DrawBezier(&p,x,y-7*k,x+d*16*k,y-6*k,x+d*7*k,y-23*k,x,y-7*k);
    }
    void menu(const Session& a){
        float x=447;
        gradient(0,0,955,900,Color(97,3,12,13),Color(0,3,12,13),false);
        gradient(0,728,1600,172,Color(0,3,12,13),Color(177,4,11,13),true);
        ornament(x,146,124);
        text(L"Christmas",x,263,133,cream,serif,FontStyleItalic);
        text(L"NIGHT",x,380,92,cream,L"Baskerville Old Face",0,1,20);
        text(L"IN NEW YORK CITY",x,466,21,amber,serif,0,1,7);
        for(int j=0;j<2;j++){
            bool active=a.select==j;
            float y=603.f+j*80;
            if(active){
                gradient(x-187,y-32,374,64,Color(255,247,219,166),Color(255,206,161,93),true);
                Pen p(Color(209,96,65,33),1.18f);g.DrawRectangle(&p,x-182,y-27,364.f,54.f);
                for(int d:{-1,1})star(x+d*151,y,10,Color(230,102,66,32));
            }else{
                fill(x-187,y-32,374,64,Color(135,9,18,17));
                Pen p(Color(140,218,183,123),1.05f);g.DrawRectangle(&p,x-187,y-32,374.f,64.f);
            }
            text(j?L"자유 비행":L"선물 배달 시작",x,y-1,22,active?ink:cream,nullptr,FontStyleBold,1,2);
        }
        text(L"↑ ↓    선택         Enter    시작         Esc    종료",x,777,16,dim);
        text(a.mute?L"M    소리 꺼짐":L"M    소리 켜짐",1531,840,16,dim,nullptr,0,2);
    }
    void dialog(const Session& a){
        auto& s=a.s;
        fill(0,0,1600,900,Color(166,2,9,12));ornament(800,226,145);
        text(a.paused?L"Paused":(s.state==1?L"Merry Christmas":L"Midnight"),800,325,83,cream,serif,FontStyleItalic);
        if(a.paused){
            text(L"잠시 멈춤",800,411,27,amber,nullptr,1);
            text(L"A D   좌우 이동      E Q   상승 · 하강      W S   가속 · 후진      Shift   무지개 부스트      Ctrl   정지",800,496,20,cream);
            text(L"Space   선물 배달       C   카메라       V   화면 표시       M   소리       F11   전체 화면",800,545,20,cream);
            text(L"Esc   계속하기           R   다시 시작           T   타이틀",800,674,22,amber,nullptr,1);
        }else{
            text(s.state==1?L"모든 선물을 전했어요":L"자정이 되었어요",800,415,29,amber,nullptr,1);
            text(std::to_wstring(s.delivered)+L" / 9  배달 완료       "+std::to_wstring(s.score)+L" 점",800,519,29,cream);
            text(L"Enter   다시 시작           F   자유 비행           Esc   타이틀",800,664,21,amber,nullptr,1);
        }
    }
    void marker(const Session& a,const Camera& cam){
        auto& s=a.s;
        if(s.free||s.gift>0)return;
        V v=cam.screen(s.target);float x=v.x*1600,y=v.y*900;
        bool edge=v.z<0 || x<95||x>1505||y<152||y>718;
        if(v.z<0){x=x<800?40:1560;y=600;}
        float dx=x,dy=y;
        x=clamp(x,95.f,1505.f);y=clamp(y,152.f,718.f);
        Color c=s.inRange?mint:amber;
        V center=cam.screen(s.p+Y*1.31f);
        if(!edge&&a.view!=1&&fabsf(center.x*1600-x)<190&&fabsf(center.y*900-y)<230){
            x+=s.target.x<s.p.x?-172:172;
            y=min(y,center.y*900-215);
            x=clamp(x,95.f,1505.f);y=clamp(y,152.f,718.f);
            line(x,y,dx,dy,Color(151,255,218,148),1.3f);
            star(dx,dy,7,c);
        }
        float r=32+2*sinf(a.clock*3);
        PointF p[4]={{x-r,y},{x,y-r},{x+r,y},{x,y+r}};
        SolidBrush bg(Color(192,8,20,21));g.FillPolygon(&bg,p,4);Pen pen(c,2);g.DrawPolygon(&pen,p,4);
        gift(x,y,1,c);
        if(edge){
            float t=atan2f(dy-y,dx-x);
            if(v.z<0)t=pi*.5f;
            for(float b:{-.52f,.52f})line(x+cosf(t)*51,y+sinf(t)*51,x+cosf(t+b)*38,y+sinf(t+b)*38,c,3);
        }
        fill(x-41,y+39,82,30,Color(175,0,9,11));
        text(std::to_wstring(int(ceilf(s.distance)))+L" m",x,y+53,18,cream,serif);
        float h=s.target.y-s.p.y-.7f;
        wstring hint;
        if(s.inRange)hint=L"Space    선물 던지기";
        else if(s.missed>0)hint=L"표시된 곳에 더 가까이 가세요";
        else if(s.distance<24){
            if(fabsf(h)>4.9f) hint=h>0?L"E    상승":L"Q    하강";
            else if(fabsf(s.target.x-s.p.x)>9)hint=s.target.x>s.p.x?L"D    오른쪽으로":L"A    왼쪽으로";
            else if(v.z<0)hint=L"S    뒤로 이동";
        }
        if(!hint.empty()&&s.feedback<=0){
            fill(606,695,388,56,Color(208,7,18,20));line(653,750,947,750,c,2);
            text(hint,800,722,22,c,nullptr,1);
        }
    }
    void play(const Session& a,const Camera& cam){
        auto& s=a.s;
        gradient(0,0,1600,165,Color(198,1,10,14),Color(0,1,10,14),true);
        gradient(0,743,1600,157,Color(0,1,10,14),Color(190,1,10,14),true);
        if(!s.free){
            gift(72,65,1.23f,amber);
            text(L"선물 배달",112,49,17,amber,nullptr,1,0);
            text(std::to_wstring(s.delivered)+L"  /  9",111,82,29,cream,serif,0,0);
            for(int j=0;j<9;j++)fill(222+21*j,67,15,4,j<s.delivered?amber:Color(108,225,224,212));
            int sec=int(ceilf(s.remaining));
            wchar_t time[24];swprintf(time,24,L"%d:%02d",sec/60,sec%60);
            text(L"남은 시간",1547,46,17,amber,nullptr,1,2);
            text(time,1547,84,35,s.remaining<30?Color(255,255,139,110):cream,serif,0,2);
            text(std::to_wstring(s.score)+L" 점",1406,67,22,cream,nullptr,1,2);
            marker(a,cam);
            if(s.feedback>0)text(L"배달 완료    +"+std::to_wstring(s.last),800,144,27,amber,nullptr,1);
        }else{
            star(69,66,24,amber);text(L"자유 비행",108,63,23,cream,nullptr,1,0);
            text(L"MANHATTAN",1547,63,17,amber,serif,0,2,4);
        }
        wchar_t buf[96];swprintf(buf,96,L"고도   %d m      속도   %d km/h",int(s.p.y+.5f),int(length(s.v)*3.6f+.5f));
        text(buf,51,845,18,cream,nullptr,1,0);
        if(a.help||a.clock<14){
            text(s.free?L"A D  좌우     E Q  상승 · 하강     W S  가속 · 후진     Shift  부스트     C  시점     V  UI":
                         L"A D  좌우     E Q  상승 · 하강     W S  가속 · 후진     Shift  부스트     Space  배달     C  시점",800,845,18,cream);
        }
        text(L"H  조작법      Esc  일시 정지",1548,845,17,dim,nullptr,0,2);
    }
    void paint(Renderer& r,const Session& a,const Camera& cam){
        g.Clear(Color(0,0,0,0));
        if(a.title)menu(a);
        else if(a.paused||a.s.state)dialog(a);
        else if(a.hud)play(a,cam);
        g.Flush(FlushIntentionSync);
        r.ctx->UpdateSubresource(r.ui.tex.Get(),0,nullptr,pixels.data(),w*4,0);
    }
};
