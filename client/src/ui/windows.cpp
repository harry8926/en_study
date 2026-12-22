#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#define NOMINMAX
#include <windows.h>
#ifndef LOAD_LIBRARY_SEARCH_SYSTEM32
#define LOAD_LIBRARY_SEARCH_SYSTEM32 0x00000800
#endif
#include <richedit.h>
#include <commctrl.h>
#include "themes.h"
#include <algorithm>
// Older Windows SDK GDI+ headers call min and max without qualification.
using std::min;
using std::max;
#include <gdiplus.h>
#include "../../resource.h"
#include <commdlg.h>
#include <shlobj.h>
#include "../speech/audio_win.h"
#include "worker.h"
#include "../licensing/license.h"
#include "../classroom/classroom.h"


#include <map>
#include <fstream>
#include <ctime>
#include <numeric>
#include <sstream>
#include <iomanip>
#include <utility>
#include <cmath>

using namespace std;
using namespace practice;
int connectedTestDevices();
bool captureFace(HWND parent,std::string& jpeg);
bool checkDevices(HWND parent,bool beforeTest);

static INT_PTR CALLBACK passwordDialog(HWND dialog,UINT msg,WPARAM wp,LPARAM lp) {
    if(msg==WM_INITDIALOG) {
        SetWindowLongPtrW(dialog,DWLP_USER,lp);
        for(int id=IDC_CURRENT_PASS;id<=IDC_CONFIRM_PASS;++id)
            SendDlgItemMessageW(dialog,id,EM_SETLIMITTEXT,128,0);
        return TRUE;
    }
    if(msg==WM_COMMAND && LOWORD(wp)==IDCANCEL) {EndDialog(dialog,IDCANCEL);return TRUE;}
    if(msg!=WM_COMMAND || LOWORD(wp)!=IDOK) return FALSE;
    wchar_t current[129]={},next[129]={},confirm[129]={};
    GetDlgItemTextW(dialog,IDC_CURRENT_PASS,current,129);
    GetDlgItemTextW(dialog,IDC_NEW_PASS,next,129);
    GetDlgItemTextW(dialog,IDC_CONFIRM_PASS,confirm,129);
    const wchar_t* error=NULL;
    if(!current[0] || wcslen(next)<10) error=L"Enter the current password and at least 10 characters for the new password.";
    else if(wcscmp(next,confirm)) error=L"The new passwords do not match.";
    else if(!wcscmp(next,current)) error=L"Choose a different password.";
    else try {
        classroom::Object& body=*reinterpret_cast<classroom::Object*>(GetWindowLongPtrW(dialog,DWLP_USER));
        body["currentPassword"]=classroom::Json(classroom::utf8(current));
        body["newPassword"]=classroom::Json(classroom::utf8(next));
    } catch(...) {error=L"Unable to read the password.";}
    SecureZeroMemory(current,sizeof current);
    SecureZeroMemory(next,sizeof next);
    SecureZeroMemory(confirm,sizeof confirm);
    if(error) MessageBoxW(dialog,error,L"Change password",MB_OK|MB_ICONWARNING);
    else EndDialog(dialog,IDOK);
    return TRUE;
}

namespace {
enum Id {
    Study=101,Talk,UnitBox,LineBox,Role,Evaluation,Timer,Seconds,HideBots,HideMine,
    VoiceA,VoiceB,VoiceC,Speed,Volume,Prev,Next,Example,Replay,WordBox,WordPlay,
    MainAction,Pause,Skip,End,Results,OpenWave,Options,Done,Devices,ThemeBox,Anna,Ben,Clara,LanguageBox,LicensePage,InstallId,CopyId,ModelRequest,Activate,ContinuePractice,
    TestRoom,ServerUrl,StudentName,StudentPass,RoomList,RoomAction,RoomBack,RoomLibrary,RoomRefresh,RoomPassword,PickEnglish,PickRussian,PickChinese,PickLicense,FirstUnit=500
};
struct Task {enum Value { None, Sample, Playback, Record, Bot };};
struct Outcome { Audio audio; Report report; };
wstring wide(const string& s) {
    if(s.empty()) return wstring();
    int n=MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0);
    wstring w(n,L' ');
    MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),&w[0],n);
    return w;
}
wstring num(int n) {wostringstream out; out<<n; return out.str();}
RECT bounds(int x,int y,int r,int b) {RECT rect={x,y,r,b};return rect;}
void fill(HDC dc,RECT r,COLORREF color) {
    auto b=CreateSolidBrush(color); FillRect(dc,&r,b); DeleteObject(b);
}
struct App : Palette {
    App():Palette(themes[0]),onLicense(false),picking(true),currentLanguage(Language::English),nextCheck(0),window(NULL),normal(NULL),bold(NULL),large(NULL),title(NULL),
        pale(CreateSolidBrush(paper)),surfaceBrush(CreateSolidBrush(surface)),editBrush(NULL),editColor(surface),dpi(96),width(0),height(0),
        study(true),running(false),paused(false),finished(false),turn(0),mark(-1),personal(-1),
        advanceAt(0),scoredAt(0),job(Task::None),small(NULL),brand(NULL),editing(false),hot(NULL),
        after(After::None) {std::fill(bars.begin(),bars.end(),0);}
    licensing::License entitlement;
    bool onLicense,picking;
    Language::Value currentLanguage;
    wstring pickerMessage,licenseError,pendingWave;
    ULONGLONG nextCheck;
    wstring licenseMessage;
    HWND window;
    map<int,HWND> controls;
    HFONT normal,bold,large,title;
    HBRUSH pale,surfaceBrush,editBrush;
    COLORREF editColor;
    vector<Unit> units;
    unique_ptr<Speech> speech;
    wstring ini;
    int dpi,width,height;
    bool study,running,paused,finished;
    int turn,mark,personal;
    ULONGLONG advanceAt,scoredAt;
    vector<double> scores;
    vector<pair<int,wstring>> reviews;
    wstring status;
    Task::Value job;
    Control control;
    Worker<Outcome> work;
    Audio take;
    Report last;
    array<int,36> bars;
    int px(int v) const {return MulDiv(v,dpi,96);}
    HWND get(int id) const {return controls.at(id);}
    int selected(int id) const {return int(SendMessageW(get(id),CB_GETCURSEL,0,0));}
    bool checked(int id) const {return SendMessageW(get(id),BM_GETCHECK,0,0)==BST_CHECKED;}
    int number(int id,int low,int high) const {
        BOOL ok=FALSE;
        int n=int(GetDlgItemInt(window,id,&ok,FALSE));
        return ok ? bounded(n,low,high) : low;
    }
    const Unit& unit() const {return units.at(selected(UnitBox));}
    const Line& line() const {return unit().lines.at(turn);}
    Language::Value language() const { return currentLanguage; }

