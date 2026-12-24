#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <initguid.h>
#include <mmdeviceapi.h>
#include <propsys.h>
#include <dshow.h>
#include <string>
#include "ui_text.h"
#include "../app_values.h"

namespace {
template<class T> struct Ref {
    T *p;
    Ref():p(NULL) {}
    ~Ref() { if(p) p->Release(); }
private:
    Ref(const Ref&);
    Ref& operator=(const Ref&);
};

// Windows reports many analog jacks as Speakers. Do not claim a headset is attached in that case.
bool endpoint(EDataFlow flow) {
    Ref<IMMDeviceEnumerator> devices;
    Ref<IMMDeviceCollection> list;
    if(FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator),NULL,CLSCTX_INPROC_SERVER,
        __uuidof(IMMDeviceEnumerator),(void**)&devices.p)) ||
       FAILED(devices.p->EnumAudioEndpoints(flow,DEVICE_STATE_ACTIVE,&list.p))) return false;
    UINT count=0;
    list.p->GetCount(&count);
    for(UINT i=0;i<count;++i) {
        Ref<IMMDevice> device;
        Ref<IPropertyStore> props;
        if(FAILED(list.p->Item(i,&device.p)) ||
           FAILED(device.p->OpenPropertyStore(STGM_READ,&props.p))) continue;
        PROPVARIANT value;
        PropVariantInit(&value);
        HRESULT hr=props.p->GetValue(PKEY_AudioEndpoint_FormFactor,&value);
        bool match=SUCCEEDED(hr) && value.vt==VT_UI4 && (value.ulVal==Headset ||
            (flow==eCapture ? value.ulVal==Microphone : value.ulVal==Headphones));
        PropVariantClear(&value);
        if(match) return true;
    }
    return false;
}

bool usbCamera(IBaseFilter** capture=NULL) {
    Ref<ICreateDevEnum> devices;
    Ref<IEnumMoniker> cameras;
    if(FAILED(CoCreateInstance(CLSID_SystemDeviceEnum,NULL,CLSCTX_INPROC_SERVER,
        IID_ICreateDevEnum,(void**)&devices.p)) ||
       devices.p->CreateClassEnumerator(CLSID_VideoInputDeviceCategory,&cameras.p,0)!=S_OK) return false;
    for(;;) {
        Ref<IMoniker> camera;
        Ref<IPropertyBag> props;
        if(cameras.p->Next(1,&camera.p,NULL)!=S_OK) return false;
        if(FAILED(camera.p->BindToStorage(NULL,NULL,IID_IPropertyBag,(void**)&props.p))) continue;
        VARIANT path;
        VariantInit(&path);
        HRESULT hr=props.p->Read(L"DevicePath",&path,NULL);
        bool found=SUCCEEDED(hr) && path.vt==VT_BSTR && path.bstrVal &&
            _wcsnicmp(path.bstrVal,L"\\\\?\\usb#",8)==0;
        VariantClear(&path);
        if(found && (!capture || SUCCEEDED(camera.p->BindToObject(NULL,NULL,IID_IBaseFilter,(void**)capture)))) return true;
    }
}
}

int connectedTestDevices() {
    HRESULT hr=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
    bool ready=SUCCEEDED(hr)||hr==RPC_E_CHANGED_MODE;
    bool mic=ready&&endpoint(eCapture), headphones=ready&&endpoint(eRender), camera=ready&&usbCamera();
    if(SUCCEEDED(hr)) CoUninitialize();
    return (mic?DEVICE_MICROPHONE:0)|(headphones?DEVICE_HEADPHONES:0)|(camera?DEVICE_CAMERA:0);
}
bool checkDevices(HWND parent,bool beforeTest) {
    int devices=connectedTestDevices();
    bool mic=(devices&DEVICE_MICROPHONE)!=0, headphones=(devices&DEVICE_HEADPHONES)!=0,
        camera=(devices&DEVICE_CAMERA)!=0;
    bool all=devices==DEVICE_ALL;
    if(all && beforeTest) return true;
    std::wstring message=uiText(IDS_DEVICE_MICROPHONE_LABEL);
    message+=mic?uiText(IDS_CONNECTED):uiText(IDS_NOT_DETECTED);
    message+=uiText(IDS_DEVICE_HEADPHONES_LABEL);
    message+=headphones?uiText(IDS_CONNECTED):uiText(IDS_NOT_DETECTED);
    message+=uiText(IDS_DEVICE_CAMERA_LABEL);
    message+=camera?uiText(IDS_CONNECTED):uiText(IDS_NOT_DETECTED);
    if(!all) message+=uiText(IDS_CHECK_CABLES);
    if(beforeTest) message+=uiText(IDS_START_TEST_ANYWAY);
    int result=MessageBoxW(parent,message.c_str(),uiText(IDS_DEVICE_CHECK),
        (beforeTest?MB_YESNO|MB_DEFBUTTON2:MB_OK)|(all?MB_ICONINFORMATION:MB_ICONWARNING));
    return !beforeTest || result==IDYES;
}

bool openUsbCamera(IBaseFilter** capture) {return usbCamera(capture);}
