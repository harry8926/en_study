#pragma once
#include "lesson.h"
#include <windows.h>
#include <mmsystem.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <cstdint>

namespace practice {
struct Phase { enum Value { Loading, Listening, Scoring, Playing, Finished }; };
class SharedValue {
    volatile LONG value;
public:
    SharedValue():value(0) {}
    LONG load() const {return InterlockedCompareExchange(const_cast<volatile LONG*>(&value),0,0);}
    operator LONG() const {return load();}
    void operator=(LONG v) {InterlockedExchange(&value,v);}
};
struct Control {
    SharedValue cancel,submit,level,seconds,phase,exampleLine;
    bool audioActive() const {
        LONG state=phase.load();
        return !cancel && (state==Phase::Playing || (state==Phase::Listening && !submit));
    }
    void reset() {
        cancel=false; submit=false; exampleLine=0; level=0; seconds=0; phase=Phase::Loading;
    }
};
class Signal {
public:
    HANDLE event;
    Signal():event(CreateEventW(NULL,FALSE,FALSE,NULL)) { if(!event) throw std::runtime_error("Cannot initialize sound events."); }
    ~Signal() { CloseHandle(event); }
    void wait() const { WaitForSingleObject(event,30); }
};
inline WAVEFORMATEX format16k() {
    WAVEFORMATEX fmt={WAVE_FORMAT_PCM,1,16000,32000,2,16,0}; return fmt;
}

// Four 50 ms buffers keep input flowing while the worker checks cancellation.
// Only samples between the first and last active blocks are passed to scoring.
class Microphone {
    Signal signal;
    HWAVEIN device;
    std::array<WAVEHDR,4> buffers;
    short data[4][800];
    int prepared;
public:
    Microphone():device(NULL),prepared(0) {ZeroMemory(&buffers,sizeof buffers);}
    ~Microphone() {
        if(!device) return;
        waveInReset(device);
        for(int i=0;i<prepared;++i) waveInUnprepareHeader(device,&buffers[i],sizeof(WAVEHDR));
        waveInClose(device);
    }
    Audio capture(Control& c,int limit,bool advanced) {
        auto fmt=format16k();
        if(waveInOpen(&device,WAVE_MAPPER,&fmt,reinterpret_cast<DWORD_PTR>(signal.event),0,CALLBACK_EVENT))
            throw std::runtime_error("Cannot open microphone. Check Windows microphone permissions and the default input.");
        for(int i=0;i<4;i++) {
            auto& h=buffers[i];
            h.lpData=reinterpret_cast<char*>(data[i]);
            h.dwBufferLength=sizeof(data[i]);
            if(waveInPrepareHeader(device,&h,sizeof h)) throw std::runtime_error("Microphone setup failed.");
            ++prepared;
            if(waveInAddBuffer(device,&h,sizeof h)) throw std::runtime_error("Cannot queue microphone buffer.");
        }
        if(waveInStart(device)) throw std::runtime_error("Cannot start microphone.");
        c.seconds=limit; c.phase=Phase::Listening;
        ULONGLONG start=GetTickCount64(), last=start;
        std::vector<short> pcm;
        int i=0, quiet=0;
        bool tooLong=false;
        while(!c.cancel && !c.submit) {
            auto now=GetTickCount64();
            if(limit) {
                int left=limit-int((now-start)/1000);
                if(left<=0) break;
                c.seconds=left;
            }
            if(now-last>3000) throw std::runtime_error("The microphone stopped responding.");
            auto& h=buffers[i];
            if(!(h.dwFlags&WHDR_DONE)) { signal.wait(); continue; }
            last=now;
            int n=int(h.dwBytesRecorded/2);
            double energy=0;
            for(int j=0;j<n;j++) energy+=double(data[i][j])*data[i][j];
            int rms=int(std::sqrt(energy/std::max(1,n)));
            c.level=std::min(100,rms/16);
            quiet=rms>115 ? 0 : quiet+n;
            // Do not store long periods of silence in manual mode.
            if(quiet<=3200 && !tooLong) {
                pcm.insert(pcm.end(),data[i],data[i]+n);
                if(pcm.size()>size_t(16000)*(advanced?15:3600)+6400) tooLong=true;
            }
            h.dwBytesRecorded=0;
            if(waveInAddBuffer(device,&h,sizeof h)) throw std::runtime_error("Microphone disconnected.");
            i=(i+1)%4;
        }
        if(c.cancel) return Audio();
        c.phase=Phase::Scoring;
        c.level=0;
        if(tooLong) throw std::runtime_error(advanced ? "Use a shorter reply, up to 15 seconds of speech." : "Recording too long. Try one sentence.");
        size_t first=pcm.size(),end=0;
        for(size_t j=0;j<pcm.size();j++) if(std::abs(int(pcm[j]))>300) {
            first=std::min(first,j); end=j+1;
        }
        if(end<=first+1800) return Audio();
        if(advanced && end-first>240000) throw std::runtime_error("Keep the spoken line under 15 seconds.");
        size_t pad=advanced ? std::min<size_t>(3200,(240000-(end-first))/2) : 3200;
        first-=std::min(first,pad);
        end=std::min(pcm.size(),end+pad);
        Audio out;
        out.reserve(end-first);
        for(size_t k=first;k<end;k++) out.push_back(pcm[k]/32768.f);
        return out;
    }
};

inline void play(const Audio& a,int volume,Control& c) {
    if(c.cancel || a.empty()) return;
    std::vector<short> pcm(a.size());
    for(size_t i=0;i<a.size();i++) pcm[i]=short(bounded(a[i],-1.f,1.f)*32767.f*volume/100.f);
    Signal signal;
    HWAVEOUT device=NULL;
    auto fmt=format16k();
    if(waveOutOpen(&device,WAVE_MAPPER,&fmt,reinterpret_cast<DWORD_PTR>(signal.event),0,CALLBACK_EVENT))
        throw std::runtime_error("Cannot open the default speaker.");
    WAVEHDR h = {};
    h.lpData=reinterpret_cast<char*>(&pcm[0]);
    h.dwBufferLength=DWORD(pcm.size()*2);
    bool ready=waveOutPrepareHeader(device,&h,sizeof h)==0;
    bool started=ready && waveOutWrite(device,&h,sizeof h)==0;
    auto begin=GetTickCount64();
    if(started) {
        c.phase=Phase::Playing;
        while(!c.cancel && !(h.dwFlags&WHDR_DONE)) {
            size_t pos=size_t(GetTickCount64()-begin)*16;
            if(pos>pcm.size()+48000) { started=false; break; }
            int peak=0;
            for(size_t i=pos;i<std::min(pos+640,pcm.size());++i) peak=std::max(peak,std::abs(int(pcm[i])));
            c.level=std::min(100,peak/180);
            signal.wait();
        }
    }
    c.phase=Phase::Finished;
    c.level=0;
    waveOutReset(device);
    if(ready) waveOutUnprepareHeader(device,&h,sizeof h);
    waveOutClose(device);
    if(!started) throw std::runtime_error("Playback failed. Check your output device.");
}
}
