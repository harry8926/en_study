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
    Signal():event(CreateEventW(NULL,FALSE,FALSE,
                                NULL)) { if(!event) throw std::runtime_error(MESSAGE_CANNOT_INITIALIZE_SOUND_EVENTS); }
    ~Signal() { CloseHandle(event); }
    void wait() const { WaitForSingleObject(event,SOUND_WAIT_MS); }
};
inline WAVEFORMATEX format16k() {
    WAVEFORMATEX fmt={WAVE_FORMAT_PCM,AUDIO_CHANNELS,AUDIO_SAMPLES_PER_SECOND,
        AUDIO_SAMPLES_PER_SECOND*AUDIO_BYTES_PER_SAMPLE,AUDIO_BYTES_PER_SAMPLE,AUDIO_BITS_PER_SAMPLE,0};
    return fmt;
}

// Several short buffers keep input flowing while the worker checks cancellation.
// Only samples between the first and last active blocks are passed to scoring.
class Microphone {
    Signal signal;
    HWAVEIN device;
    std::array<WAVEHDR,MICROPHONE_BUFFER_COUNT> buffers;
    short data[MICROPHONE_BUFFER_COUNT][MICROPHONE_BUFFER_SAMPLES];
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
            throw std::runtime_error(MESSAGE_CANNOT_OPEN_MICROPHONE);
        for(int i=0;i<MICROPHONE_BUFFER_COUNT;i++) {
            auto& h=buffers[i];
            h.lpData=reinterpret_cast<char*>(data[i]);
            h.dwBufferLength=sizeof(data[i]);
            if(waveInPrepareHeader(device,&h,sizeof h)) throw std::runtime_error(MESSAGE_MICROPHONE_SETUP_FAILED);
            ++prepared;
            if(waveInAddBuffer(device,&h,sizeof h)) throw std::runtime_error(MESSAGE_CANNOT_QUEUE_MICROPHONE_BUFFER);
        }
        if(waveInStart(device)) throw std::runtime_error(MESSAGE_CANNOT_START_MICROPHONE);
        c.seconds=limit; c.phase=Phase::Listening;
        ULONGLONG start=GetTickCount64(), last=start;
        std::vector<short> pcm;
        int i=0, quiet=0;
        bool tooLong=false;
        while(!c.cancel && !c.submit) {
            auto now=GetTickCount64();
            if(limit) {
                int left=limit-int((now-start)/MS_PER_SECOND);
                if(left<=0) break;
                c.seconds=left;
            }
            if(now-last>MICROPHONE_LOST_MS) throw std::runtime_error(MESSAGE_THE_MICROPHONE_STOPPED_RESPONDING);
            auto& h=buffers[i];
            if(!(h.dwFlags&WHDR_DONE)) { signal.wait(); continue; }
            last=now;
            int n=int(h.dwBytesRecorded/AUDIO_BYTES_PER_SAMPLE);
            double energy=0;
            for(int j=0;j<n;j++) energy+=double(data[i][j])*data[i][j];
            int rms=int(std::sqrt(energy/std::max(1,n)));
            c.level=std::min(LEVEL_MAX,rms/MICROPHONE_LEVEL_DIVISOR);
            quiet=rms>MICROPHONE_QUIET_LEVEL ? 0 : quiet+n;
            // Do not store long periods of silence in manual mode.
            if(quiet<=MICROPHONE_KEPT_SILENCE_SAMPLES && !tooLong) {
                pcm.insert(pcm.end(),data[i],data[i]+n);
                if(pcm.size()>size_t(AUDIO_SAMPLES_PER_SECOND)*(advanced?RECORDING_MAX_SECONDS:REPLY_TIME_MAX_SECONDS)
                       +MICROPHONE_EXTRA_SAMPLES) tooLong=true;
            }
            h.dwBytesRecorded=0;
            if(waveInAddBuffer(device,&h,sizeof h)) throw std::runtime_error(MESSAGE_MICROPHONE_DISCONNECTED);
            i=(i+1)%MICROPHONE_BUFFER_COUNT;
        }
        if(c.cancel) return Audio();
        c.phase=Phase::Scoring;
        c.level=0;
        if(tooLong) throw std::runtime_error(advanced ? MESSAGE_REPLY_TOO_LONG : MESSAGE_RECORDING_TOO_LONG);
        size_t first=pcm.size(),end=0;
        for(size_t j=0;j<pcm.size();j++) if(std::abs(int(pcm[j]))>SPEECH_START_LEVEL) {
            first=std::min(first,j); end=j+1;
        }
        if(end<=first+SPEECH_MIN_SAMPLES) return Audio();
        if(advanced && end-first>RECORDING_MAX_SAMPLES) throw std::runtime_error(MESSAGE_LINE_TOO_LONG);
        size_t pad=advanced ? std::min<size_t>(SPEECH_MARGIN_SAMPLES,(RECORDING_MAX_SAMPLES-(end-first))/2)
                            : SPEECH_MARGIN_SAMPLES;
        first-=std::min(first,pad);
        end=std::min(pcm.size(),end+pad);
        Audio out;
        out.reserve(end-first);
        for(size_t k=first;k<end;k++) out.push_back(pcm[k]/float(SAMPLE_LIMIT));
        return out;
    }
};

inline void play(const Audio& a,int volume,Control& c) {
    if(c.cancel || a.empty()) return;
    std::vector<short> pcm(a.size());
    for(size_t i=0;i<a.size();i++) pcm[i]=short(bounded(a[i],-1.f,
                                                        1.f)*float(SAMPLE_LIMIT-1)*volume/float(VOLUME_MAX_PERCENT));
    Signal signal;
    HWAVEOUT device=NULL;
    auto fmt=format16k();
    if(waveOutOpen(&device,WAVE_MAPPER,&fmt,reinterpret_cast<DWORD_PTR>(signal.event),0,CALLBACK_EVENT))
        throw std::runtime_error(MESSAGE_CANNOT_OPEN_THE_DEFAULT_SPEAKER);
    WAVEHDR h = {};
    h.lpData=reinterpret_cast<char*>(&pcm[0]);
    h.dwBufferLength=DWORD(pcm.size()*AUDIO_BYTES_PER_SAMPLE);
    bool ready=waveOutPrepareHeader(device,&h,sizeof h)==0;
    bool started=ready && waveOutWrite(device,&h,sizeof h)==0;
    auto begin=GetTickCount64();
    if(started) {
        c.phase=Phase::Playing;
        while(!c.cancel && !(h.dwFlags&WHDR_DONE)) {
            size_t pos=size_t(GetTickCount64()-begin)*AUDIO_SAMPLES_PER_MS;
            if(pos>pcm.size()+PLAYBACK_LATE_SAMPLES) { started=false; break; }
            int peak=0;
            for(size_t i=pos;i<std::min(pos+PLAYBACK_LEVEL_SAMPLES,pcm.size());++i) peak=std::max(peak,
                std::abs(int(pcm[i])));
            c.level=std::min(LEVEL_MAX,peak/PLAYBACK_LEVEL_DIVISOR);
            signal.wait();
        }
    }
    c.phase=Phase::Finished;
    c.level=0;
    waveOutReset(device);
    if(ready) waveOutUnprepareHeader(device,&h,sizeof h);
    waveOutClose(device);
    if(!started) throw std::runtime_error(MESSAGE_PLAYBACK_FAILED);
}
}