    void openPicker() {
        editing=false;
        room.visible=false;
        onLicense=false;
        picking=true;
        sync();
        int preferred=bounded(pref(L"Language",0),0,2);
        if(!entitlement.permits(preferred))
            for(int i=0;i<3;i++) if(entitlement.permits(i)) {preferred=i;break;}
        SetFocus(get(PickEnglish+preferred));
    }

    bool refreshLicense() {
        nextCheck=GetTickCount64()+60000;
        try {
            entitlement.refresh();
            licenseError.clear();
            if(controls.count(InstallId)) caption(InstallId,entitlement.id().c_str());
            return true;
        } catch(const exception& e) {
            licenseError=wide(e.what());
            return false;
        }
    }

    void chooseLanguage(int index) {
        if(index<0 || index>2) return;
        const wstring name=licensing::languageNames(BYTE(1<<index));
        pickerMessage.clear();
        if(!refreshLicense() || !entitlement.permits(index)) {
            licenseMessage=!licenseError.empty()?licenseError:entitlement.allowed()?
                name+L" is not included. Open a license that includes "+name+L".":
                L"Activate a license that includes "+name+L" to continue.";
            onLicense=true;
            sync();
            SetFocus(get(Activate));
            return;
        }
        try {
            Language::Value target=Language::Value(index);
            if(target==Language::English && entitlement.protectedModels()) {
                try {
                    licensing::KeyBundle keys;
                    entitlement.modelKeys(keys);
                } catch(const exception& e) {
                    licenseMessage=wide(e.what()); onLicense=true; sync(); SetFocus(get(ModelRequest)); return;
                }
            }
            vector<Unit> next=readUnits(target);
            if(next.size()!=units.size()) throw runtime_error("Incomplete lesson pack.");
            checkPack(target);
            units.swap(next);
            currentLanguage=target;
        } catch(const exception& e) {
            pickerMessage=name+L" could not open. "+wide(e.what());
            sync();
            return;
        }
        for(size_t i=0;i<units.size();++i)
            caption(FirstUnit+int(i),wide(units[i].title).c_str());
        caption(LanguageBox,(name+L"   \u203a").c_str());
        save(L"Language",index);
        picking=false;
        onLicense=false;
        populateLines();
        reset();
        SetFocus(get(MainAction));
        if(!pendingWave.empty()) {
            wstring path;
            path.swap(pendingWave);
            importWave(path);
        }
    }

