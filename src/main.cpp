#include "interface.hpp"
#include "audio.hpp"
#include <chrono>
#include <memory>
#include <windowsx.h>
#include <io.h>
#include <fcntl.h>
using Steady=std::chrono::steady_clock;

Session app;
constexpr DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
void fullscreen(HWND win){
    static RECT restore{};
    if(!app.full){
        GetWindowRect(win,&restore);
        MONITORINFO monitor{sizeof(MONITORINFO)};
        GetMonitorInfoW(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&monitor);
        RECT r=monitor.rcMonitor;
        SetWindowLongPtrW(win,GWL_STYLE,WS_POPUP|WS_VISIBLE);
        SetWindowPos(win,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED);
    }else{
        SetWindowLongPtrW(win,GWL_STYLE,style|WS_VISIBLE);
        SetWindowPos(win,HWND_TOP,restore.left,restore.top,restore.right-restore.left,restore.bottom-restore.top,SWP_FRAMECHANGED);
    }
    app.full=!app.full;
}
LRESULT CALLBACK handler(HWND win,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
        case WM_DESTROY:app.quit=true;PostQuitMessage(0);return 0;
        case WM_ERASEBKGND:return 1;
        case WM_KILLFOCUS:
            std::fill_n(app.held,256,false);app.drop=app.drag=false;
            if(!app.title&&!app.s.state)app.paused=true;
            return 0;
        case WM_KEYDOWN:
            if(wp<256){
                app.held[wp]=true;
                if(!(lp&(1u<<30))){
                    if(wp==VK_F11)fullscreen(win);
                    else app.press(int(wp));
                }
            }
            return 0;
        case WM_KEYUP:if(wp<256)app.held[wp]=false;return 0;
        case WM_MOUSEWHEEL:
            app.zoom=clamp(app.zoom*powf(1.13f,-GET_WHEEL_DELTA_WPARAM(wp)/120.f),.44f,4.f);return 0;
        case WM_LBUTTONDOWN:case WM_MOUSEMOVE:{
            int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);
            if(app.title){
                RECT rect;GetClientRect(win,&rect);
                float u=float(x)*1600/max(1L,rect.right),v=float(y)*900/max(1L,rect.bottom);
                if(u>=260&&u<=634)for(int j=0;j<2;j++){
                    if(fabsf(v-603-j*80)<32){
                        app.select=j;
                        if(msg==WM_LBUTTONDOWN){app.start(j);break;}
                    }
                }
            }else if(!app.paused&&!app.s.state){
                if(msg==WM_LBUTTONDOWN){app.drag=true;SetCapture(win);}
                else if(app.drag){
                    app.orbit-=(x-app.mouseX)*.006f;
                    app.tilt=clamp(app.tilt+(y-app.mouseY)*.004f,-.48f,.79f);
                }
            }
            app.mouseX=x;app.mouseY=y;return 0;
        }
        case WM_LBUTTONUP:if(app.drag){ReleaseCapture();app.drag=false;}return 0;
        case WM_RBUTTONDOWN:app.orbit=app.tilt=0;app.zoom=1;return 0;
    }
    return DefWindowProcW(win,msg,wp,lp);
}
void require(bool condition,const char* what){if(!condition)throw std::runtime_error(what);}
void tests(){
    int seen=0,changed=0;
    for(unsigned seed=1;seed<=64;seed++){
        for(int block=-2;block<=25;block++)for(int side:{-1,1}){
            auto p=Street::plan(seed,block,side);
            auto repeat=Street::plan(seed,block,side);
            auto other=Street::plan(seed+1,block,side);
            for(int i=0;i<2;i++){
                require(p.lots[i]==repeat.lots[i]&&p.carZ==repeat.carZ,"Street layout stability");
                changed+=p.lots[i]!=other.lots[i];seen|=1<<p.lots[i];
            }
            require(p.carZ>9 && p.carZ<18,"Parking bounds");
            if((block==6&&side>0)||(block==15&&side<0))require(p.lots[0]==Street::Market,"Delivery stall");
        }
    }
    require(seen==63 && changed>2400,"Street variety");
    puts("PASS: 64 layout seeds, stable and varied lots, parking and reserved delivery sites.");
    Flight s{};
    require(night_init(&s,0)==sizeof s,"C ABI size mismatch");
    night_tick(&s,0,true);require(s.missed>0 && !s.gift,"Range guard");
    for(int j=0;j<22000;j++)night_tick(&s,0,false);
    require(s.state==2 && s.remaining==0,"Timer");
    night_init(&s,1);
    for(int j=0;j<26000;j++)night_tick(&s,4|2|16|64,false);
    require(s.state==0 && s.p.x<=9.4f && s.p.y==120 && s.p.z<632,"Free flight bounds");
    for(int j=0;j<240;j++)night_tick(&s,64,false);
    require(s.boost && fabsf(s.v.z-52)<.01f,"Shift alone");
    night_tick(&s,64|128,false);require(!s.boost && s.v.z<52,"Brake override");
    night_init(&s,0);
    for(int j=0;j<21600 && !s.state;j++){
        float dx=s.target.x-s.p.x,dy=s.target.y-s.p.y-.7f;
        int k=0;
        if(fabsf(dx)>5.16f)k|=dx>0?2:1;
        if(fabsf(dy)>1.45f)k|=dy>0?16:32;
        night_tick(&s,k,s.inRange!=0);
    }
    require(s.state==1 && s.delivered==9 && s.score>=900,"Complete delivery route");
    Session a;a.press(VK_RETURN);a.press(VK_ESCAPE);require(a.paused,"Pause");a.press('T');
    require(a.title,"Title return");a.press('F');require(a.s.free && !a.title,"Free mode");a.press('R');
    require(a.s.time==0 && a.s.free,"Restart");
    printf("PASS: Rust ABI, missed throw, timeout, free flight, all 9 deliveries in %.2fs, score %d, pause and restart.\n",s.time,s.score);
}
void gallery(bool bench){
    Renderer r{};r.device(nullptr,1600,900);r.setup();
    Interface overlay(r.width,r.height);
    Session a;night_init(&a.s,0);
    auto frame=[&](const wchar_t* name){
        Camera cam=a.camera(float(r.width)/r.height);
        overlay.paint(r,a,cam);r.render(a.s,cam,a.title,a.view==1,a.clock);
        if(name)r.capture(name);
    };
    a.clock=2.4f;frame(L"out/title.png");
    a.start(false);a.clock=1.23f;frame(L"out/flight.png");
    a.s.p={-5,18.6f,42};night_tick(&a.s,0,false);frame(L"out/target.png");
    a.start(true);a.s.p={0,1.27f,0};a.view=1;a.hud=false;a.clock=7;frame(L"out/market.png");
    a.s.p={0,38,22};a.view=2;frame(L"out/skyline.png");
    a.s.p={0,5.2f,13};a.view=0;a.clock=8;frame(L"out/avenue.png");
    if(!bench){
        a.s.p={0,51,100};a.zoom=2.75f;a.tilt=.19f;
        for(int j=0;j<60;j++){
            for(int k=0;k<4;k++)night_tick(&a.s,64|(j<54?2:0)|16,false);
            a.clock+=1.f/30;frame(j==59?L"out/rainbow.png":nullptr);
        }
        a.s.p.y=120;a.zoom=4;frame(L"out/high.png");
        a.start(true);a.hud=false;a.clock=6.1f;a.s.p={0,11,34};
        auto portrait=[&](V offset,V center,float fov,const wchar_t* name){
            Camera cam;cam.look(a.s.p+offset,a.s.p+center,fov,16/9.f);
            overlay.paint(r,a,cam);r.render(a.s,cam,false,false,a.clock);r.capture(name);
        };
        portrait({3.97f,2.07f,-3.3f},{0,1.061f,0},42,L"out/sleigh.png");
        portrait({-2.9f,2.1f,4.5f},{0,1.04f,.13f},41,L"out/front.png");
        portrait({.37f,2.19f,2.48f},{0,2.01f,.34f},39,L"out/santa.png");
        portrait({-.218f,2.37f,2.24f},{0,2.034f,.34f},39,L"out/face.png");
        portrait({1.505f,2.124f,1.58f},{0,2.01f,.34f},42,L"out/profile.png");
        portrait({.49f,1.73f,-4.39f},{0,1.044f,0},48,L"out/rear.png");
        printf("Hero triangles: %u\n",r.carriage.count/3);
        a.s.p={0,0,0};a.view=1;
        auto streetView=[&](V from,V aim,const wchar_t* name){
            Camera cam;cam.look(from,aim,57,16/9.f);
            overlay.paint(r,a,cam);r.render(a.s,cam,false,true,5.2f);r.capture(name);
        };
        streetView({-1.5f,1.52f,.3f},{-6.2f,1.83f,9},L"out/taxi.png");
        streetView({5.3f,1.61f,1.36f},{11.47f,1.69f,8.92f},L"out/stoop.png");
        streetView({-5.7f,1.58f,2.7f},{-11.5f,1.743f,7.5f},L"out/bistro.png");
    }
    if(bench){
        a.hud=true;
        auto begin=Steady::now();
        for(int i=0;i<120;i++){
            night_tick(&a.s,0,false);night_tick(&a.s,0,false);a.clock+=1.f/60;
            frame(i==119?L"out/benchmark.png":nullptr);
        }
        auto t=std::chrono::duration<double>(Steady::now()-begin).count();
        printf("1600x900 %s offscreen, 120 frames in %.2f seconds, %.1f fps\n",r.warp?"WARP":"GPU",t,120/t);
    }
}
// Deterministic camera reel. All frames use the same scene, simulation and shaders as play.
void showcase(int scene){
    _setmode(_fileno(stdout),_O_BINARY);
    Renderer r{};r.device(nullptr,800,600);r.setup();
    Interface ui(800,600); Session a;night_init(&a.s,0);a.start(scene!=2);a.hud=scene==2;
    if(scene==1)a.s.p={0,3,0};
    if(scene==3){a.s.p={0,1.32f,0};a.view=1;}
    if(scene==4)a.s.p={0,12,27};
    if(scene==5){a.s.p={0,49,70};a.view=2;a.zoom=1.4f;}
    if(scene==6){a.s.p={0,59,0};a.zoom=2.3f;a.tilt=.15f;}
    for(int i=0;i<300;i++){
        float t=i/30.f;
        for(int j=0;j<4;j++){
            int k=0;
            if(scene==2 && a.s.time>1.16f && a.s.gift<=0){
                float dx=a.s.target.x-a.s.p.x,dy=a.s.target.y-.7f-a.s.p.y;
                if(fabsf(dx)>6.49f)k|=dx>0?2:1;
                if(fabsf(dy)>1.36f)k|=dy>0?16:32;
            }
            if(scene==1 && t>6 && t<8)k=16;
            if(scene==5 && t>3 && a.s.p.y>9)k=32;
            if(scene==6)k=64|((t>2&&t<6)?16:0);
            night_tick(&a.s,k,scene==2&&a.s.inRange&&a.s.distance<9.16f);
        }
        if(scene==1)a.orbit=.4f*sinf(.58f*t);
        if(scene==5)a.orbit=.81f-.15f*t;
        if(scene==6)a.orbit=-.65f+.13f*t;
        a.clock=t+3;
        Camera cam=a.camera(4/3.f);
        if(scene==4){
            float yaw=pi+.17f-.49f*t,u=Sculpt::smooth(t/4.f),radius=2.85f+3.65f*u;
            cam.look(a.s.p+V{radius*sinf(yaw),2.24f+.51f*sinf(t*.79f)*u,-radius*cosf(yaw)},
                     a.s.p+V{0,1.975f-.905f*u,.31f*(1-u)},39+4*u,4/3.f);
        }
        ui.paint(r,a,cam);r.render(a.s,cam,false,a.view==1,a.clock);r.capture(nullptr);
    }
}
void preview(bool model,bool neighborhood){
    _setmode(_fileno(stdout),_O_BINARY);
    Renderer r{};r.device(nullptr,1280,720);r.setup();
    Interface ui(1280,720);Session a;night_init(&a.s,0);
    if(neighborhood){
        a.start(true);a.hud=false;
        for(int i=0;i<540;i++){
            float t=i/30.f;
            Camera cam;
            if(i<150){
                a.s.p={0,9,22+t*5};
                float u=Sculpt::smooth(t/5.f);
                V from=a.s.p+V{.71f-3.8f*u,2.29f,2.85f+1.51f*u};
                cam.look(from,a.s.p+V{0,1.941f-.79f*u,.31f-.22f*u},36+5*u,16/9.f);
            }else if(i<270){
                a.s.p={0,0,0};
                cam.look({-1.18f,1.48f,-.71f+(t-5)*1.59f},{-6.26f,1.66f,10.88f},59,16/9.f);
            }else if(i<360){
                cam.look({5.08f,1.62f,.84f+(t-9)*1.54f},{11.57f,1.94f,7.66f},61,16/9.f);
            }else{
                cam.look({.09f,2.21f,2+(t-12)*8.4f},{-.52f,2.67f,13+(t-12)*8.4f},65,16/9.f);
            }
            ui.paint(r,a,cam);r.render(a.s,cam,false,i>=150,t+5.34f);r.capture(nullptr);
        }
        return;
    }
    if(model){
        a.start(true);a.hud=false;a.s.p={0,12,27};
        for(int i=0;i<450;i++){
            float t=i/30.f;
            for(int j=0;j<4;j++)night_tick(&a.s,0,false);
            a.clock=t+3;Camera cam;
            float yaw=pi+.21f-.456f*t;
            float dolly=clamp(t/3.4f,0.f,1.f);
            dolly=dolly*dolly*(3-2*dolly);
            float radius=2.61f+2.81f*dolly;
            V eye=a.s.p+V{radius*sinf(yaw),2.24f+.51f*sinf(t*.79f)*dolly,-radius*cosf(yaw)};
            V aim=a.s.p+V{0,1.975f-.905f*dolly,.31f*(1-dolly)};
            cam.look(eye,aim,39.f+3.f*dolly,16/9.f);
            ui.paint(r,a,cam);r.render(a.s,cam,false,false,a.clock);r.capture(nullptr);
        }
        return;
    }
    for(int i=0;i<900;i++){
        if(i==60)a.start(false);
        if(i==460){a.start(true);a.hud=false;a.view=1;a.s.p={0,1.36f,0};}
        if(i==603){a.start(true);a.hud=false;a.s.p={0,2.66f,65};}
        if(i==790){a.start(true);a.hud=false;a.s.p={0,78.f,168};a.view=2;a.zoom=2.35f;}
        for(int j=0;j<4&&!a.title;j++){
            int k=0;
            if(!a.s.free){
                float dx=a.s.target.x-a.s.p.x,dy=a.s.target.y-.7f-a.s.p.y;
                if(a.s.time>1.16f&&a.s.gift<=0){
                    if(fabsf(dx)>6.49f)k|=dx>0?2:1;
                    if(fabsf(dy)>1.36f)k|=dy>0?16:32;
                }
            }else if(i>=790)k=64|16;
            else if(i>=644&&i<760)k=16;
            night_tick(&a.s,k,a.s.inRange&&a.s.distance<9.16f);
        }
        if(i>=790)a.orbit=-.68f+(i-790)*.0071f;
        a.clock+=1/30.f;
        Camera cam=a.camera(16/9.f);ui.paint(r,a,cam);r.render(a.s,cam,a.title,a.view==1,a.clock);
        r.capture(nullptr);
    }
}
void game(HINSTANCE h,bool smoke){
    SetProcessDPIAware();
    WNDCLASSW wc{};wc.hInstance=h;wc.lpfnWndProc=handler;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.hIcon=LoadIconW(h,MAKEINTRESOURCEW(1));wc.lpszClassName=L"ChristmasNightGame";
    RegisterClassW(&wc);
    RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    int w=min(1920,min(int(work.right-work.left-52),int((work.bottom-work.top-82)*16/9)))/16*16;
    int height=w*9/16;
    RECT rect{0,0,w,height};AdjustWindowRect(&rect,style,FALSE);
    HWND win=CreateWindowW(wc.lpszClassName,L"Christmas Night in New York City",style,
        (work.right+work.left-rect.right+rect.left)/2,(work.bottom+work.top-rect.bottom+rect.top)/2,
        rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,h,nullptr);
    require(win!=nullptr,"Window creation");
    Renderer r{};r.device(win,w,height);r.setup();
    Interface ui(w,height);Bells sound(!smoke);
    night_init(&app.s,0);
    if(!smoke)ShowWindow(win,SW_SHOWNORMAL);
    int steps=0;
    auto prev=Steady::now();double acc=0;MSG msg{};
    while(!app.quit){
        if(smoke){
            auto key=[&](int k){
                SendMessageW(win,WM_KEYDOWN,k,0);SendMessageW(win,WM_KEYUP,k,0);
            };
            switch(steps){
                case 2:key(VK_RETURN);require(!app.title,"Enter");break;
                case 3:SendMessageW(win,WM_KEYDOWN,'A',0);SendMessageW(win,WM_KEYDOWN,'Q',0);break;
                case 26:
                    require(app.s.p.x<-1 && app.s.p.y<22,"Steer and descend");
                    SendMessageW(win,WM_KEYUP,'A',0);SendMessageW(win,WM_KEYUP,'Q',0);break;
                case 31:key(VK_SPACE);break;
                case 36:require(app.s.missed>0,"Miss feedback");key('C');break;
                case 55:require(app.view==1,"Camera toggle");key(VK_ESCAPE);break;
                case 56:require(app.paused,"Esc");key('T');break;
                case 57:key('F');break;
                case 60:require(app.s.free,"Free mode hotkey");key('V');break;
                case 63:
                    require(!app.hud,"Hide UI");
                    for(int i=0;i<15;i++)SendMessageW(win,WM_MOUSEWHEEL,MAKEWPARAM(0,-120),0);
                    require(app.zoom==4,"Wheel zoom");key('R');break;
                case 65:require(app.hud&&app.s.time<.04f,"Restart after key press");break;
                case 80:printf("PASS: Win32 input and DXGI swap chain, 80 frames.\n");app.quit=true;break;
            }
            steps++;
        }
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}
        if(app.quit)break;
        if(IsIconic(win)){Sleep(60);prev=Steady::now();continue;}
        auto now=Steady::now();
        double delta=min(.125,std::chrono::duration<double>(now-prev).count());prev=now;
        if(smoke)delta=1./60;
        sound.mute(smoke||app.mute||GetForegroundWindow()!=win);
        if(!app.paused){
            app.clock+=float(delta);
            if(!app.title){
                acc+=delta;
                while(acc>=1./120){
                    int old=app.s.delivered;bool gift=app.s.gift>0;
                    night_tick(&app.s,app.input(),app.drop);app.drop=false;acc-=1./120;
                    if(app.s.gift>0&&!gift)sound.cue(0);
                    if(app.s.delivered>old)sound.cue(app.s.state==1?2:1);
                }
            }
        }
        auto camera=app.camera(float(w)/height);ui.paint(r,app,camera);
        r.render(app.s,camera,app.title,app.view==1,app.clock);
        if(app.shot){
            SYSTEMTIME t;GetLocalTime(&t);wchar_t name[120];
            swprintf(name,120,L"Christmas-%04d%02d%02d-%02d%02d%02d-%03d.png",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
            app.shot=false;
            try {r.capture(name);}
            catch(const std::exception& e){MessageBoxA(win,e.what(),"Christmas Night",MB_ICONWARNING|MB_OK);}
        }
        check(r.swap->Present(1,0),"Present");
        if(!smoke&&(app.paused || GetForegroundWindow()!=win))Sleep(32);
    }
    if(IsWindow(win))DestroyWindow(win);
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,LPWSTR args,int){
    auto has=[&](const wchar_t* flag){return wcsstr(args,flag)!=nullptr;};
    bool headless=has(L"--test")||has(L"--gallery")||has(L"--bench")||has(L"--smoke")||has(L"--preview")||has(L"--music");
    GdiplusStartupInput in;ULONG_PTR token=0;
    if(GdiplusStartup(&token,&in,nullptr)!=Ok)return 2;
    int result=0;
    try{
        if(has(L"--preview")&&has(L"--scene "))showcase(_wtoi(wcsstr(args,L"--scene ")+8));
        else if(has(L"--preview"))preview(has(L"--model"),has(L"--neighborhood"));
        else if(has(L"--music")){
            _setmode(_fileno(stdout),_O_BINARY);Bells b(false);
            fwrite(b.song.pcm.data(),sizeof(short),b.song.pcm.size(),stdout);
        }
        else if(has(L"--smoke"))game(h,true);
        else if(headless){
            tests();
            if(has(L"--gallery")||has(L"--bench")) gallery(has(L"--bench"));
        }else game(h,false);
    }catch(std::exception& e){
        if(headless)fprintf(stderr,"Error: %s\n",e.what());
        else MessageBoxA(nullptr,e.what(),"Christmas Night",MB_OK|MB_ICONERROR);
        result=1;
    }
    GdiplusShutdown(token);return result;
}
