#pragma once
/* Shared decoder for Windows and Android. Caller owns the float output. */
#include <stdlib.h>
#include <math.h>
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_SIMD
#define MINIMP3_IMPLEMENTATION
#include "minimp3.h"
enum { MP3_MAX_BYTES=4*1024*1024, MP3_MAX_SAMPLES=30*16000 };
static int decode_reference(const unsigned char* bytes,int size,float* out) {
    if(!bytes || !out || size<=0 || size>MP3_MAX_BYTES) return 0;
    mp3dec_t decoder;
    mp3dec_init(&decoder);
    short frame[MINIMP3_MAX_SAMPLES_PER_FRAME];
    int rate=0,used=0,offset=0;
    double phase=0,peak=0;
    float previous=0;
    // Keep interpolation continuous across MP3 frame boundaries.
    while(offset<size) {
        mp3dec_frame_info_t info;
        memset(&info,0,sizeof(info));
        int n=mp3dec_decode_frame(&decoder,bytes+offset,size-offset,frame,&info);
        if(info.frame_bytes<=0 || info.frame_bytes>size-offset) break;
        offset+=info.frame_bytes;
        if(!n) continue;
        if(info.layer!=3 || info.channels<1 || info.channels>2 || info.hz<8000 ||
           info.hz>48000 || (rate && info.hz!=rate)) return 0;
        rate=info.hz;
        for(int i=0;i<n;++i) {
            float v=info.channels==1 ? frame[i]/32768.f : (frame[2*i]+frame[2*i+1])/65536.f;
            while(phase<1) {
                if(used>=MP3_MAX_SAMPLES) return 0;
                float sample=previous+(v-previous)*(float)phase;
                out[used++]=sample;
                if(fabs(sample)>peak) peak=fabs(sample);
                phase+=rate/16000.;
            }
            phase-=1;
            previous=v;
        }
    }
    return used>=3200 && peak>0.001 ? used : 0;
}