    void checkPack(Language::Value lang) const {
        const char* en[]={"voice/en_US-libritts-high.onnx","voice/tokens.txt","study/hubert.onnx",
            "whisper/tiny.en-encoder.int8.onnx","whisper/tiny.en-decoder.int8.onnx","whisper/tiny.en-tokens.txt",NULL};
        const char* ru[]={"ru_RU-irina-medium.onnx","tokens.txt","asr/encoder.int8.onnx",
            "asr/decoder.onnx","asr/joiner.int8.onnx","asr/tokens.txt",NULL};
        const char* zh[]={"zh_CN-huayan-medium.onnx","tokens.txt","asr/model.int8.onnx","asr/tokens.txt",NULL};
        const char** files=lang==Language::English?en:lang==Language::Russian?ru:zh;
        for(int i=0;files[i];i++) {
            string path=languageDir(lang)+files[i];
            if(lang==Language::English && entitlement.protectedModels() && path.substr(path.size()-5)==".onnx")
                path+=".enc";
            WIN32_FILE_ATTRIBUTE_DATA data;
            if(!GetFileAttributesExA(path.c_str(),GetFileExInfoStandard,&data) ||
               (data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || (!data.nFileSizeHigh && !data.nFileSizeLow))
                throw runtime_error("Missing or empty file: "+path);
        }
    }
    bool english() const {return language()==Language::English;}
    Mode::Value mode() const {return !english()?Mode::Words:study?Mode::Advanced:Mode::Value(selected(Evaluation));}
    bool mine() const {return study || line().role==selected(Role);}
    bool hidden() const {return !study && checked(mine()?HideMine:HideBots);}
    int pref(const wstring& key,int fallback) const {
        return int(GetPrivateProfileIntW(L"Practice",key.c_str(),fallback,ini.c_str()));
    }
    void save(const wstring& key,int value) {
        WritePrivateProfileStringW(L"Practice",key.c_str(),num(value).c_str(),ini.c_str());
    }
    wstring bestKey() const {
        return L"Best."+num(selected(UnitBox))+L"."+num(selected(Role))+L"."+num(english()?selected(Evaluation):0)+(english()?wstring():L".Lang"+num(language()));
    }
    void settings(bool write) {
        serverSetting(write);
        int preferences[]={UnitBox,Role,Evaluation,Timer,HideBots,HideMine,VoiceA,VoiceB,VoiceC,Speed,Volume,Seconds};
        for(size_t q=0;q<_countof(preferences);++q) {int id=preferences[q];
            wstring key=L"Option."+num(id);
            if(id==HideBots || id==HideMine) {
                if(write) save(key,checked(id));
                else SendMessageW(get(id),BM_SETCHECK,pref(key,0)?BST_CHECKED:BST_UNCHECKED,0);
            } else if(id==UnitBox || id==Role || id==Evaluation || id==Timer) {
                if(write) save(key,selected(id));
                else {
                    int count=int(SendMessageW(get(id),CB_GETCOUNT,0,0));
                    SendMessageW(get(id),CB_SETCURSEL,bounded(pref(key,id==Evaluation?2:0),0,count-1),0);
                }
            } else {
                int lo=id==Seconds?1:id==Speed?50:0;
                int hi=id==Seconds?3600:id==Speed?150:id==Volume?100:903;
                int fallback=id==Seconds?60:id==VoiceB?66:id==VoiceC?4:id==VoiceA?0:100;
                int v=write?number(id,lo,hi):bounded(pref(key,fallback),lo,hi);
                SetDlgItemInt(window,id,v,FALSE);
                if(write) save(key,v);
            }
        }
    }

    HFONT font(int size,int weight) {
        return CreateFontW(-px(size),0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Segoe UI");
    }
    void add(int id,const wchar_t* type,const wchar_t* label,DWORD style) {
        auto w=CreateWindowExW(0,type,label,WS_CHILD|WS_VISIBLE|WS_TABSTOP|style,0,0,0,0,
                window,reinterpret_cast<HMENU>(INT_PTR(id)),GetModuleHandleW(nullptr),nullptr);
        if(!w) throw runtime_error("Unable to create a Windows control.");
        controls[id]=w;
        SendMessageW(w,WM_SETFONT,reinterpret_cast<WPARAM>(normal),TRUE);
    }
    void item(int id,const wstring& text) {
        SendMessageW(get(id),CB_ADDSTRING,0,reinterpret_cast<LPARAM>(text.c_str()));
    }
    void populateLines() {
        SendMessageW(get(LineBox),CB_RESETCONTENT,0,0);
        int i=0;
        for(size_t k=0;k<unit().lines.size();++k) {const Line& l=unit().lines[k]; item(LineBox,num(++i)+L"   "+wide(names[l.role])+L"   \u00b7   "+wide(l.text));}
        SendMessageW(get(LineBox),CB_SETCURSEL,0,0);
    }
    void checkLicense() {
        bool ok=refreshLicense();
        if(!picking && (!ok || !entitlement.permits(room.visible?0:language()))) {
            editing=false; room.visible=false; picking=true;
            pickerMessage=ok?L"Your license has changed. Choose an available language.":licenseError;
        }
    }
    void exportRequest() {
        wchar_t path[MAX_PATH]={};
        OPENFILENAMEW dialog={};
        dialog.lStructSize=sizeof dialog; dialog.hwndOwner=window;
        dialog.lpstrFilter=L"Model request (*.req)\0*.req\0";
        dialog.lpstrDefExt=L"req"; dialog.lpstrFile=path; dialog.nMaxFile=MAX_PATH;
        dialog.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
        if(!GetSaveFileNameW(&dialog)) return;
        try {
            licensing::DeviceKey().exportRequest(entitlement.id(),path);
            licenseMessage=L"Send the .req file to your license issuer for encrypted models.";
        } catch(const exception& e) {licenseMessage=wide(e.what());}
        sync();
    }
    void importLicense() {
        wchar_t path[32768]={};
        OPENFILENAMEW dialog={};
        dialog.lStructSize=sizeof dialog;dialog.hwndOwner=window;
        dialog.lpstrFilter=L"English Practice license (*.lic)\0*.lic\0";
        dialog.lpstrFile=path;dialog.nMaxFile=_countof(path);
        dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
        if(!GetOpenFileNameW(&dialog)) return;
        try {
            entitlement.activate(path);
            licenseError.clear(); picking=true; SetFocus(get(ContinuePractice));
            licenseMessage=L"Activation complete. Choose a licensed language to continue.";
        } catch(const exception& e) {licenseMessage=wide(e.what());}
        sync();
    }
    void create(HWND h) {
        window=h;
        HDC dc=GetDC(h); dpi=GetDeviceCaps(dc,LOGPIXELSY); ReleaseDC(h,dc);
        small=font(12,600); brand=font(17,600);
        normal=font(15,400); bold=font(15,600); large=font(23,600); title=font(27,600);
        units=readUnits();
        speech.reset(new Speech);
        wchar_t dir[MAX_PATH] = {};
        if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA|CSIDL_FLAG_CREATE,nullptr,0,dir)))
            throw runtime_error("Cannot locate Local AppData.");
        ini=wstring(dir)+L"\\VoiceNotes";
        if(!CreateDirectoryW(ini.c_str(),NULL) && GetLastError()!=ERROR_ALREADY_EXISTS)
            throw runtime_error("Cannot create preferences folder.");
        loadIncidents(ini);
        ini+=L"\\English.ini";
        auto button=[&](int id,const wchar_t* text){add(id,L"BUTTON",text,BS_OWNERDRAW);};
        checkLicense();
        button(PickEnglish,L"English");
        button(PickRussian,L"Russian");
        button(PickChinese,L"Mandarin Chinese");
        button(PickLicense,L"Manage license");
        button(LanguageBox,L"Choose language");
        button(LicensePage,L"License");
        button(CopyId,L"Copy ID");
        button(ModelRequest,L"Export model request");
        button(Activate,L"Open license file");
        button(ContinuePractice,L"Continue practice");
        add(InstallId,L"EDIT",entitlement.id().c_str(),ES_AUTOHSCROLL|ES_READONLY);
        button(TestRoom,L"Test room"); button(RoomAction,L"Sign in"); button(RoomBack,L"Sign out");
        button(RoomLibrary,L"Study materials"); button(RoomRefresh,L"Refresh");
        button(RoomPassword,L"Change password"); button(Devices,L"Check devices");
        add(ServerUrl,L"EDIT",L"",ES_AUTOHSCROLL);
        add(StudentName,L"EDIT",L"",ES_AUTOHSCROLL);
        add(StudentPass,L"EDIT",L"",ES_AUTOHSCROLL|ES_PASSWORD);
        SendMessageW(get(ServerUrl),EM_SETLIMITTEXT,500,0);
        SendMessageW(get(StudentName),EM_SETLIMITTEXT,40,0);
        SendMessageW(get(StudentPass),EM_SETLIMITTEXT,128,0);
        button(Anna,L"Anna"); button(Ben,L"Ben"); button(Clara,L"Clara");
        button(Options,L"Settings"); button(Done,L"Save settings");
        for(int i=0;i<int(units.size());++i) button(FirstUnit+i,wide(units[i].title).c_str());
        button(Study,L"Study"); button(Talk,L"Conversation");
        int hiddenLists[]={UnitBox,Role};
        for(size_t q=0;q<_countof(hiddenLists);++q) {int id=hiddenLists[q]; add(id,L"COMBOBOX",L"",CBS_DROPDOWNLIST); }
        int selectors[]={LineBox,Evaluation,Timer,WordBox,ThemeBox,RoomList};
        for(size_t q=0;q<_countof(selectors);++q) {int id=selectors[q];
            add(id,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|CBS_HASSTRINGS|CBS_OWNERDRAWFIXED);
            auto combo=get(id);
            SendMessageW(combo,CB_SETITEMHEIGHT,0,px(34));
            SendMessageW(combo,CB_SETITEMHEIGHT,WPARAM(-1),px(36));
            if(!SetWindowSubclass(combo,controlProc,1,reinterpret_cast<DWORD_PTR>(this)))
                throw runtime_error("Unable to theme selection control.");
        }
        SendMessageW(get(LineBox),CB_SETDROPPEDWIDTH,px(510),0);
        SendMessageW(get(WordBox),CB_SETDROPPEDWIDTH,px(210),0);
        for(size_t k=0;k<_countof(themes);++k) item(ThemeBox,themes[k].name);

