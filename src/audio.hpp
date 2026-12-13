#pragma once
#include <mmsystem.h>
#include "mesh.hpp"

// A loop of soft tuned bells and a separate voice for delivery feedback.
struct Bells {
    static constexpr int rate=24000;
    struct Voice {
        HWAVEOUT handle=nullptr;
        WAVEHDR header{};
        vector<short> pcm;
        void stop(){
            if(handle){
                waveOutReset(handle);waveOutUnprepareHeader(handle,&header,sizeof header);
                waveOutClose(handle);handle=nullptr;
            }
        }
        ~Voice(){stop();}
        void play(bool loop){
            WAVEFORMATEX f{WAVE_FORMAT_PCM,1,rate,rate*2,2,16,0};
            if(waveOutOpen(&handle,WAVE_MAPPER,&f,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){handle=nullptr;return;}
            header={};header.lpData=(char*)pcm.data();header.dwBufferLength=DWORD(pcm.size()*2);
            if(loop){header.dwFlags=WHDR_BEGINLOOP|WHDR_ENDLOOP;header.dwLoops=~0u;}
            waveOutPrepareHeader(handle,&header,sizeof header);waveOutWrite(handle,&header,sizeof header);
        }
        void tone(float start,int note,float gain,float sustain){
            float freq=440*exp2f((note-69)/12.f),step=2*pi*freq/rate;
            for(int i=0;i<rate*sustain*5;i++){
                float t=i/float(rate),p=step*i;
                float value=sinf(p)+.32f*sinf(2.01f*p)+.148f*sinf(3.991f*p)*expf(-5*t);
                float amp=min(1.f,t*106)*expf(-t/sustain);
                pcm[(int(start*rate)+i)%pcm.size()]+=short(amp*gain*value);
            }
        }
    } song,chime;
    bool muted=false;
    Bells(bool audible=true){
        const int melody[]={76,0,79,83,81,0,76,0,74,0,71,74,78,0,0,0,72,76,79,0,81,0,79,76,74,0,71,69,67,0,0,0,
                            71,74,76,0,83,0,81,79,78,0,74,0,76,0,0,0,72,0,76,79,74,0,71,69,67,0,74,0,79,0,0,0};
        const int chord[]={52,47,48,50,52,47,48,43};
        constexpr float beat=.46875f;
        song.pcm.resize(rate*30);
        for(int j=0;j<64;j++){
            if(melody[j])song.tone(j*beat,melody[j],1250,.74f);
            if(j%8==0){
                song.tone(j*beat,chord[j/8],890,1.23f);
                song.tone((j+2)*beat,chord[j/8]+7,680,1.11f);
                song.tone((j+4)*beat,chord[j/8]+12,510,1.04f);
            }
        }
        if(audible)song.play(true);
    }
    void mute(bool m){
        if(m==muted)return;
        if(m){if(song.handle)waveOutPause(song.handle);chime.stop();}
        else if(song.handle)waveOutRestart(song.handle);
        muted=m;
    }
    void cue(int kind){
        if(muted)return;
        chime.stop();chime.pcm.assign(rate*3,0);
        if(kind==0){chime.tone(0,81,1480,.26f);chime.tone(.089f,88,1310,.25f);}
        else if(kind==1){for(int j=0;j<4;j++)chime.tone(j*.1f,72+j*4,2400,.44f);}
        else {int notes[]={67,71,74,79,83,86,91};for(int j=0;j<7;j++)chime.tone(j*.135f,notes[j],2600,.59f);}
        chime.play(false);
    }
};
