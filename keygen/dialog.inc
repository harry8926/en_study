#include <commdlg.h>
#include "gui.h"
static std::wstring field(HWND h,int id) {
    wchar_t text[32768]={};
    GetDlgItemTextW(h,id,text,_countof(text));
    std::wstring value(text);
    size_t start=value.find_first_not_of(L" \r\n\t");
    check(start!=std::wstring::npos,"Fill in all enabled fields.");
    return value.substr(start,value.find_last_not_of(L" \r\n\t")-start+1);
}
static void changeMode(HWND h,int mode) {
    bool init=mode==2, models=mode==1;
    SetDlgItemTextW(h,SECRET_LABEL,init?L"New private key":L"Issuer key");
    SetDlgItemTextW(h,DEVICE_LABEL,models?L"Device request":L"Installation ID");
    SetDlgItemTextW(h,OUTPUT_LABEL,init?L"Public header":L"License file");
    SetDlgItemTextW(h,IDOK,init?L"Create key pair":L"Create license");
    SetDlgItemTextW(h,NOTE,init?L"Only for a new issuer. Keep the private key offline and rebuild both clients with the new public header.":
        models?L"Select a Windows .req file and the matching model bundle. English is required.":
        L"Paste the 32-character ID from Windows or Android. Choose a new .lic filename.");
    for(int id=SECRET;id<=OUTPUT_PATH;++id) SetDlgItemTextW(h,id,L"");
    EnableWindow(GetDlgItem(h,DEVICE),!init);
    EnableWindow(GetDlgItem(h,PICK_DEVICE),models);
    EnableWindow(GetDlgItem(h,BUNDLE),models);
    EnableWindow(GetDlgItem(h,PICK_BUNDLE),models);
    for(int i=LANG_EN;i<=LANG_ZH;++i) EnableWindow(GetDlgItem(h,i),!init);
    if(models) CheckDlgButton(h,LANG_EN,BST_CHECKED);
    if(!init) {
        wchar_t exe[MAX_PATH]={};
        if(GetModuleFileNameW(NULL,exe,MAX_PATH)<MAX_PATH) {
            std::wstring path(exe);
            path=path.substr(0,path.find_last_of(L"\\/")+1)+L"..\\issuer.key";
            if(GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES)
                SetDlgItemTextW(h,SECRET,path.c_str());
        }
    }
}
static void browse(HWND h,int id,bool init) {
    wchar_t path[32768]={};
    OPENFILENAMEW dlg={};
    dlg.lStructSize=sizeof dlg; dlg.hwndOwner=h; dlg.lpstrFile=path; dlg.nMaxFile=_countof(path);
    dlg.lpstrFilter=L"All files\0*.*\0";
    bool save=id==OUTPUT_PATH || init;
    dlg.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT|OFN_PATHMUSTEXIST;
    if(!save) dlg.Flags|=OFN_FILEMUSTEXIST;
    dlg.lpstrDefExt=id==OUTPUT_PATH?(init?L"h":L"lic"):id==DEVICE?L"req":L"key";
    if(save?GetSaveFileNameW(&dlg):GetOpenFileNameW(&dlg)) SetDlgItemTextW(h,id,path);
}
static INT_PTR CALLBACK issuerDialog(HWND h,UINT msg,WPARAM wp,LPARAM) {
    if(msg==WM_INITDIALOG) {
        const wchar_t* choices[]={L"Issue a license",L"Issue with encrypted model keys",L"Initialize a new issuer"};
        for(int i=0;i<3;i++) SendDlgItemMessageW(h,OPERATION,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(choices[i]));
        SendDlgItemMessageW(h,OPERATION,CB_SETCURSEL,0,0);
        CheckDlgButton(h,LANG_EN,BST_CHECKED);
        changeMode(h,0);
        return TRUE;
    }
    if(msg!=WM_COMMAND) return FALSE;
    int id=LOWORD(wp),mode=int(SendDlgItemMessageW(h,OPERATION,CB_GETCURSEL,0,0));
    if(id==IDCANCEL) {EndDialog(h,0);return TRUE;}
    if(id==OPERATION && HIWORD(wp)==CBN_SELCHANGE) {changeMode(h,mode);return TRUE;}
    if(id>=PICK_SECRET && id<=PICK_OUTPUT) {browse(h,SECRET+id-PICK_SECRET,mode==2);return TRUE;}
    if(id!=IDOK) return FALSE;
    try {
        std::wstring secret=field(h,SECRET),output=field(h,OUTPUT_PATH);
        check(GetFileAttributesW(output.c_str())==INVALID_FILE_ATTRIBUTES,"Choose a new output file. Existing files are never replaced.");
        if(mode==2) {
            check(_wcsicmp(secret.c_str(),output.c_str())!=0,"Choose separate private key and header paths.");
            if(MessageBoxW(h,L"Create a new signing identity? Existing clients will need a matching public header.",L"New issuer",MB_YESNO|MB_DEFBUTTON2|MB_ICONWARNING)!=IDYES) return TRUE;
            initialize(secret.c_str(),output.c_str());
        } else {
            BYTE mask=0;
            for(int i=0;i<3;i++) if(IsDlgButtonChecked(h,LANG_EN+i)==BST_CHECKED) mask|=BYTE(1<<i);
            check(mask!=0,"Select at least one language.");
            std::wstring device=field(h,DEVICE);
            if(mode==1) issueModels(secret.c_str(),device.c_str(),field(h,BUNDLE).c_str(),output.c_str(),mask);
            else {
                CharUpperBuffW(&device[0],DWORD(device.size()));
                issue(secret.c_str(),device.c_str(),output.c_str(),mask);
            }
        }
        MessageBoxW(h,output.c_str(),mode==2?L"Key pair created. Public header":L"License created",MB_OK|MB_ICONINFORMATION);
        SetDlgItemTextW(h,OUTPUT_PATH,L"");
        SetDlgItemTextW(h,DEVICE,L"");
    } catch(const std::exception& e) {MessageBoxA(h,e.what(),"License issuer",MB_OK|MB_ICONERROR);}
    return TRUE;
}