        int numericInputs[]={Seconds,VoiceA,VoiceB,VoiceC,Speed,Volume};
        for(size_t q=0;q<_countof(numericInputs);++q) {int id=numericInputs[q];
            add(id,L"EDIT",L"",ES_NUMBER|ES_CENTER|ES_AUTOHSCROLL);
            SendMessageW(get(id),EM_SETLIMITTEXT,4,0);
        }
        add(HideBots,L"BUTTON",L"Listen only \u00b7 hide bot script",BS_AUTOCHECKBOX);
        add(HideMine,L"BUTTON",L"Hide my script",BS_AUTOCHECKBOX);
        int toggles[]={HideBots,HideMine};
        for(size_t q=0;q<_countof(toggles);++q) {int id=toggles[q];
            if(!SetWindowSubclass(get(id),controlProc,1,reinterpret_cast<DWORD_PTR>(this)))
                throw runtime_error("Unable to theme checkbox.");
        }
        button(Prev,L"\u2039"); button(Next,L"\u203a");
        button(Example,L"Hear example"); button(Replay,L"My voice"); button(WordPlay,L"Play word");
        button(OpenWave,L"Open WAV\u2026");
        button(MainAction,L"Record"); button(Pause,L"Pause"); button(Skip,L"Skip turn"); button(End,L"End");
        add(Results,L"RICHEDIT50W",L"",ES_MULTILINE|ES_READONLY|WS_VSCROLL|ES_AUTOVSCROLL|ES_NOHIDESEL);
        SendMessageW(get(ThemeBox),CB_SETCURSEL,bounded(pref(L"Theme",0),0,int(_countof(themes))-1),0);
        SendMessageW(get(Results),EM_EXLIMITTEXT,0,1000000);
        int i=0;
        for(size_t k=0;k<units.size();++k) item(UnitBox,num(++i)+L"   "+wide(units[k].title));
        const wchar_t* roles[]={L"A   \u00b7   Anna",L"B   \u00b7   Ben",L"C   \u00b7   Clara"};
        for(size_t q=0;q<_countof(roles);++q) {const wchar_t* s=roles[q]; item(Role,s); }
        const wchar_t* evaluations[]={L"Word match",L"Basic pronunciation",L"Advanced pronunciation"};
        for(size_t q=0;q<_countof(evaluations);++q) {const wchar_t* s=evaluations[q]; item(Evaluation,s); }
        const wchar_t* timers[]={L"Auto",L"Fixed",L"No limit"};
        for(size_t q=0;q<_countof(timers);++q) {const wchar_t* s=timers[q]; item(Timer,s); }
        settings(false);
        applyTheme();
        populateLines();
        reset();
        SetTimer(window,1,50,nullptr);
    }
    void place(int id,int x,int y,int w,int h) {
        MoveWindow(get(id),px(x),px(y),px(w),px(h),TRUE);
    }
    #include "../classroom/room.h"
    #include "modern.h"
    void show(int id,bool visible) {ShowWindow(get(id),visible?SW_SHOW:SW_HIDE);}
    void enable(int id,bool yes) {EnableWindow(get(id),yes);}
    void caption(int id,const wchar_t* s) {
        wchar_t old[96] = {}; GetWindowTextW(get(id),old,96);
        if(wcscmp(old,s)) { SetWindowTextW(get(id),s); InvalidateRect(get(id),nullptr,TRUE); }
    }
    void sync() {
        bool busy=job!=Task::None, idle=!busy&&!running;
        updatePage(idle);
        enable(Prev,idle && turn>0); enable(Next,idle && turn+1<int(unit().lines.size()));
        enable(Replay,idle&&!take.empty());
        enable(WordBox,idle&&!last.words.empty()); enable(WordPlay,idle&&!last.words.empty());
        enable(Pause,running && !control.cancel); enable(Skip,running && !control.cancel); enable(End,running);
        caption(Pause,paused?L"Resume":L"Pause");
        bool listening=job==Task::Record && control.phase==Phase::Listening && !control.submit;
        caption(MainAction,listening?L"Submit reply":busy?(study?L"Stop":L"Working\u2026"):
            running?(paused?L"Retry turn":L"Next turn\u2026"):study?(take.empty()?L"Record my voice":L"Record again"):
            finished?L"Practice again":L"Start conversation");
        enable(MainAction,!control.cancel && (listening || (busy && study) || (!busy && (!running||paused))));
        InvalidateRect(window,nullptr,FALSE);
    }
    void clearText() { runs.clear(); SetWindowTextW(get(Results),L""); }
    void append(wstring text,COLORREF color=CLR_INVALID,int size=11,bool strong=false,bool right=false) {
        auto box=get(Results);
        CHARRANGE end = {-1,-1};
        SendMessageW(box,EM_EXSETSEL,0,reinterpret_cast<LPARAM>(&end));
        SendMessageW(box,EM_EXGETSEL,0,reinterpret_cast<LPARAM>(&end));
        PARAFORMAT2 para = {}; para.cbSize=sizeof para;
        para.dwMask=PFM_ALIGNMENT|PFM_SPACEAFTER;
        para.wAlignment=right?PFA_RIGHT:PFA_LEFT; para.dySpaceAfter=80;
        SendMessageW(box,EM_SETPARAFORMAT,0,reinterpret_cast<LPARAM>(&para));
        CHARFORMAT2W fmt = {}; fmt.cbSize=sizeof fmt;
        fmt.dwMask=CFM_COLOR|CFM_SIZE|CFM_BOLD|CFM_FACE;
        if(color==CLR_INVALID) color=ink;
        TextRun run = {end.cpMin,
                        color==accent?&Palette::accent:color==muted?&Palette::muted:
                        color==amber?&Palette::amber:&Palette::ink};
        runs.push_back(run);
        fmt.crTextColor=color; fmt.yHeight=size*20; fmt.dwEffects=strong?CFE_BOLD:0;
        lstrcpynW(fmt.szFaceName,L"Segoe UI",LF_FACESIZE);
        SendMessageW(box,EM_SETCHARFORMAT,SCF_SELECTION,reinterpret_cast<LPARAM>(&fmt));
        text+=L"\r";
        SendMessageW(box,EM_REPLACESEL,0,reinterpret_cast<LPARAM>(text.c_str()));
        SendMessageW(box,EM_SCROLLCARET,0,0);
    }
    void reset() {
        running=false; paused=false; finished=false; advanceAt=0; turn=study?max(0,selected(LineBox)):0;
        mark=-1; take.clear(); last=Report(); reviews.clear(); scores.clear(); std::fill(bars.begin(),bars.end(),0);
        SendMessageW(get(WordBox),CB_RESETCONTENT,0,0);
        clearText();
        if(study) {
            status=L"Record up to 15 seconds. Your audio stays on this computer.";
        } else {
            personal=pref(bestKey(),-1);
            status=personal<0?L"Ready to start.":L"Personal best   "+num(personal)+L" / 10";
        }
        layout(); sync();
        InvalidateRect(get(Study),nullptr,TRUE);
        InvalidateRect(get(Talk),nullptr,TRUE);
    }
    wstring reportText(const Report& r) {
        wostringstream text;
        for(size_t j=0;j<r.words.size();++j) {
            const Word& word=r.words[j];
            text<<wide(word.text)<<L"  "<<word.score()<<L"    ";
            for(size_t k=0;k<word.phones.size();++k) {
                const Phone& p=word.phones[k];
                text<<L"/"<<wide(p.ipa)<<L"/ "<<p.score();
                if(p.score()<60) {
                    if(p.rival.empty()) text<<L" (possibly merged)";
                    else text<<L" (compare /"<<wide(p.rival)<<L"/)";
                }
                text<<L"  ";
            }
            text<<L"\r";
        }
        return text.str();
    }
    void studyResult(Outcome& out) {
        take=std::move(out.audio); last=std::move(out.report);
        clearText(); SendMessageW(get(WordBox),CB_RESETCONTENT,0,0);
        if(!english()) {
            append((language()==Language::Russian?L"Word match     ":L"Character match     ")+num(rounded(last.match))+L"%",accent,15,true);
            append(last.heard.empty()?L"No speech recognized":L"Heard: "+wide(last.heard),ink,13);
            status=L"Transcript comparison only. Replay your recording to check pronunciation.";
            return;
        }
        append(L"Pronunciation     "+num(int(last.score))+L" / 100",accent,15,true);
        append(L"Select a word above to replay your attempt. Scores below 60 are cues for review.",muted,10);
        int i=0;
        for(size_t j=0;j<last.words.size();++j) {
            const Word& w=last.words[j];
            item(WordBox,num(++i)+L"  "+wide(w.text));
            wostringstream heading;
            heading<<wide(w.text)<<L"      "<<w.score()<<L" / 100       "<<fixed<<setprecision(2)
                   <<w.phones.front().startMs/1000.<<L" \u2013 "<<w.phones.back().endMs/1000.<<L" s";
            append(heading.str(),accent,12,true);
            wstring details;
            for(size_t k=0;k<w.phones.size();++k) details+=L"/"+wide(w.phones[k].ipa)+L"/  "+num(w.phones[k].score())+L"      ";
            append(details);
            for(size_t k=0;k<w.phones.size();++k) {
                const Phone& p=w.phones[k];
                if(p.score()<60)
                append(L"Review /"+wide(p.ipa)+L"/   \u00b7   "+(p.rival.empty()?L"Possibly missing or merged":L"Compare with /"+wide(p.rival)+L"/"),amber,10,true);
            }
        }
        SendMessageW(get(WordBox),CB_SETCURSEL,0,0);
        SendMessageW(get(Results),EM_SETSEL,0,0);
        SendMessageW(get(Results),WM_VSCROLL,SB_TOP,0);
        status=L"Practice estimate. Accent, noise and alignment can affect the scores.";
    }
    void importWave(const wstring& path) {
        try {
            auto audio=loadWave(path);
            clearText(); take.clear(); last=Report();
            SendMessageW(get(WordBox),CB_RESETCONTENT,0,0);
            begin(Task::Record,std::move(audio));
        } catch(const exception& e) {status=wide(e.what());sync();}
    }
    void begin(Task::Value task,Audio clip=Audio()) {
        if(job!=Task::None) return;
        if(!running) {
            checkLicense();
            if(picking || !entitlement.permits(language())) {sync();return;}
        }
        control.reset(); std::fill(bars.begin(),bars.end(),0); advanceAt=0;
        auto target=line().text;
        int role=line().role;
        bool single=study;
        Language::Value lang=language();
        Mode::Value evaluation=mode();
        int speaker=number(VoiceA+role,0,903);
        float speed=number(Speed,50,150)/100.f;
        int volume=task==Task::Playback?100:number(Volume,0,100);
        int limit=study?15:selected(Timer)==0?autoSeconds(target):selected(Timer)==1?number(Seconds,1,3600):0;
        status=task==Task::Record?L"Opening microphone\u2026":L"Preparing audio\u2026";
        work.start([this,task,target,clip,single,lang,evaluation,speaker,speed,volume,limit]() mutable -> Outcome {
            Outcome out;
            if(task==Task::Record) {
                if(!clip.empty()) {
                    control.phase=Phase::Scoring;
                    out.audio=std::move(clip);
                } else out.audio=Microphone().capture(control,limit,single||evaluation==Mode::Advanced);
                if(!control.cancel && (!out.audio.empty()||single))
                    out.report=speech->evaluate(target,out.audio,evaluation,single,lang);
            } else {
                if(task!=Task::Playback) clip=speech->speak(target,speaker,speed,lang);
                if(!control.cancel) play(clip,volume,control);
            }
            return out;
        });
        job=task;
        sync();
    }
    void beginTurn() {
        paused=false;
        begin(mine()?Task::Record:Task::Bot);
    }
    void complete(const Report& report,bool skipped=false) {
        bool me=mine();
        append(num(turn+1)+L"    "+wide(names[line().role])+(me?L"   \u00b7   You":L""),me?accent:muted,11,true,me);
        if(!hidden()) append(wide(line().text),ink,12,false,me);
        else append(L"\u2582 \u2585 \u2583 \u2586 \u2582 \u2587 \u2584 \u2582 \u2585 \u2583 \u2586",accent,10,false,me);
        if(skipped) append(L"Skipped",muted,10,false,me);
        if(me) {
            scores.push_back(skipped?0:report.score);
            if(!skipped) {
                append(report.heard.empty()?L"No words recognized":L"Heard   \u00b7   "+wide(report.heard),ink,11,false,true);
                wstring stats=num(int(rounded(report.match)))+(language()==Language::Mandarin?L"% character match":L"% word match");
                if(mode()==Mode::Advanced) stats=L"GOP   "+num(int(report.score))+L" / 100     \u00b7     "+stats;
                if(mode()==Mode::Basic) stats=num(report.similarity)+L"% sound similarity     \u00b7     "+stats;
                append(stats,accent,10,true,true);
                if(!report.words.empty()) {
                    auto detail=reportText(report);
                    if(checked(HideMine)) reviews.push_back(make_pair(turn,detail));
                    else append(detail,muted,10,false,true);
                }
            }
        }
        if(turn+1==int(unit().lines.size())) {
            running=false; finished=true; paused=false; advanceAt=0;
            mark=int(rounded(accumulate(scores.begin(),scores.end(),0.)/(10.*scores.size())));
            personal=max(mark,pref(bestKey(),0)); save(bestKey(),personal); scoredAt=GetTickCount64();
            for(size_t j=0;j<reviews.size();++j) {
                const auto& review=reviews[j];
                append(num(review.first+1)+L"   "+wide(unit().lines[review.first].text),accent,11,true);
                append(review.second,muted,10);
            }
            append(L"Complete    \u00b7    "+num(mark)+L" / 10    \u00b7    "+wide(feedback(mark)),accent,15,true);
            status=L"Scroll up to review your turns. Skipped and silent replies count as zero.";
        } else {
            ++turn;
            paused=false; advanceAt=GetTickCount64()+(me?1200:500);
            status=mine()?L"Your turn is next. Wait for the microphone.":L"Next   \u00b7   "+wide(names[line().role]);
        }
        sync();
    }
    struct After {enum Value { None, Stop, Hold, Pass, Quit };};
    After::Value after;
    void interrupt(After::Value what) {
        advanceAt=0;
        if(job!=Task::None) {
            after=what; control.cancel=true;
            status=L"Stopping\u2026"; sync(); return;
        }
        after=After::None; control.reset();
        if(what==After::Quit) { DestroyWindow(window); return; }
        if(what==After::Pass) { complete(Report(),true); return; }
        if(what==After::Hold) { paused=true; status=L"Paused. Resume to restart this line."; }
        if(what==After::Stop) {
            if(running) {reset();return;}
            status=L"Stopped.";
        }
        sync();
    }
    void tick() {
        roomMonitor();
        if(room.inside()) roomClock();
        if(room.work.valid()) {roomTick();return;}
        if(!running && job==Task::None && GetTickCount64()>=nextCheck) {
            checkLicense();
            sync();
        }
        if(job==Task::None) {
            if(advanceAt && GetTickCount64()>=advanceAt) beginTurn();
            if(finished && GetTickCount64()-scoredAt<1100) InvalidateRect(window,nullptr,FALSE);
            return;
        }
        if(!work.ready()) {
            if(control.cancel) return;
            auto p=control.phase.load();
            if(p==Phase::Listening) {
                int left=control.seconds.load();
                status=control.submit?L"Submitting\u2026":L"\u25cf  Listening    \u00b7    "+(left?num(left)+L" s remaining":L"Submit when ready");
            }
            if(p==Phase::Scoring) status=L"Evaluating your reply on this computer\u2026";
            if(p==Phase::Playing) status=job==Task::Bot?wide(names[line().role])+L" is speaking\u2026":L"Playing audio\u2026";
            if(control.audioActive()) {
                rotate(bars.begin(),bars.begin()+1,bars.end());
                bars.back()=control.level.load();
            }
            if(p==Phase::Finished) status=L"Playback finished.";
            bool canSubmit=job==Task::Record && p==Phase::Listening && !control.submit;
            caption(MainAction,canSubmit?L"Submit reply":study?L"Stop":L"Working\u2026");
            enable(MainAction,canSubmit||study);
            InvalidateRect(window,nullptr,FALSE);
            return;
        }
        Task::Value done=job; job=Task::None;
        if(after!=After::None) {
            try {work.get();} catch(...) {}
            interrupt(after); return;
        }
        try {
            auto out=work.get();
            if(running) complete(out.report,done==Task::Record && out.audio.empty());
            else if(done==Task::Record) studyResult(out);
            else status=L"Ready to practice.";
        } catch(const exception& e) {
            paused=running;
            status=wide(e.what());
        }
        sync();
    }
    void command(int id,int event) {
        if(picking) {
            if(event!=BN_CLICKED) return;
            if(!onLicense) {
                if(id>=PickEnglish && id<=PickChinese) chooseLanguage(id-PickEnglish);
                else if(id==PickLicense) {
                    refreshLicense();
                    licenseMessage=licenseError; onLicense=true; sync(); SetFocus(get(Activate));
                }
                return;
            }
            if(id==ContinuePractice) {refreshLicense();pickerMessage.clear();openPicker();return;}
            if(id!=Activate && id!=CopyId && id!=ModelRequest) return;
        }
        if(event==EN_SETFOCUS || event==EN_KILLFOCUS) {
            InvalidateRect(window,NULL,FALSE);return;
        }
        if(id==RoomList && (event==CBN_SELCHANGE||event==CBN_CLOSEUP)) {
            InvalidateRect(get(RoomList),NULL,FALSE);InvalidateRect(window,NULL,FALSE);return;
        }
        if(room.work.valid()) {if(event==BN_CLICKED && id==RoomAction)roomCommand(id);return;}
        if(event==BN_CLICKED && !running && job==Task::None) {
            if(id==LanguageBox && editing) {settings(true);refreshLicense();pickerMessage.clear();openPicker();return;}
            if(id==Devices && editing) {checkDevices(window,false);return;}
            if(id==TestRoom && entitlement.permits(0)) {
                if(editing)settings(true);
                editing=false;onLicense=false;room.visible=true;sync();
                if(!room.signedIn())SetFocus(get(StudentName));
                return;
            }
            if(room.visible && id>=RoomAction && id<=RoomPassword && !onLicense) {
                checkLicense();
                if(entitlement.permits(0)) roomCommand(id);else sync();
                return;
            }
            if(room.visible) {room.visible=false;SetWindowTextW(get(StudentPass),L"");}
            if(id==LicensePage) {
                if(editing) settings(true);
                editing=false; onLicense=true; licenseMessage.clear(); sync();return;
            }
            if(onLicense) {
                if(id==ModelRequest) {exportRequest();return;}
                if(id==Activate) {importLicense();return;}
                if(id==CopyId) {
                    SetFocus(get(InstallId));
                    SendMessageW(get(InstallId),EM_SETSEL,0,-1);
                    SendMessageW(get(InstallId),WM_COPY,0,0);
                    return;
                }
                if(!entitlement.allowed()) return;
                onLicense=false;
                if(id==ContinuePractice) {sync();return;}
            }
        }
        if(onLicense||!entitlement.allowed()) return;
        if(event==CBN_CLOSEUP && (id==WordBox||id==Evaluation||id==Timer||id==ThemeBox||id==LineBox))
            InvalidateRect(get(id),nullptr,FALSE);
        if(event==CBN_SELCHANGE && job==Task::None && !running) {
            if(id==ThemeBox) {applyTheme();save(L"Theme",selected(ThemeBox));return;}
            if(id==WordBox) return;
            if(editing) {sync();return;}
            if(id==UnitBox) populateLines();
            reset(); return;
        }
        if(event!=BN_CLICKED || after!=After::None) return;
        if(id==End) {interrupt(After::Stop);return;}
        if(id==Pause) {if(paused) beginTurn(); else interrupt(After::Hold);return;}
        if(id==Skip) {interrupt(After::Pass);return;}
        if(job!=Task::None) {
            if(id==MainAction) {
                if(job==Task::Record && control.phase==Phase::Listening && !control.submit) control.submit=true;
                else if(study) interrupt(After::Stop);
            }
            return;
        }
        if(id==MainAction) {
            checkLicense(); if(picking || !entitlement.permits(language())) {sync();return;}
            settings(true);
            if(study) {
                take.clear(); last=Report(); clearText();
                SendMessageW(get(WordBox),CB_RESETCONTENT,0,0);
                begin(Task::Record);
            } else {
                if(!running) {
                    reset(); clearText(); running=true;
                }
                beginTurn();
            }
            return;
        }
        if(running) return;
        if(id==Options || id==Done) {
            if(editing) settings(true);
            editing=!editing; sync(); SetFocus(get(editing?ThemeBox:Options)); return;
        }

        if(id>=Anna && id<=Clara) {
            SendMessageW(get(Role),CB_SETCURSEL,id-Anna,0); reset(); return;
        }
        if(id>=FirstUnit && id<FirstUnit+int(units.size())) {
            if(editing) settings(true);
            editing=false;
            SendMessageW(get(UnitBox),CB_SETCURSEL,id-FirstUnit,0);
            populateLines(); reset(); return;
        }
        if(id==Study || id==Talk) {if(editing) settings(true);editing=false;}
        if(id==Study || id==Talk) {study=id==Study;reset();}
        if(id==Prev || id==Next) {
            SendMessageW(get(LineBox),CB_SETCURSEL,turn+(id==Next?1:-1),0);reset();
        }
        if(id==OpenWave) {
            wchar_t path[32768] = {};
            OPENFILENAMEW dialog = {};
            dialog.lStructSize=sizeof dialog; dialog.hwndOwner=window;
            dialog.lpstrFilter=L"PCM recording (*.wav)\0*.wav\0";
            dialog.lpstrFile=path; dialog.nMaxFile=32768;
            dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
            if(GetOpenFileNameW(&dialog)) importWave(path);
        }
        if(id==Example) {settings(true); begin(Task::Sample);}
        if(id==Replay) begin(Task::Playback,take);
        if(id==WordPlay && selected(WordBox)>=0) {
            auto& w=last.words.at(selected(WordBox));
            int a=max(0,w.phones.front().startMs-70)*16;
            int b=min(int(take.size()),(w.phones.back().endMs+70)*16);
            if(b>a) begin(Task::Playback,Audio(take.begin()+a,take.begin()+b));
        }
    }
    ~App() {
        control.cancel=true;
        room.work.wait();
        if(work.valid()) work.wait();
        HFONT fonts[]={normal,bold,large,title,small,brand};
        for(size_t q=0;q<_countof(fonts);++q) {HFONT h=fonts[q]; DeleteObject(h); }
        DeleteObject(pale); DeleteObject(surfaceBrush); DeleteObject(editBrush);
    }
};
LRESULT CALLBACK procedure(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
    auto app=reinterpret_cast<App*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
    try {
        if(msg==WM_CREATE) {
            app=static_cast<App*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(app));
            app->create(hwnd); return 0;
        }
        if(!app) return DefWindowProcW(hwnd,msg,wp,lp);
        switch(msg) {
        case WM_GETMINMAXINFO: {
            auto mm=reinterpret_cast<MINMAXINFO*>(lp);
            mm->ptMinTrackSize.x=app->px(922); mm->ptMinTrackSize.y=app->px(712); return 0;
        }
        case WM_SIZE: if(wp!=SIZE_MINIMIZED) app->layout(); return 0;
        case WM_TIMER: app->hover(); app->tick(); return 0;
        case WM_COMMAND: app->command(LOWORD(wp),HIWORD(wp)); return 0;
        case WM_MEASUREITEM: {
            auto d=reinterpret_cast<MEASUREITEMSTRUCT*>(lp);
            if(d->CtlType==ODT_COMBOBOX) {d->itemHeight=app->px(34);return TRUE;}
            break;
        }
        case WM_DRAWITEM: {
            auto& d=*reinterpret_cast<DRAWITEMSTRUCT*>(lp);
            if(d.CtlType==ODT_COMBOBOX) app->drawOption(d);
            else app->drawButton(d);
            return TRUE;
        }
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: app->paint(); return 0;
        case WM_CTLCOLORLISTBOX:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORBTN:
        case WM_CTLCOLORSTATIC:
            SetTextColor(reinterpret_cast<HDC>(wp),IsWindowEnabled(reinterpret_cast<HWND>(lp))?app->ink:app->muted);
            SetBkColor(reinterpret_cast<HDC>(wp),app->surface);
            if(msg==WM_CTLCOLOREDIT || (msg==WM_CTLCOLORSTATIC &&
                    (GetDlgCtrlID(reinterpret_cast<HWND>(lp))==InstallId ||
                     GetDlgCtrlID(reinterpret_cast<HWND>(lp))==Seconds))) {
                SetBkColor(reinterpret_cast<HDC>(wp),app->editColor);
                return reinterpret_cast<LRESULT>(app->editBrush);
            }
            return reinterpret_cast<LRESULT>(app->surfaceBrush);
        case WM_CLOSE:
            if(app->testActive()) app->incident("client_exit");
            app->control.cancel=true; app->settings(true); app->interrupt(App::After::Quit); return 0;
        case WM_DESTROY: KillTimer(hwnd,1); PostQuitMessage(0); return 0;
        }
    } catch(const exception& e) {
        if(app && app->testActive()) app->incident("request_error");
        MessageBoxW(hwnd,wide(e.what()).c_str(),L"English practice",MB_ICONERROR);
        if(msg==WM_CREATE) return -1;
        app->interrupt(App::After::Stop); return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}

