#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define NOMINMAX
#include <windows.h>
#include <dshow.h>
#include <wincrypt.h>
#include <algorithm>
#include <vector>
#include <string>
using std::min;
using std::max;
#include <gdiplus.h>
#include "ui_text.h"
#include "../app_values.h"

// The photo is sent to the server as text with this beginning.
#define FACE_PHOTO_PREFIX "data:image/jpeg;base64,"
#define FACE_REFRESH_TIMER 1

#define BYTES_PER_PIXEL 3 // 24-bit RGB
#define BYTES_PER_WORD 4  // every picture row ends on this boundary
#define PADDED_ROW_BYTES(width) (((width)*BYTES_PER_PIXEL+BYTES_PER_WORD-1)&~(BYTES_PER_WORD-1))

// Fixed identifiers of Windows components
#define GUID_SAMPLE_GRABBER {0xc1f400a0,0x3f08,0x11d3,{0x9f,0x0b,0,0x60,0x08,0x03,0x9e,0x37}}
#define GUID_SAMPLE_GRABBER_INTERFACE {0x6b652fff,0x11fe,0x4fce,{0x92,0xad,0x02,0x66,0xb5,0xd7,0xc7,0x8f}}
#define GUID_NULL_RENDERER {0xc1f400a4,0x3f08,0x11d3,{0x9f,0x0b,0,0x60,0x08,0x03,0x9e,0x37}}
#define GUID_JPEG_ENCODER {0x557cf401,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}}