void locateAssets() {
    wchar_t file[32768];
    if(!GetModuleFileNameW(nullptr,file,32768)) throw runtime_error("Cannot locate EnglishPractice.exe.");
    wstring root(file);
    for(int i=0;i<8;i++) {
        size_t cut=root.find_last_of(L"\\/");
        if(cut==wstring::npos) break;
        root.resize(cut);
        if(GetFileAttributesW((root+L"\\app\\src\\main\\assets\\family.txt").c_str())!=INVALID_FILE_ATTRIBUTES
           && SetCurrentDirectoryW(root.c_str())) return;
    }
    throw runtime_error("Keep EnglishPractice.exe in the stt-dev tree with app/src/main/assets.");
}
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show) {
    try {
        Gdiplus::GdiplusStartupInput inputGraphics;
        ULONG_PTR token=0;
        if(Gdiplus::GdiplusStartup(&token,&inputGraphics,nullptr)!=Gdiplus::Ok)
            throw runtime_error("Unable to start Windows graphics.");
        struct GraphicsLifetime {
            ULONG_PTR id;
            ~GraphicsLifetime(){Gdiplus::GdiplusShutdown(id);}
        } graphics = {token};
        int argc=0;
        auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);
        wstring input;
        if(argv && argc==2) {
            wchar_t path[32768];
            DWORD length=GetFullPathNameW(argv[1],_countof(path),path,NULL);
            if(length && length<_countof(path)) input=path;
        }
        if(argv) LocalFree(argv);
        locateAssets();
        if(!LoadLibraryExW(L"Msftedit.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32))
            throw runtime_error("Windows Rich Edit is unavailable.");
        WNDCLASSW cls = {};
        cls.lpfnWndProc=procedure; cls.hInstance=instance; cls.lpszClassName=L"VoiceNotes.EnglishPractice";
        cls.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        cls.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(IDI_ENGLISH));
        if(!RegisterClassW(&cls)) throw runtime_error("Window setup failed.");
        App app;
        HDC screen=GetDC(nullptr); app.dpi=GetDeviceCaps(screen,LOGPIXELSY); ReleaseDC(nullptr,screen);
        RECT work = {}; SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
        wchar_t name[100] = {};
        LoadStringW(instance,IDS_WINDOW_TITLE,name,100);
        auto h=CreateWindowExW(WS_EX_CONTROLPARENT,cls.lpszClassName,name,
            WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,
            min(app.px(1120),int(work.right-work.left)),min(app.px(810),int(work.bottom-work.top)),
            nullptr,nullptr,instance,&app);
        if(!h) return 1;
        auto icon=LoadImageW(instance,MAKEINTRESOURCEW(IDI_ENGLISH),IMAGE_ICON,
            GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED);
        SendMessageW(h,WM_SETICON,ICON_SMALL,reinterpret_cast<LPARAM>(icon));
        ShowWindow(h,show); UpdateWindow(h);
        app.pendingWave=input; app.openPicker();
        MSG msg = {};
        while(GetMessageW(&msg,nullptr,0,0)>0) {
            if(msg.message==WM_KEYDOWN && msg.wParam==VK_ESCAPE && (app.running||app.job!=Task::None)) {
                app.interrupt(app.running?App::After::Hold:App::After::Stop);
            } else if(!IsDialogMessageW(h,&msg)) {
                TranslateMessage(&msg); DispatchMessageW(&msg);
            }
        }
        return int(msg.wParam);
    } catch(const exception& e) {
        MessageBoxW(nullptr,wide(e.what()).c_str(),L"English practice",MB_ICONERROR);
        return 1;
    }
}