bool openUsbCamera(IBaseFilter** capture);
namespace {
// The Windows 7 SDK omits qedit.h. Use the DirectShow sample grabber ABI.
struct Grabber: IUnknown {
    virtual HRESULT STDMETHODCALLTYPE SetOneShot(BOOL)=0;
    virtual HRESULT STDMETHODCALLTYPE SetMediaType(const AM_MEDIA_TYPE*)=0;
    virtual HRESULT STDMETHODCALLTYPE GetConnectedMediaType(AM_MEDIA_TYPE*)=0;
    virtual HRESULT STDMETHODCALLTYPE SetBufferSamples(BOOL)=0;
    virtual HRESULT STDMETHODCALLTYPE GetCurrentBuffer(long*,long*)=0;
    virtual HRESULT STDMETHODCALLTYPE GetCurrentSample(IMediaSample**)=0;
    virtual HRESULT STDMETHODCALLTYPE SetCallback(IUnknown*,long)=0;
};
const GUID grabberClass=GUID_SAMPLE_GRABBER;
const GUID grabberInterface=GUID_SAMPLE_GRABBER_INTERFACE;
const GUID nullRenderer=GUID_NULL_RENDERER;
template<class T> struct Com {
    T* p;
    Com():p(NULL){}
    void reset(){if(p) p->Release();p=NULL;}
    ~Com(){reset();}
    void** out(){return reinterpret_cast<void**>(&p);}
};
struct Camera {
    Com<IGraphBuilder> graph;
    Com<IMediaControl> control;
    Com<Grabber> grab;
    Gdiplus::Bitmap preview;
    std::vector<long> pixels;
    int width,height,stride;
    bool frozen,ready;
    ULONGLONG lastFrame;
    std::string jpeg;
    Camera():preview(FACE_PICTURE_SIZE,FACE_PICTURE_SIZE,PixelFormat24bppRGB),width(0),height(0),stride(0),
        frozen(false),ready(false),lastFrame(0){}
    ~Camera(){stop();}
    void stop(){
        if(control.p) control.p->Stop();
        control.reset();grab.reset();graph.reset();
    }
    bool open(){
        stop();
        frozen=ready=false;
        Com<IBaseFilter> source,filter,sink;
        Com<ICaptureGraphBuilder2> builder;
        if(!openUsbCamera(&source.p) ||
           FAILED(CoCreateInstance(CLSID_FilterGraph,NULL,CLSCTX_INPROC_SERVER,IID_IGraphBuilder,graph.out())) ||
           FAILED(CoCreateInstance(CLSID_CaptureGraphBuilder2,NULL,CLSCTX_INPROC_SERVER,IID_ICaptureGraphBuilder2,builder.out())) ||
           FAILED(builder.p->SetFiltergraph(graph.p)) ||
           FAILED(CoCreateInstance(grabberClass,NULL,CLSCTX_INPROC_SERVER,IID_IBaseFilter,filter.out())) ||
           FAILED(filter.p->QueryInterface(grabberInterface,grab.out())) ||
           FAILED(CoCreateInstance(nullRenderer,NULL,CLSCTX_INPROC_SERVER,IID_IBaseFilter,sink.out()))) return false;
        AM_MEDIA_TYPE mt={};
        mt.majortype=MEDIATYPE_Video;mt.subtype=MEDIASUBTYPE_RGB24;mt.formattype=FORMAT_VideoInfo;
        if(FAILED(grab.p->SetMediaType(&mt)) || FAILED(grab.p->SetBufferSamples(TRUE)) ||
           FAILED(graph.p->AddFilter(source.p,L"USB camera")) ||
           FAILED(graph.p->AddFilter(filter.p,L"RGB frames")) ||
           FAILED(graph.p->AddFilter(sink.p,L"Preview sink")) ||
           FAILED(builder.p->RenderStream(&PIN_CATEGORY_CAPTURE,&MEDIATYPE_Video,source.p,filter.p,sink.p)) ||
           FAILED(grab.p->GetConnectedMediaType(&mt))) return false;
        if(mt.formattype==FORMAT_VideoInfo && mt.cbFormat>=sizeof(VIDEOINFOHEADER)) {
            const BITMAPINFOHEADER& image=reinterpret_cast<VIDEOINFOHEADER*>(mt.pbFormat)->bmiHeader;
            width=image.biWidth;height=image.biHeight;
        }
        if(mt.pbFormat) CoTaskMemFree(mt.pbFormat);
        if(mt.pUnk) mt.pUnk->Release();
        // The height is negative when the camera sends the top row first.
        if(width<CAMERA_MIN_SIZE || width>CAMERA_MAX_SIZE || height>CAMERA_MAX_SIZE ||
           height< -CAMERA_MAX_SIZE || abs(height)<CAMERA_MIN_SIZE) return false;
        stride=PADDED_ROW_BYTES(width);
        pixels.resize(stride*abs(height)/BYTES_PER_WORD);
        lastFrame=GetTickCount64();
        return SUCCEEDED(graph.p->QueryInterface(IID_IMediaControl,control.out())) && SUCCEEDED(control.p->Run());
    }
    bool frame(){
        long bytes=long(pixels.size()*BYTES_PER_WORD);
        if(!grab.p || FAILED(grab.p->GetCurrentBuffer(&bytes,&pixels[0])) ||
           bytes!=long(pixels.size()*BYTES_PER_WORD)) return false;
        BYTE* first=reinterpret_cast<BYTE*>(&pixels[0]);
        if(height>0) first+=stride*(height-1);
        Gdiplus::Bitmap raw(width,abs(height),height>0?-stride:stride,PixelFormat24bppRGB,first);
        int side=min(width,abs(height));
        Gdiplus::Graphics g(&preview);
        if(g.DrawImage(&raw,Gdiplus::Rect(0,0,FACE_PICTURE_SIZE,FACE_PICTURE_SIZE),(width-side)/2,
                       (abs(height)-side)/2,side,side,Gdiplus::UnitPixel)!=Gdiplus::Ok) return false;
        lastFrame=GetTickCount64();
        return true;
    }
    bool encode(){
        const CLSID encoder=GUID_JPEG_ENCODER;
        Com<IStream> stream;
        if(FAILED(CreateStreamOnHGlobal(NULL,TRUE,&stream.p)) || preview.Save(stream.p,&encoder,NULL)!=Gdiplus::Ok) return false;
        STATSTG stat={};
        LARGE_INTEGER zero={};
        if(FAILED(stream.p->Stat(&stat,STATFLAG_NONAME)) || stat.cbSize.QuadPart>FACE_FILE_MAX_BYTES ||
           FAILED(stream.p->Seek(zero,STREAM_SEEK_SET,NULL))) return false;
        DWORD bytes=stat.cbSize.LowPart,used=0;
        std::vector<BYTE> buffer(bytes);
        if(!bytes || stream.p->Read(&buffer[0],bytes,NULL)!=S_OK) return false;
        DWORD format=CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF;
        if(!CryptBinaryToStringA(&buffer[0],bytes,format,NULL,&used)) return false;
        std::vector<char> encoded(used);
        if(!CryptBinaryToStringA(&buffer[0],bytes,format,&encoded[0],&used)) return false;
        jpeg=FACE_PHOTO_PREFIX;jpeg+=&encoded[0];
        return true;
    }
};
void beginPreview(HWND h,Camera& cam) {
    EnableWindow(GetDlgItem(h,IDOK),FALSE);
    bool opened=cam.open();
    SetDlgItemTextW(h,IDC_FACE_CAPTURE,opened?uiText(IDS_FACE_CAPTURE):uiText(IDS_FACE_RETRY_CAMERA));
    EnableWindow(GetDlgItem(h,IDC_FACE_CAPTURE),!opened);
    SetDlgItemTextW(h,IDC_FACE_STATUS,opened?uiText(IDS_FACE_OPENING_CAMERA):uiText(IDS_FACE_NO_CAMERA));
    if(opened) SetTimer(h,FACE_REFRESH_TIMER,CAMERA_REFRESH_MS,NULL); else cam.stop();
    InvalidateRect(GetDlgItem(h,IDC_FACE_PREVIEW),NULL,FALSE);
}
INT_PTR CALLBACK dialogProc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
    Camera* c=reinterpret_cast<Camera*>(GetWindowLongPtrW(h,DWLP_USER));
    try {
        if(msg==WM_INITDIALOG) {
            SetWindowLongPtrW(h,DWLP_USER,lp);
            beginPreview(h,*reinterpret_cast<Camera*>(lp));return TRUE;
        }
        if(!c) return FALSE;
        if(msg==WM_TIMER && !c->frozen) {
            if(c->frame()) {
                if(!c->ready) {
                    c->ready=true;
                    EnableWindow(GetDlgItem(h,IDC_FACE_CAPTURE),TRUE);
                    SetDlgItemTextW(h,IDC_FACE_STATUS,uiText(IDS_FACE_LOOK));
                }
                InvalidateRect(GetDlgItem(h,IDC_FACE_PREVIEW),NULL,FALSE);
            } else if(GetTickCount64()-c->lastFrame>CAMERA_NO_PICTURE_MS) {
                KillTimer(h,FACE_REFRESH_TIMER);c->stop();c->ready=false;
                SetDlgItemTextW(h,IDC_FACE_STATUS,uiText(IDS_FACE_NO_PICTURE));
                SetDlgItemTextW(h,IDC_FACE_CAPTURE,uiText(IDS_FACE_RETRY_CAMERA));
                EnableWindow(GetDlgItem(h,IDC_FACE_CAPTURE),TRUE);
            }
            return TRUE;
        }
        if(msg==WM_DRAWITEM && wp==IDC_FACE_PREVIEW) {
            DRAWITEMSTRUCT& d=*reinterpret_cast<DRAWITEMSTRUCT*>(lp);
            Gdiplus::Graphics g(d.hDC);
            int w=d.rcItem.right,ht=d.rcItem.bottom,side=min(w,ht);
            g.Clear(Gdiplus::Color(CAMERA_BACKGROUND_COLOR));
            if(c->ready) g.DrawImage(&c->preview,(w-side)/2,(ht-side)/2,side,side);
            return TRUE;
        }
        if(msg==WM_COMMAND && LOWORD(wp)==IDC_FACE_CAPTURE) {
            if(c->frozen || !c->ready) beginPreview(h,*c);
            else {
                KillTimer(h,FACE_REFRESH_TIMER);c->frozen=true;c->stop();
                SetDlgItemTextW(h,IDC_FACE_CAPTURE,uiText(IDS_FACE_RETAKE));
                SetDlgItemTextW(h,IDC_FACE_STATUS,uiText(IDS_FACE_CHECK_PHOTO));
                EnableWindow(GetDlgItem(h,IDOK),TRUE);
            }
            return TRUE;
        }
        if(msg==WM_COMMAND && LOWORD(wp)==IDOK && c->frozen) {
            if(c->encode()) EndDialog(h,IDOK);
            else SetDlgItemTextW(h,IDC_FACE_STATUS,uiText(IDS_FACE_CANNOT_ENCODE));
            return TRUE;
        }
        if(msg==WM_CLOSE || (msg==WM_COMMAND && LOWORD(wp)==IDCANCEL)) {
            EndDialog(h,IDCANCEL);return TRUE;
        }
    } catch(...) {EndDialog(h,-1);return TRUE;}
    return FALSE;
}
}
bool captureFace(HWND parent,std::string& jpeg) {
    HRESULT hr=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
    if(FAILED(hr) && hr!=RPC_E_CHANGED_MODE) return false;
    bool ok=false;
    {
        Camera camera;
        ok=DialogBoxParamW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(IDD_FACE),parent,dialogProc,
                           reinterpret_cast<LPARAM>(&camera))==IDOK;
        if(ok) jpeg.swap(camera.jpeg);
    }
    if(SUCCEEDED(hr)) CoUninitialize();
    return ok;
}
