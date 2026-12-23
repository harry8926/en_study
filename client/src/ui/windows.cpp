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
    TestRoom,ServerUrl,StudentName,StudentPass,RoomList,RoomAction,RoomBack,RoomLibrary,RoomRefresh,RoomPassword,PickEnglish,PickRussian,PickChinese,PickLicense,SentenceList,ReviewSwitch,Home,StudyBack,HideStudy,ScoreDetails,DefaultRole,UseMyVoices,IpaSource,CustomSentence,CustomText,StudyProgress,StudyDelay,StudyGoal,AudioSource,PickMP3,ModelA,ModelB,ModelC,PersonScore,RoomDetails,RoomPrevious,RoomNext,RoomReport,CueBack,CueNext,ReviewChat,ReviewScores,CheckMic,FirstGrade=300,FirstCard=400,FirstUnit=500
};
struct Task {enum Value { None, Sample, Playback, Record, Bot, Probe };};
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
        grade(0),catalog(true),review(false),silent(false),detailRun(0),summaryStart(0),study(true),running(false),paused(false),finished(false),showingScore(false),turnStage(Waiting),turn(0),mark(-1),personal(-1),
        advanceAt(0),scoredAt(0),studyNextAt(0),job(Task::None),smallFont(NULL),brand(NULL),editing(false),hot(NULL),
        after(After::None) {std::fill(bars.begin(),bars.end(),0);}
    struct VoiceGrid {
        IStream* stream;
        Gdiplus::Bitmap* bitmap;
        VoiceGrid():stream(NULL),bitmap(NULL) {
            HMODULE module=GetModuleHandleW(NULL);
            HRSRC res=FindResourceW(module,MAKEINTRESOURCEW(IDR_SPEAKERS),RT_RCDATA);
            if(!res) return;
            HGLOBAL data=LoadResource(module,res);
            DWORD bytes=SizeofResource(module,res);
            if(!data || !bytes || FAILED(CreateStreamOnHGlobal(NULL,TRUE,&stream))) return;
            LARGE_INTEGER zero={};
            ULONG count=0;
            if(FAILED(stream->Write(LockResource(data),bytes,&count)) || count!=bytes ||
               FAILED(stream->Seek(zero,STREAM_SEEK_SET,NULL))) return;
            bitmap=Gdiplus::Bitmap::FromStream(stream);
        }
        ~VoiceGrid() { delete bitmap; if(stream) stream->Release(); }
    } voiceGrid;

    void drawVoice(HDC dc,int id,int x,int y,int size) {
        if(id==EnglishVoice::Lessac || id==EnglishVoice::Ryan) {
            drawSpeaker(dc,id==EnglishVoice::Lessac?0:1,x,y,size);
            return;
        }
        if(id<0 || id>=904 || !voiceGrid.bitmap) return;
        Gdiplus::Graphics g(dc);
        g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
        g.DrawImage(voiceGrid.bitmap,Gdiplus::Rect(x,y,size,size),
            id%32*64,id/32*64,64,64,Gdiplus::UnitPixel);
    }
    void drawLineSpeaker(HDC dc,const Line& entry,int x,int y,int size) {
        if(english()) drawVoice(dc,speakerId(entry),x,y,size);
        else drawSpeaker(dc,roleOf(entry),x,y,size);
    }
    int classroomVoice(int role) const {
        return EnglishVoice::choice(selected(ModelA+role),max(0,selected(VoiceA+role)));
    }
    // Shared resource icons live for the lifetime of the executable.
    void drawSpeaker(HDC dc,int role,int x,int y,int size) {
        static const int ids[]={IDI_ANNA,IDI_BEN,IDI_CLARA};
        if(role<0 || role>=3) return;
        static HICON portraits[3]={NULL,NULL,NULL};
        if(!portraits[role]) portraits[role]=static_cast<HICON>(LoadImageW(GetModuleHandleW(NULL),
            MAKEINTRESOURCEW(ids[role]),IMAGE_ICON,96,96,LR_SHARED));
        if(portraits[role]) DrawIconEx(dc,x,y,portraits[role],size,size,0,NULL,DI_NORMAL);
    }
    licensing::License entitlement;
    bool onLicense,picking;
    Language::Value currentLanguage;
    wstring pickerMessage,licenseError,pendingWave;
    ULONGLONG nextCheck;
    wstring licenseMessage;
    HWND window;
    map<int,HWND> controls;
    HFONT normal,bold,large,title;
    map<HFONT,HFONT> hanFonts;
    wstring hanFamily;
    HBRUSH pale,surfaceBrush,editBrush;
    COLORREF editColor;
    vector<Unit> units;
    unique_ptr<Speech> speech;
    wstring ini;
    int dpi,width,height;
    int grade;
    bool catalog,review,silent;
    bool silentReview() const {return study && !catalog && review && silent;}
    size_t detailRun;
    int summaryStart;
    bool study,running,paused,finished;
    bool showingScore;
    static const int UnitSlots=6;
    enum TurnStage { Waiting, Announced, Revealed } turnStage;
    int turn,mark,personal;
    ULONGLONG advanceAt,scoredAt,studyNextAt;
    vector<double> scores,textScores,soundScores;
    struct Attempt {
        int index;
        bool skipped;
        Report report;
        Audio audio;
    };
    vector<Attempt> reviews;
    wstring status;
    Task::Value job;
    Control control;
    Worker<Outcome> work;
    // The speech worker publishes this once before synthesizing reference audio.
    SharedValue scoreReady;
    Outcome preview;
    void publishScore(const Report& result) {
        preview.report=result;
        scoreReady=true;
    }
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
    Unit personalUnit;
    wstring ipaGuide;
    vector<wstring> passageGuides;
    void cueLine(int index) {
        turn=bounded(index,0,lineCount()-1);
        if(turn<int(passageGuides.size())) ipaGuide=passageGuides[turn];
        HWND list=get(SentenceList);
        RECT row={},viewport={};
        GetClientRect(list,&viewport);
        SendMessageW(list,LB_GETITEMRECT,turn+1,reinterpret_cast<LPARAM>(&row));
        if(row.top<0 || row.bottom>viewport.bottom)
            SendMessageW(list,LB_SETTOPINDEX,turn+1,0);
        InvalidateRect(list,NULL,FALSE);
        InvalidateRect(window,NULL,FALSE);
    }
    bool customStudy() const {return study && !catalog && grade==0;}
    const Unit& unit() const {return customStudy()?personalUnit:units.at(selected(UnitBox));}
    struct SentenceDialog {
        App* app;
        wstring text;
        bool invalid;
    };
    void initSentence(HWND dialog,const wstring& text) {
        SetWindowTextW(dialog,L"My sentence");
        RECT parent;
        GetWindowRect(window,&parent);
        int w=px(536),h=px(348);
        SetWindowPos(dialog,NULL,(parent.left+parent.right-w)/2,(parent.top+parent.bottom-h)/2,
                     w,h,SWP_NOZORDER|SWP_NOACTIVATE);
        HRGN shape=CreateRoundRectRgn(0,0,w+1,h+1,px(32),px(32));
        if(shape && !SetWindowRgn(dialog,shape,FALSE)) DeleteObject(shape);
        HWND input=GetDlgItem(dialog,IDC_SENTENCE_TEXT);
        MoveWindow(input,px(42),px(129),px(452),px(98),FALSE);
        MoveWindow(GetDlgItem(dialog,IDCANCEL),px(234),px(280),px(118),px(44),FALSE);
        MoveWindow(GetDlgItem(dialog,IDOK),px(364),px(280),px(144),px(44),FALSE);
        HFONT face=language()==Language::Mandarin && hanFonts.count(brand)?hanFonts.at(brand):brand;
        SendMessageW(input,WM_SETFONT,reinterpret_cast<WPARAM>(face),FALSE);
        SendMessageW(input,EM_SETLIMITTEXT,500,0);
        SetWindowTextW(input,text.c_str());
        SetFocus(input);
        SendMessageW(input,EM_SETSEL,text.size(),text.size());
        SendMessageW(input,EM_SCROLLCARET,0,0);
    }
    void paintSentence(HWND dialog,bool invalid) {
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(dialog,&ps);
        HWND input=GetDlgItem(dialog,IDC_SENTENCE_TEXT);
        box(dc,0,0,536,348,16,outline);
        box(dc,1,1,534,346,15,paper);
        box(dc,28,24,46,46,13,primaryFill);
        glyph(dc,41,37,Study,white);
        label(dc,88,20,400,20,L"STUDY    /    "+licensing::languageNames(BYTE(1<<language())),smallFont,accent);
        label(dc,88,39,400,34,L"My sentence",large,ink);
        label(dc,28,78,480,26,L"Type or paste one sentence you can say in 15 seconds.",normal,muted);
        editFrame(dc,input,28,116,480,124,invalid);
        if(invalid) label(dc,30,244,360,24,L"Enter a sentence in the selected language.",normal,amber);
        int count=GetWindowTextLengthW(input);
        label(dc,435,244,76,24,num(count)+L" / 500",smallFont,count==500?accent:muted);
        EndPaint(dialog,&ps);
    }
    static INT_PTR CALLBACK sentenceProc(HWND dialog,UINT msg,WPARAM wp,LPARAM lp) {
        if(msg==WM_INITDIALOG) {
            SetWindowLongPtrW(dialog,DWLP_USER,lp);
            SentenceDialog* data=reinterpret_cast<SentenceDialog*>(lp);
            data->app->initSentence(dialog,data->text);
            return FALSE; // The editor already has focus and a caret.
        }
        SentenceDialog* data=reinterpret_cast<SentenceDialog*>(GetWindowLongPtrW(dialog,DWLP_USER));
        if(!data) return FALSE;
        App& app=*data->app;
        switch(msg) {
        case WM_ERASEBKGND: return TRUE;
        case WM_PAINT: app.paintSentence(dialog,data->invalid); return TRUE;
        case WM_DRAWITEM: app.drawButton(*reinterpret_cast<DRAWITEMSTRUCT*>(lp)); return TRUE;
        case WM_CTLCOLOREDIT:
            SetTextColor(reinterpret_cast<HDC>(wp),app.ink);
            SetBkColor(reinterpret_cast<HDC>(wp),app.editColor);
            return reinterpret_cast<INT_PTR>(app.editBrush);
        case WM_LBUTTONDOWN:
            if(HIWORD(lp)<app.px(76)) SendMessageW(dialog,WM_NCLBUTTONDOWN,HTCAPTION,GetMessagePos());
            return TRUE;
        case WM_CLOSE: EndDialog(dialog,IDCANCEL); return TRUE;
        case WM_COMMAND: break;
        default: return FALSE;
        }
        if(LOWORD(wp)==IDC_SENTENCE_TEXT) {
            if(HIWORD(wp)==EN_CHANGE) data->invalid=false;
            if(HIWORD(wp)==EN_CHANGE || HIWORD(wp)==EN_SETFOCUS || HIWORD(wp)==EN_KILLFOCUS) {
                RECT area={app.px(26),app.px(114),app.px(510),app.px(270)};
                InvalidateRect(dialog,&area,FALSE);
            }
            return TRUE;
        }
        if(LOWORD(wp)==IDCANCEL) {EndDialog(dialog,IDCANCEL);return TRUE;}
        if(LOWORD(wp)!=IDOK) return FALSE;
        wchar_t value[501]={};
        GetDlgItemTextW(dialog,IDC_SENTENCE_TEXT,value,501);
        bool valid=false;
        for(int i=0;value[i];++i) if(iswalnum(value[i]) || (value[i]>=0x400 && value[i]<=0x4ff) ||
            (value[i]>=0x3400 && value[i]<=0x9fff)) valid=true;
        if(!valid) {
            data->invalid=true;
            SetFocus(GetDlgItem(dialog,IDC_SENTENCE_TEXT));
            InvalidateRect(dialog,NULL,FALSE);
            return TRUE;
        }
        data->text=value;
        EndDialog(dialog,IDOK);
        return TRUE;
    }
    void practiceText(const wstring& text) {
        Line entry;
        entry.text=classroom::utf8(text);
        personalUnit.title="My sentence";
        personalUnit.lines.assign(1,entry);
        grade=0; catalog=false;
        populateLines(); reset(); SetFocus(get(Example));
    }
    void updateGuide() {
        // Speech workers and Piper share eSpeak's global voice. Compute once
        // while idle, never from WM_PAINT during playback or alignment.
        if(!study || catalog || job!=Task::None) return;
        bool ipaOnly=selected(IpaSource)==1;
        passageGuides.clear();
        const int count=lineCount();
        for(int i=0;i<count;++i) {
            const Line& entry=unit().lines[i];
            wstring guide;
            try {
                guide=wide(english()?speech->pronunciation(entry.text,ipaOnly):
                    localGuide(language(),entry.text,ipaOnly,entry.pinyin));
            } catch(const runtime_error&) { /* Keep other lines available. */ }
            if(guide.empty()) guide=L"Pronunciation unavailable for this line.";
            passageGuides.push_back(guide);
        }
        ipaGuide=passageGuides.at(turn);
        InvalidateRect(get(SentenceList),NULL,FALSE);
        if(customStudy()) {
            wstring text=checked(HideStudy)?L"Listen and repeat from memory.":wide(line().text)+L"\r\n\r\n"+ipaGuide;
            SetWindowTextW(get(CustomText),text.c_str());
        }
    }
    int lineCount() const {return study && grade?gradeLength(unit(),grade):int(unit().lines.size());}
    bool allLines() const {return study && selected(LineBox)==lineCount();}
    int studySeconds() const {return allLines()?15*lineCount():15;}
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
            vector<Unit> next=readUnits(target,projectDir()+"materials");
            if(next.size()!=(target==Language::English?5u:6u)) throw runtime_error("Incomplete lesson pack.");
            checkPack(target);
            units.swap(next);
            if(currentLanguage!=target) personalUnit.lines.clear();
            currentLanguage=target;
            loadVoices();
            SendMessageW(get(IpaSource),CB_RESETCONTENT,0,0);
            item(IpaSource,english()?L"CMUdict + fallback":target==Language::Russian?L"Stress + IPA":L"Pinyin + fallback");
            item(IpaSource,L"eSpeak NG IPA");
            SendMessageW(get(IpaSource),CB_SETCURSEL,bounded(pref(guideKey(),0),0,1),0);
        } catch(const exception& e) {
            pickerMessage=name+L" could not open. "+wide(e.what());
            sync();
            return;
        }
        int previous=selected(UnitBox);
        SendMessageW(get(UnitBox),CB_RESETCONTENT,0,0);
        for(size_t i=0;i<units.size();++i) {
            item(UnitBox,num(int(i)+1)+L"   "+wide(units[i].title));
            caption(FirstUnit+int(i),wide(units[i].title).c_str());
            caption(FirstCard+int(i),wide(units[i].title).c_str());
        }
        SendMessageW(get(UnitBox),CB_SETCURSEL,previous>=0 && previous<int(units.size())?previous:0,0);
        caption(LanguageBox,(name+L"   \u203a").c_str());
        save(L"Language",index);
        picking=false;
        onLicense=false;
        study=true;
        catalog=pendingWave.empty();
        grade=catalog?0:GradeCount;
        populateLines();
        reset();
        SetFocus(get(catalog?FirstGrade:MainAction));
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
    int defaultRole() const {return bounded(selected(DefaultRole),0,2);}
    int roleOf(const Line& entry) const {return entry.speakerRole(defaultRole());}
    bool hasRole(int role) const {
        for(size_t i=0;i<unit().lines.size();++i)
            if(roleOf(unit().lines[i])==role) return true;
        return false;
    }
    void ensureRole() {
        if(!study && !hasRole(selected(Role)))
            SendMessageW(get(Role),CB_SETCURSEL,roleOf(unit().lines.front()),0);
    }
    bool mine() const {return study || roleOf(line())==selected(Role);}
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
    static vector<wstring> readAccents() {
        HMODULE module=GetModuleHandleW(NULL);
        HRSRC res=FindResourceW(module,MAKEINTRESOURCEW(IDR_VOICE_ACCENTS),RT_RCDATA);
        HGLOBAL data=res?LoadResource(module,res):NULL;
        const char* bytes=data?static_cast<const char*>(LockResource(data)):NULL;
        vector<wstring> result;
        if(bytes) {
            istringstream input(string(bytes,SizeofResource(module,res)));
            for(string row;getline(input,row) && result.size()<1078;) {
                if(!row.empty() && row[row.size()-1]=='\r') row.resize(row.size()-1);
                result.push_back(wide(row));
            }
        }
        return result;
    }
    wstring accentLabel(int index) const {
        // English IDs 0-903, then AISHELL-3 IDs 0-173 in speakers.txt order.
        static const vector<wstring> labels=readAccents();
        if(index<0 || size_t(index)>=labels.size() || labels[index]==L"Unknown") return L"Accent unknown";
        return labels[index]+L" accent";
    }
    wstring voiceDescription(int id) const {
        static HMODULE module=GetModuleHandleW(NULL);
        static HRSRC res=FindResourceW(module,MAKEINTRESOURCEW(IDR_VOICE_PROFILES),RT_RCDATA);
        static HGLOBAL data=res?LoadResource(module,res):NULL;
        static const char* profile=data?static_cast<const char*>(LockResource(data)):NULL;
        if(!profile || id<0 || id>=904 || SizeofResource(module,res)<1808) return L"";
        char age=profile[2*id+1];
        wstring gender=profile[2*id]=='M'?L"Male":L"Female";
        return gender+L" / "+(age=='T'?L"Teen":age=='A'?L"Adult":age=='S'?L"Senior":L"Unknown");
    }
    wstring voiceKey(int id) const {
        return english()?L"Option."+num(id):L"Voice."+num(language())+L"."+num(id);
    }
    void loadVoices() {
        for(int role=0;role<3;role++) {
            int id=VoiceA+role;
            HWND box=get(id);
            SendMessageW(box,CB_RESETCONTENT,0,0);
            if(english()) continue;
            const bool ru=language()==Language::Russian;
            SendMessageW(box,CB_SETDROPPEDWIDTH,px(420),0);
            item(id,ru?L"Irina / Piper":L"Huayan / Piper");
            if(ru) {
                item(id,L"Dmitri / Multi 0");
                item(id,L"Denis / Multi 1");
                item(id,L"Ruslan / Piper");
                item(id,L"Kat 580 / Piper");
                item(id,L"Nara 426 / Piper");
                item(id,L"Sova 200 / Piper");
            } else for(int i=0;i<174;i++) item(id,L"AISHELL-3 / "+num(i));
            int choice=pref(voiceKey(id),0);
            SendMessageW(box,CB_SETCURSEL,choice>=0 && choice<=(ru?RussianVoice::Last:174)?choice:0,0);
        }
        if(!english()) return;
        // Piper's model metadata maps dataset labels to numeric speaker IDs.
        // Old installations without the optional JSON can still select every ID.
        vector<wstring> labels(904);
        ifstream file((string(assets)+"voice/en_US-libritts-high.onnx.json").c_str());
        classroom::Json metadata;
        if(file && picojson::parse(metadata,file).empty() && metadata.is<classroom::Object>()) {
            const classroom::Json& entries=metadata.get("speaker_id_map");
            if(entries.is<classroom::Object>()) {
                const classroom::Object& map=entries.get<classroom::Object>();
                for(auto it=map.begin();it!=map.end();++it) {
                    if(!it->second.is<double>()) continue;
                    double n=it->second.get<double>();
                    if(n>=0 && n<labels.size() && n==int(n)) labels[int(n)]=wide(it->first);
                }
            }
        }
        for(int role=0;role<3;++role) {
            HWND box=get(VoiceA+role);
            SendMessageW(box,CB_SETDROPPEDWIDTH,px(520),0);
            SendMessageW(box,WM_SETREDRAW,FALSE,0);
            for(size_t i=0;i<labels.size();++i) {
                wstring label=num(int(i));
                if(!labels[i].empty()) label+=L"   /   "+labels[i];
                item(VoiceA+role,label);
            }
            SendMessageW(box,CB_SETCURSEL,bounded(pref(voiceKey(VoiceA+role),role==1?66:role==2?4:0),0,903),0);
            SendMessageW(box,WM_SETREDRAW,TRUE,0);
        }
    }
    int speakerId(const Line& entry) const {
        int role=roleOf(entry);
        int configured=english()?classroomVoice(role):max(0,selected(VoiceA+role));
        return entry.speakerVoice(language(),configured,checked(UseMyVoices));
    }
    wstring guideKey() const {
        return english()?L"Option."+num(IpaSource):L"Pronunciation."+num(language());
    }
    void settings(bool write) {
        serverSetting(write);
        int preferences[]={UnitBox,Role,Evaluation,Timer,HideBots,HideMine,VoiceA,VoiceB,VoiceC,Speed,Volume,Seconds,HideStudy,DefaultRole,UseMyVoices,IpaSource,StudyProgress,StudyDelay,StudyGoal,AudioSource,ModelA,ModelB,ModelC};
        for(size_t q=0;q<_countof(preferences);++q) {int id=preferences[q];
            wstring key=id==IpaSource?guideKey():id>=VoiceA && id<=VoiceC?voiceKey(id):L"Option."+num(id);
            if(id==HideBots || id==HideMine || id==HideStudy || id==UseMyVoices) {
                if(write) save(key,checked(id));
                else SendMessageW(get(id),BM_SETCHECK,pref(key,0)?BST_CHECKED:BST_UNCHECKED,0);
            } else if((id>=ModelA && id<=ModelC) || (id>=StudyProgress && id<=AudioSource) || id==UnitBox || id==Role || id==IpaSource || id==DefaultRole || id==Evaluation || id==Timer || (id>=VoiceA && id<=VoiceC)) {
                if(write) save(key,selected(id));
                else if(id==AudioSource) SendMessageW(get(id),CB_SETCURSEL,Reference::saved(pref(key,0)),0);
                else {
                    int count=int(SendMessageW(get(id),CB_GETCOUNT,0,0));
                    SendMessageW(get(id),CB_SETCURSEL,bounded(pref(key,id==StudyGoal?7:id==StudyDelay?2:id==Evaluation?2:id==VoiceB?66:id==VoiceC?4:0),0,count-1),0);
                }
            } else {
                int lo=id==Seconds?1:id==Speed?50:0;
                int hi=id==Seconds?3600:id==Speed?150:100;
                int fallback=id==Seconds?60:100;
                int v=write?number(id,lo,hi):bounded(pref(key,fallback),lo,hi);
                SetDlgItemInt(window,id,v,FALSE);
                if(write) save(key,v);
            }
        }
    }

    bool hasHan(const wstring& text) const {
        for(size_t i=0;i<text.size();++i) if(text[i]>=0x3400 && text[i]<=0x9fff) return true;
        return false;
    }
    HFONT font(int size,int weight,const wchar_t* name=L"Segoe UI") {
        return CreateFontW(-px(size),0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,name);
    }
    void setupHanFonts() {
        const wchar_t* choices[]={L"Microsoft YaHei UI",L"Microsoft YaHei",L"SimSun",L"Noto Sans CJK SC",L"WenQuanYi Micro Hei"};
        HDC dc=GetDC(window);
        for(size_t i=0;i<_countof(choices);++i) {
            HFONT sample=font(15,400,choices[i]);
            HGDIOBJ old=SelectObject(dc,sample);
            WORD index=0;
            bool available=GetGlyphIndicesW(dc,L"\u4e2d",1,&index,GGI_MARK_NONEXISTING_GLYPHS)==1 && index!=0xffff && index!=0;
            SelectObject(dc,old);
            DeleteObject(sample);
            if(available) {hanFamily=choices[i];break;}
        }
        ReleaseDC(window,dc);
        if(hanFamily.empty()) return;
        HFONT faces[]={normal,bold,large,title,smallFont,brand};
        for(size_t i=0;i<_countof(faces);++i) {
            LOGFONTW spec={};
            GetObjectW(faces[i],sizeof spec,&spec);
            lstrcpynW(spec.lfFaceName,hanFamily.c_str(),LF_FACESIZE);
            HFONT replacement=CreateFontIndirectW(&spec);
            if(replacement) hanFonts[faces[i]]=replacement;
        }
    }
    HFONT textFont(HFONT face,const wstring& text) const {
        return hasHan(text) && hanFonts.count(face)?hanFonts.at(face):face;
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
        SendMessageW(get(SentenceList),LB_RESETCONTENT,0,0);
        const wchar_t* all=L"All sentences";
        SendMessageW(get(SentenceList),LB_ADDSTRING,0,reinterpret_cast<LPARAM>(all));
        for(int k=0;k<lineCount();++k) {
            const Line& l=unit().lines[k];
            wstring text=num(k+1)+L"   "+wide(names[roleOf(l)]);
            if(!checked(HideStudy)) text+=L"   \u00b7   "+wide(l.text);
            item(LineBox,text);
            SendMessageW(get(SentenceList),LB_ADDSTRING,0,reinterpret_cast<LPARAM>(text.c_str()));
        }
        item(LineBox,all);
        SendMessageW(get(LineBox),CB_SETCURSEL,0,0);
    }
    void checkLicense() {
        bool ok=refreshLicense();
        if(!picking && (!ok || !entitlement.permits(language()))) {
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
        smallFont=font(12,600); brand=font(17,600);
        normal=font(15,400); bold=font(15,600); large=font(23,600); title=font(27,600);
        setupHanFonts();
        units=readUnits(Language::English,projectDir()+"materials");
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
        button(RoomDetails,L"Show details");
        button(RoomPrevious,L"Previous"); button(RoomNext,L"Next");
        add(RoomReport,L"EDIT",L"",ES_MULTILINE|ES_READONLY|WS_VSCROLL|ES_AUTOVSCROLL);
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
        for(int i=0;i<UnitSlots;++i) button(FirstUnit+i,L"");
        for(int i=0;i<GradeCount;++i) button(FirstGrade+i,(L"Grade "+num(i+1)).c_str());
        for(int i=0;i<UnitSlots;++i) button(FirstCard+i,L"");
        add(SentenceList,L"LISTBOX",L"",WS_VSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|LBS_OWNERDRAWFIXED|LBS_HASSTRINGS);
        button(CustomSentence,L"My sentence");
        add(CustomText,L"EDIT",L"",ES_MULTILINE|ES_READONLY|WS_VSCROLL);
        button(CheckMic,L"Check microphone");
        button(CueBack,L"Previous line"); button(CueNext,L"Next line");
        button(ReviewSwitch,L"Sentences");
        button(PersonScore,L"Score");
        button(ScoreDetails,L"Show details");
        button(Home,L"Home"); button(StudyBack,L"Back"); button(Study,L"Study"); button(Talk,L"Conversation");
        int hiddenLists[]={UnitBox,Role};
        for(size_t q=0;q<_countof(hiddenLists);++q) {int id=hiddenLists[q]; add(id,L"COMBOBOX",L"",CBS_DROPDOWNLIST); }
        int selectors[]={LineBox,Evaluation,Timer,WordBox,ThemeBox,RoomList,VoiceA,VoiceB,VoiceC,DefaultRole,IpaSource,StudyProgress,StudyDelay,StudyGoal,AudioSource,ModelA,ModelB,ModelC};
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

        for(int i=0;i<3;++i) {
            item(DefaultRole,wide(names[i]));
            item(ModelA+i,L"LibriTTS High");
            SendMessageW(get(ModelA+i),CB_SETDROPPEDWIDTH,px(340),0);
            item(ModelA+i,L"Lessac Medium");
            item(ModelA+i,L"Ryan Medium");
        }
        item(AudioSource,L"Automatic"); item(AudioSource,L"Voice only");
        item(StudyProgress,L"Manual"); item(StudyProgress,L"Automatic"); item(StudyProgress,L"Pass score");
        for(int i=1;i<=30;++i) item(StudyDelay,num(i)+L" s");
        for(int i=1;i<=10;++i) item(StudyGoal,num(i)+L" / 10");
        item(IpaSource,L"CMUdict + fallback");
        item(IpaSource,L"eSpeak NG");
        loadVoices();
        int numericInputs[]={Seconds,Speed,Volume};
        for(size_t q=0;q<_countof(numericInputs);++q) {int id=numericInputs[q];
            add(id,L"EDIT",L"",ES_NUMBER|ES_CENTER|ES_AUTOHSCROLL);
            SendMessageW(get(id),EM_SETLIMITTEXT,4,0);
        }
        add(HideBots,L"BUTTON",L"Listen only \u00b7 hide bot script",BS_AUTOCHECKBOX);
        add(HideMine,L"BUTTON",L"Hide my script",BS_AUTOCHECKBOX);
        add(HideStudy,L"BUTTON",L"Hide script in Study",BS_AUTOCHECKBOX);
        add(UseMyVoices,L"BUTTON",L"Use my voices",BS_AUTOCHECKBOX);
        int toggles[]={HideBots,HideMine,HideStudy,UseMyVoices};
        for(size_t q=0;q<_countof(toggles);++q) {int id=toggles[q];
            if(!SetWindowSubclass(get(id),controlProc,1,reinterpret_cast<DWORD_PTR>(this)))
                throw runtime_error("Unable to theme checkbox.");
        }
        button(Prev,L"\u2039"); button(Next,L"\u203a");
        button(Example,L"Hear example"); button(Replay,L"My voice"); button(WordPlay,L"Play word");
        button(PickMP3,L"Reference MP3...");
        button(OpenWave,L"Open WAV\u2026");
        button(MainAction,L"Record"); button(Pause,L"Pause"); button(Skip,L"Skip turn"); button(End,L"End");
        for(int id=ReviewChat;id<=ReviewScores;++id) {
            add(id,L"STATIC",L"",SS_NOTIFY|WS_VSCROLL);
            if(!SetWindowSubclass(get(id),reviewProc,1,reinterpret_cast<DWORD_PTR>(this)))
                throw runtime_error("Unable to create conversation review.");
        }
        add(Results,L"RICHEDIT50W",L"",ES_MULTILINE|ES_READONLY|WS_VSCROLL|ES_AUTOVSCROLL|ES_NOHIDESEL);
        SendMessageW(get(ThemeBox),CB_SETCURSEL,bounded(pref(L"Theme",0),0,int(_countof(themes))-1),0);
        if(!SetWindowSubclass(get(Results),transcriptProc,1,reinterpret_cast<DWORD_PTR>(this)))
            throw runtime_error("Unable to initialize conversation portraits.");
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
        enable(Prev,idle && selected(LineBox)>0); enable(Next,idle && selected(LineBox)<lineCount());
        caption(Example,allLines()?L"Play all":L"Hear example");
        caption(ReviewSwitch,review?L"Sentences":L"Scores");
        enable(ReviewSwitch,idle);
        enable(CheckMic,idle);
        enable(Replay,idle&&!take.empty());
        enable(WordBox,idle&&!last.words.empty()); enable(WordPlay,idle&&!last.words.empty());
        enable(Pause,running && !control.cancel); enable(Skip,running && !control.cancel); enable(End,running);
        caption(Pause,paused?L"Resume":L"Pause");
        bool listening=job==Task::Record && control.phase==Phase::Listening && !control.submit;
        caption(MainAction,listening?L"Submit reply":busy?(study?L"Stop":L"Working\u2026"):
            running?(paused?L"Retry turn":L"Next turn\u2026"):silentReview()?L"Try again":study?(take.empty()?(allLines()?L"Record all sentences":L"Record my voice"):L"Record again"):
            finished?L"Practice again":L"Start conversation");
        enable(MainAction,!control.cancel && (listening || (busy && study) || (!busy && (!running||paused))));
        InvalidateRect(window,nullptr,FALSE);
    }
    void clearText() { detailRun=0; summaryStart=0; runs.clear(); SetWindowTextW(get(Results),L""); }
    void append(wstring text,COLORREF color=CLR_INVALID,int size=11,bool strong=false,bool right=false,int portrait=-1) {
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
                        color==amber?&Palette::amber:&Palette::ink,portrait};
        runs.push_back(run);
        fmt.crTextColor=color; fmt.yHeight=size*20; fmt.dwEffects=strong?CFE_BOLD:0;
        lstrcpynW(fmt.szFaceName,!hanFamily.empty()&&hasHan(text)?hanFamily.c_str():L"Segoe UI",LF_FACESIZE);
        SendMessageW(box,EM_SETCHARFORMAT,SCF_SELECTION,reinterpret_cast<LPARAM>(&fmt));
        text+=L"\r";
        SendMessageW(box,EM_REPLACESEL,0,reinterpret_cast<LPARAM>(text.c_str()));
        SendMessageW(box,EM_SCROLLCARET,0,0);
    }
    void cancelStudyNext() {
        if(!studyNextAt) return;
        studyNextAt=0;
        status=L"Advance cancelled. Review your scores or record again.";
        InvalidateRect(window,NULL,FALSE);
    }
    void reset() {
        studyNextAt=0;
        showingScore=false; expanded=true; skippedBots.clear();
        ensureRole();
        turnStage=Waiting;
        running=false; paused=false; finished=false; advanceAt=0; turn=study&&!allLines()?max(0,selected(LineBox)):0;
        silent=false; review=false;
        SendMessageW(get(SentenceList),LB_SETCURSEL,allLines()?0:turn+1,0);
        if(turn==0) SendMessageW(get(SentenceList),LB_SETTOPINDEX,0,0);
        mark=-1; take.clear(); last=Report(); reviews.clear(); scores.clear(); textScores.clear(); soundScores.clear(); std::fill(bars.begin(),bars.end(),0);
        SendMessageW(get(WordBox),CB_RESETCONTENT,0,0);
        clearText();
        if(study) {
            status=customStudy()?L"Listen to the example, then record up to 15 seconds.":allLines()?L"Read every sentence in order. Submit when finished (up to "+num(studySeconds())+L" seconds).":
                L"Select a sentence or All sentences. Record up to 15 seconds per line.";
        } else {
            personal=bestTenths();
            status=personal<0?L"Ready to start.":L"Personal best   "+points(personal);
        }
        updateGuide();
        layout(); sync();
        InvalidateRect(get(Study),nullptr,TRUE);
        InvalidateRect(get(Talk),nullptr,TRUE);
    }
    // Store tenths separately so existing integer personal bests still work.
    int bestTenths() const {return pref(bestKey()+L".Tenths",10*pref(bestKey(),-1));}
    wstring points(double percent) const {
        if(percent<0) return L"unavailable";
        wostringstream text;
        text<<fixed<<setprecision(1)<<rounded(percent)/10.0<<L" / 10";
        return text.str();
    }
    double average(const vector<double>& values) const {
        return values.empty()?-1:accumulate(values.begin(),values.end(),0.)/values.size();
    }
    wstring scoreSummary(double total,double match,double pronunciation,double similarity) const {
        wstring text=L"Total   "+points(total);
        text+=(language()==Language::Mandarin?L"      Characters   ":L"      Words   ")+points(match);
        text+=L"      Pronunciation   "+points(pronunciation);
        if(similarity>=0) text+=L"      Sound similarity   "+points(similarity);
        return text;
    }
    struct Mistakes {
        vector<wstring> words,phones,notes;
        bool assessed;
        Mistakes():assessed(false) {}
    };
    void collect(Mistakes& list,const Report& r,int index,bool skipped=false) const {
        wstring prefix=index<0?wstring():L"Line "+num(index+1)+L"    ";
        if(skipped) {
            list.notes.push_back(prefix+L"Skipped or silent. No recording to assess.");
            return;
        }
        for(size_t i=0;i<r.differences.size();++i) {
            const Difference& d=r.differences[i];
            wstring text=prefix+(language()==Language::Mandarin?L"Character ":L"Word ")+num(d.position)+L"    ";
            if(d.expected.empty()) text+=L"Extra  "+wide(d.heard);
            else if(d.heard.empty()) text+=L"Missing  "+wide(d.expected);
            else text+=L"Heard  "+wide(d.heard)+L"    \u2192    Expected  "+wide(d.expected);
            list.words.push_back(text);
        }
        if(!english()) return;
        for(size_t i=0;i<r.lineScores.size();++i)
            if(r.lineScores[i]<0) list.notes.push_back(L"Line "+num(int(i)+1)+L"    Could not align the recording.");
        if(r.words.empty() && r.lineScores.empty())
            list.notes.push_back(prefix+L"No sound alignment. Try a clear reading under 15 seconds.");
        if(!r.words.empty()) list.assessed=true;
        for(size_t j=0;j<r.words.size();++j) {
            const Word& word=r.words[j];
            for(size_t k=0;k<word.phones.size();++k) {
                const Phone& p=word.phones[k];
                if(p.score()>=60) continue;
                wstring text=prefix+wide(word.text)+L"    /"+wide(p.ipa)+L"/    "+num(p.score())+L"/100    ";
                text+=p.rival.empty()?wstring(L"Possibly missing or merged"):L"Compare with /"+wide(p.rival)+L"/";
                list.phones.push_back(text);
            }
        }
    }
    #include "conversation_review.h"
    void showMistakes(const Mistakes& list,bool right=false) {
        wstring counts=language()==Language::Mandarin?L"Character mistakes   ":L"Word mistakes   ";
        counts+=num(int(list.words.size()))+L"      Pronunciation flags   ";
        counts+=list.assessed?num(int(list.phones.size())):wstring(L"not assessed");
        append(counts,accent,11,true,right);
        for(size_t i=0;i<list.words.size();++i) append(list.words[i],amber,11,false,right);
        for(size_t i=0;i<list.phones.size();++i) append(list.phones[i],amber,11,false,right);
        for(size_t i=0;i<list.notes.size();++i) append(list.notes[i],muted,10,false,right);
    }
    void appendOriginal(const Line& l,bool right=false) {
        append(L"Original    "+wide(l.text),ink,12,true,right);
        appendReading(l,right);
    }
    void scrollReview(int start) {
        HWND box=get(Results);
        SendMessageW(box,EM_SETSEL,start,start);
        int target=int(SendMessageW(box,EM_LINEFROMCHAR,start,0));
        int first=int(SendMessageW(box,EM_GETFIRSTVISIBLELINE,0,0));
        SendMessageW(box,EM_LINESCROLL,0,target-first);
    }
    void appendReading(const Line& l,bool right=false) {
        if(!l.pinyin.empty()) append(wide(l.pinyin),muted,11,false,right);
    }
    void appendHeard(const Report& r,bool right=false) {
        append(r.heard.empty()?L"No words recognized":L"Recognized    "+wide(r.heard),ink,12,false,right);
        if(!r.heardPhones.empty()) append(L"Detected sounds (IPA estimate)    "+wide(r.heardPhones),muted,10,false,right);
    }
    void studyResult(Outcome& out) {
        take=std::move(out.audio); last=std::move(out.report); review=true;
        clearText(); SendMessageW(get(WordBox),CB_RESETCONTENT,0,0);
        append(scoreSummary(last.score,last.match,last.pronunciation,last.similarity),accent,12,true);
        if(allLines()) {
            Mistakes issues;
            collect(issues,last,-1);
            if(english() && last.pronunciation<0)
                append(L"Total uses word match. Pronunciation could not be aligned.",amber,10);
            showMistakes(issues);
        }
        if(!last.source.empty()) append(L"Reference    "+wide(last.source),muted,10);
        if(!allLines()) appendOriginal(line());
        else {
            wstring script;
            for(int i=0;i<lineCount();++i) {
                if(i) script+=L" ";
                script+=wide(unit().lines[i].text);
            }
            append(L"Original    "+script,ink,11,true);
        }
        appendHeard(last);
        if(!english()) {
            if(allLines() && language()==Language::Mandarin)
                for(int i=0;i<lineCount();++i) appendReading(unit().lines[i]);
            status=L"Similarity compares audio with the reference. It does not grade individual sounds or tones.";
        }
        for(size_t i=0;i<last.words.size();++i)
            item(WordBox,num(int(i)+1)+L"  "+wide(last.words[i].text));
        SendMessageW(get(WordBox),CB_SETCURSEL,0,0);
        SendMessageW(get(Results),EM_SETSEL,0,0);
        SendMessageW(get(Results),WM_VSCROLL,SB_TOP,0);
        if(english()) status=L"Practice estimate. Accent, noise and alignment can affect the scores.";
        int policy=selected(StudyProgress),goal=selected(StudyGoal)+1;
        if(allLines()) {
            status=L"Scroll for mistakes and your transcript. Show details opens individual line and sound scores.";
            return;
        }
        if(policy<=0 || customStudy() || (english() && last.pronunciation<0)
           || GetForegroundWindow()!=window) return;
        if(!Progression::advance(policy,last.score,goal*10,turn,lineCount(),false)) {
            status=policy==Progression::PassScore && last.score<goal*10 ?
                L"Goal "+num(goal)+L"/10. Record again to retry." : wstring(L"Last sentence. Review your scores.");
            return;
        }
        int delay=selected(StudyDelay)+1;
        studyNextAt=GetTickCount64()+delay*1000;
        status=L"Next sentence in "+num(delay)+L" s. Press Esc to stay.";
    }
    void appendStudyDetails() {
        for(size_t k=0;k<last.lineScores.size();++k) {
            int value=last.lineScores[k];
            append(num(int(k)+1)+L".   "+(value<0?wstring(L"Unaligned (0)"):num(value)+L"/100")+L"    "+wide(unit().lines[k].text),value<60?amber:ink,11);
        }
        if(!last.words.empty()) append(L"Select a word above to replay your attempt. Scores below 60 are cues for review.",muted,10);
        for(size_t j=0;j<last.words.size();++j) {
            const Word& w=last.words[j];
            wostringstream heading;
            heading<<wide(w.text)<<L"      "<<w.score()<<L" / 100       "<<fixed<<setprecision(2)
                   <<w.phones.front().startMs/1000.<<L" \u2013 "<<w.phones.back().endMs/1000.<<L" s";
            append(heading.str(),accent,12,true);
            wstring details;
            for(size_t k=0;k<w.phones.size();++k) details+=L"/"+wide(w.phones[k].ipa)+L"/  "+num(w.phones[k].score())+L"      ";
            append(details);
        }
    }
    void toggleDetails() {
        if(detailRun) {
            // Remove only the appended details, preserving the formatted conversation.
            HWND box=get(Results);
            SendMessageW(box,EM_SETSEL,runs[detailRun].start,-1);
            SendMessageW(box,EM_REPLACESEL,FALSE,reinterpret_cast<LPARAM>(L""));
            runs.resize(detailRun);
            detailRun=0;
            scrollReview(summaryStart);
        } else {
            Mistakes list;
            if(study) collect(list,last,-1);
            else for(size_t i=0;i<reviews.size();++i) {
                const Attempt& answer=reviews[i];
                collect(list,answer.report,answer.index,answer.skipped);
            }
            detailRun=runs.size();
            if(!allLines()) showMistakes(list);
            else append(L"Sentence and sound scores",accent,12,true);
            if(study) appendStudyDetails();
            scrollReview(runs[detailRun].start);
        }
        sync();
    }
    void importWave(const wstring& path) {
        try {
            auto audio=loadWave(path,studySeconds()); silent=false; review=false;
            clearText(); take.clear(); last=Report();
            SendMessageW(get(WordBox),CB_RESETCONTENT,0,0);
            begin(Task::Record,std::move(audio));
        } catch(const exception& e) {status=wide(e.what());sync();}
    }
    wstring importedPath(int index) const {
        return ini.substr(0,ini.find_last_of(L"\\"))+L"\\Reference-"+
            (english()?L"en":language()==Language::Russian?L"ru":L"zh")+L"-"+
            num(selected(UnitBox)+1)+L"-"+num(index+1)+L".mp3";
    }
    void useImported(Line& entry,int index) const {
        if(entry.reference.empty()) return;
        wstring file=importedPath(index);
        if(GetFileAttributesW(file.c_str())!=INVALID_FILE_ATTRIBUTES)
            entry.reference=classroom::utf8(file);
    }
    void pickReference() {
        if(!study || catalog || customStudy() || allLines() || editing || running) return;
        wstring dest=importedPath(turn);
        if(GetFileAttributesW(dest.c_str())!=INVALID_FILE_ATTRIBUTES) {
            int answer=MessageBoxW(window,L"Replace this sentence's MP3?\nYes: choose a new recording.\nNo: remove the imported copy.\nCancel: keep the current recording.",
                                   L"Reference audio",MB_YESNOCANCEL|MB_DEFBUTTON3|MB_ICONQUESTION);
            if(answer==IDCANCEL) return;
            if(answer==IDNO) {
                status=DeleteFileW(dest.c_str())?L"Imported reference removed.":L"Cannot remove the imported reference.";
                sync();return;
            }
        }
        wchar_t path[32768]={};
        OPENFILENAMEW dialog={};
        dialog.lStructSize=sizeof dialog; dialog.hwndOwner=window;
        dialog.lpstrTitle=L"Choose the reference for this sentence";
        dialog.lpstrFilter=L"MP3 recording (*.mp3)\0*.mp3\0";
        dialog.lpstrFile=path; dialog.nMaxFile=_countof(path);
        dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
        if(!GetOpenFileNameW(&dialog)) return;
        try {
            if(recordedExample(classroom::utf8(path),Reference::Auto).empty()) throw runtime_error("Cannot open the selected MP3.");
            if(!CopyFileW(path,dest.c_str(),FALSE)) throw runtime_error("Unable to copy the reference MP3.");
            status=selected(AudioSource)==Reference::Piper ?
                L"MP3 saved. Select Automatic under Settings." : L"MP3 saved. Click Hear example to listen.";
        } catch(const exception& e) {status=wide(e.what());}
        sync();
    }
    void begin(Task::Value task,Audio clip=Audio()) {
        if(job!=Task::None) return;
        if(!running) {
            checkLicense();
            if(picking || !entitlement.permits(language())) {sync();return;}
        }
        scoreReady=false;
        control.reset(); std::fill(bars.begin(),bars.end(),0); advanceAt=0;
        Line entry=line();
        if(!allLines()) useImported(entry,turn);
        int policy=selected(AudioSource);
        auto target=entry.text;
        bool single=study;
        bool whole=allLines();
        if(whole && task!=Task::Playback) cueLine(0);
        vector<Line> script;
        vector<int> voices;
        if(whole) {
            script.assign(unit().lines.begin(),unit().lines.begin()+lineCount());
            for(size_t i=0;i<script.size();++i) {
                useImported(script[i],int(i));
                voices.push_back(speakerId(script[i]));
                script[i].voice=voices.back();
            }
        }
        Language::Value lang=language();
        Mode::Value evaluation=mode();
        int speaker=speakerId(line());
        float speed=number(Speed,50,150)/100.f;
        int volume=task==Task::Playback?100:number(Volume,0,100);
        int limit=study?studySeconds():selected(Timer)==0?autoSeconds(target):selected(Timer)==1?number(Seconds,1,3600):0;
        status=task==Task::Record?L"Opening microphone\u2026":L"Preparing audio\u2026";
        work.start([this,task,target,entry,policy,clip,single,lang,evaluation,speaker,speed,volume,limit,whole,script,voices]() mutable -> Outcome {
            Outcome out;
            if(task==Task::Probe) {
                out.audio=Microphone().capture(control,3,false);
                return out;
            }
            if(task==Task::Record) {
                Audio recorded;
                if(!whole) recorded=recordedExample(entry.reference,policy);
                else if(policy!=Reference::Piper) {
                    // Report invalid files before recording a whole unit.
                    for(size_t i=0;i<script.size()&&!control.cancel;++i)
                        recordedExample(script[i].reference,policy);
                }
                if(control.cancel) return out;
                if(!clip.empty()) {
                    control.phase=Phase::Scoring;
                    out.audio=std::move(clip);
                } else out.audio=Microphone().capture(control,limit,!whole && (single||evaluation==Mode::Advanced));
                if(!control.cancel && single && silentTake(out.audio)) {
                    out.audio.clear();
                    return out;
                }
                if(!control.cancel && !out.audio.empty())
                    out.report=whole?speech->passage(script,out.audio,lang,policy,speed,
                        std::bind(&App::publishScore,this,std::placeholders::_1)):speech->evaluate(target,out.audio,evaluation,single,lang,&recorded,speaker,speed);
            } else if(whole && task==Task::Sample) {
                for(size_t i=0;i<script.size()&&!control.cancel;++i) {
                    control.phase=Phase::Loading;
                    clip=speech->example(script[i],voices[i],speed,lang,policy);
                    control.exampleLine=int(i)+1;
                    play(clip,volume,control);
                }
            } else {
                if(task!=Task::Playback) clip=speech->example(entry,speaker,speed,lang,policy);
                if(!control.cancel) play(clip,volume,control);
            }
            return out;
        });
        job=task;
        sync();
    }
    bool showScript() const {
        if(study) return !checked(HideStudy) || review;
        // Keep the reading cue separate from the pending transcript entry.
        return running && !hidden() && (turnStage==Revealed ||
            (mine() && job==Task::Record && control.phase==Phase::Listening && !control.submit));
    }
    void appendSpeaker(int index,bool me) {
        const Line& entry=unit().lines[index];
        // Two em spaces reserve a scalable slot between the number and name.
        append(num(index+1)+L" \u2003\u2003 "+wide(names[roleOf(entry)])+(me?L"   \u00b7   You":L""),
               me?accent:muted,14,true,me,index);
    }
    void announceSpeaker() {
        if(turnStage!=Waiting) return;
        appendSpeaker(turn,mine());
        turnStage=Announced;
    }
    void beginTurn() {
        paused=false;
        if(turnStage==Revealed) {advanceTurn(); return;}
        // A retry reuses the pending header. Paint it before opening the device.
        announceSpeaker();
        sync();
        UpdateWindow(window);
        InvalidateRect(get(Results),NULL,FALSE);
        UpdateWindow(get(Results));
        begin(mine()?Task::Record:Task::Bot);
    }
    void complete(const Report& report,bool skipped=false,Audio* audio=NULL) {
        if(skipped && !mine()) skippedBots.push_back(turn);
        bool me=mine();
        announceSpeaker();
        if(me || !skipped) {
            if(hidden()) append(L"\u2582 \u2585 \u2583 \u2586 \u2582 \u2587 \u2584 \u2582 \u2585 \u2583 \u2586",accent,10,false,me);
            else if(me) appendOriginal(line(),true);
            else {
                append(wide(line().text),ink,12);
                appendReading(line());
                // Keep even the final sentence visible before the score replaces it.
                turnStage=Revealed;
                advanceAt=GetTickCount64()+1500;
                status=L"Playback finished.";
                sync();
                return;
            }
        }
        if(skipped) append(L"Skipped",muted,10,false,me);
        if(me) {
            scores.push_back(skipped?0:report.score);
            double sound=skipped?0:report.similarity;
            textScores.push_back(skipped?0:report.match);
            if(sound>=0) soundScores.push_back(sound);
            if(!skipped) appendHeard(report,true);
            if(!report.source.empty()) append(L"Reference    "+wide(report.source),muted,10,false,true);
            append(scoreSummary(scores.back(),textScores.back(),skipped?-1:report.pronunciation,sound),accent,11,true,true);
            Attempt answer={turn,skipped,report};
            if(skipped) answer.report.compare(line().text,"");
            if(showingScore) SetScrollPos(get(ReviewScores),SB_VERT,0,FALSE);
            if(audio && audio->size()<=60*16000) answer.audio.swap(*audio);
            reviews.push_back(std::move(answer));
            if(turn+1==lineCount()) {
                // Leave the last reply visible before switching to the summary.
                turnStage=Revealed;
                advanceAt=GetTickCount64()+1500;
                status=L"Reply complete.";
                sync();
                return;
            }
        }
        advanceTurn();
    }
    void advanceTurn() {
        bool me=mine();
        turnStage=Waiting;
        if(turn+1==int(unit().lines.size())) {
            running=false; finished=true; paused=false; advanceAt=0;
            mark=rounded(average(scores));
            personal=max(mark,bestTenths()); save(bestKey()+L".Tenths",personal); scoredAt=GetTickCount64();
            showingScore=expanded=true;
            SetScrollPos(get(ReviewChat),SB_VERT,0,FALSE);
            SetScrollPos(get(ReviewScores),SB_VERT,0,FALSE);
            status=wide(feedback(rounded(mark/10.)))+L"    Best "+points(personal)+L"    Skipped replies count as zero.";
        } else {
            ++turn;
            paused=false; advanceAt=GetTickCount64()+(me?1200:500);
            status=mine()?L"Your turn is next. Wait for the microphone.":L"Next   \u00b7   "+wide(names[roleOf(line())]);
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
        if(what==After::Pass) {
            if(turnStage==Revealed) advanceTurn();
            else complete(Report(),true);
            return;
        }
        if(what==After::Hold) { paused=true; status=turnStage==Revealed?L"Paused. Resume to continue.":L"Paused. Resume to restart this line."; }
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
            if(studyNextAt && GetTickCount64()>=studyNextAt) {
                studyNextAt=0;
                if(study && !catalog && !editing && !room.visible && !onLicense && !picking &&
                   review && !running && GetForegroundWindow()==window && turn+1<lineCount()) {
                    SendMessageW(get(LineBox),CB_SETCURSEL,turn+1,0);
                    reset();
                }
            }
            if(advanceAt && GetTickCount64()>=advanceAt) beginTurn();
            if(finished && GetTickCount64()-scoredAt<1100) InvalidateRect(get(ReviewScores),nullptr,FALSE);
            return;
        }
        if(!work.ready()) {
            if(control.cancel) return;
            auto p=control.phase.load();
            if(p==Phase::Listening) {
                int left=control.seconds.load();
                status=control.submit?L"Submitting\u2026":L"\u25cf  Listening    \u00b7    "+(left?num(left)+L" s remaining":L"Submit when ready");
            }
            if(p==Phase::Scoring) {
                if(allLines() && scoreReady) {
                    scoreReady=false;
                    studyResult(preview);
                    sync();
                }
                status=review && allLines()?L"Scores ready. Comparing reference audio...":L"Evaluating your reply on this computer...";
            }
            if(job==Task::Probe) status=L"Speak for three seconds to check the microphone...";
            if(p==Phase::Playing) status=job==Task::Bot?wide(names[roleOf(line())])+L" is speaking\u2026":L"Playing audio\u2026";
            int playingLine=control.exampleLine.load();
            if(p==Phase::Playing && allLines() && job==Task::Sample && playingLine>0 && turn!=playingLine-1) {
                cueLine(playingLine-1);
            }
            if(control.audioActive()) {
                rotate(bars.begin(),bars.begin()+1,bars.end());
                bars.back()=control.level.load();
            }
            if(p==Phase::Finished) status=L"Playback finished.";
            bool canSubmit=job==Task::Record && p==Phase::Listening && !control.submit;
            caption(MainAction,canSubmit?L"Submit reply":study && !control.submit?L"Stop":L"Working\u2026");
            enable(MainAction,canSubmit||(study && !control.submit));
            InvalidateRect(window,nullptr,FALSE);
            return;
        }
        Task::Value done=job; job=Task::None;
        if(allLines() && done!=Task::Playback) {
            cueLine(0);
            SendMessageW(get(SentenceList),LB_SETCURSEL,0,0);
            SendMessageW(get(SentenceList),LB_SETTOPINDEX,0,0);
            InvalidateRect(get(SentenceList),NULL,FALSE);
        }
        if(after!=After::None) {
            try {work.get();} catch(...) {}
            interrupt(after); return;
        }
        try {
            auto out=work.get();
            if(done==Task::Probe) {
                status=silentTake(out.audio)?L"No sound detected. Check your input device and microphone volume.":L"Microphone picked up sound. Try again.";
            }
            else if(running) complete(out.report,done==Task::Record && out.audio.empty(),&out.audio);
            else if(done==Task::Record && out.audio.empty()) {
                silent=review=expanded=true;
                take.clear(); last=Report(); studyNextAt=0;
                string original;
                for(int i=0;i<(allLines()?lineCount():1);++i)
                    original+=(i?" ":"")+(allLines()?unit().lines[i]:line()).text;
                last.compare(original,"");
                SetScrollPos(get(ReviewChat),SB_VERT,0,FALSE);
                SetScrollPos(get(ReviewScores),SB_VERT,0,FALSE);
                status=L"No speech detected. Check your microphone or speak closer and try again.";
            }
            else if(done==Task::Record && allLines() && review && take.empty()) {
                // Keep the user's scroll position while the last measurement arrives.
                take.swap(out.audio);
                last=std::move(out.report);
                status=last.similarity>=0?wide(last.source)+L" similarity   "+points(last.similarity)+L"     Show details for sentence scores.":L"Reference comparison unavailable. Scores are ready.";
            }
            else if(done==Task::Record) studyResult(out);
            else status=L"Ready to practice.";
        } catch(const exception& e) {
            paused=running;
            status=wide(e.what());
        }
        sync();
    }
    void command(int id,int event) {
        if(event==BN_CLICKED || event==CBN_SELCHANGE || event==CBN_DROPDOWN) cancelStudyNext();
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
        if(id==Home && event==BN_CLICKED) {
            if(job!=Task::None || running || room.work.valid() || room.inside() || enteringAgain()) return;
            if(editing) settings(true);
            SetWindowTextW(get(StudentPass),L"");
            pickerMessage.clear();
            refreshLicense();
            openPicker();
            return;
        }
        if(event==EN_SETFOCUS || event==EN_KILLFOCUS) {
            InvalidateRect(window,NULL,FALSE);return;
        }
        if(id==RoomList && (event==CBN_SELCHANGE||event==CBN_CLOSEUP)) {
            InvalidateRect(get(RoomList),NULL,FALSE);InvalidateRect(window,NULL,FALSE);return;
        }
        if(room.work.valid()) {if(event==BN_CLICKED && id==RoomAction)roomCommand(id);return;}
        if(event==BN_CLICKED && !running && job==Task::None) {
            if(id==LanguageBox && editing && room.inside()) {editing=false;room.visible=true;sync();return;}
            if(id==LanguageBox && editing) {settings(true);refreshLicense();pickerMessage.clear();openPicker();return;}
            if(id==Devices && editing) {checkDevices(window,false);return;}
            if(id==TestRoom && entitlement.permits(language())) {
                if(editing)settings(true);
                editing=false;onLicense=false;room.visible=true;sync();
                if(!room.signedIn())SetFocus(get(StudentName));
                return;
            }
            if(room.visible && ((id>=RoomAction && id<=RoomPassword) || (id>=RoomDetails && id<=RoomNext)) && !onLicense) {
                checkLicense();
                if(entitlement.permits(language())) roomCommand(id);else sync();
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
        if(event==CBN_CLOSEUP && ((id>=ModelA && id<=ModelC)||id==WordBox||id==Evaluation||id==Timer||id==ThemeBox||id==IpaSource||id==DefaultRole||id==LineBox||(id>=VoiceA && id<=VoiceC)))
            InvalidateRect(get(id),nullptr,FALSE);
        if(id==SentenceList && event==LBN_SELCHANGE) {
            int row=int(SendMessageW(get(SentenceList),LB_GETCURSEL,0,0));
            if(allLines() && job==Task::Record && row>0) {
                cueLine(row-1); sync();
                return;
            }
            if(job!=Task::None || running || row<0) {
                SendMessageW(get(SentenceList),LB_SETCURSEL,allLines()?0:turn+1,0);
                return;
            }
            int pick=row==0?lineCount():row-1;
            if(pick!=selected(LineBox)) {
                SendMessageW(get(LineBox),CB_SETCURSEL,pick,0);
                reset();
            }
            return;
        }
        if(event==CBN_SELCHANGE && job==Task::None && !running) {
            if(id==ThemeBox) {applyTheme();save(L"Theme",selected(ThemeBox));return;}
            if(id==WordBox) return;
            if(editing) {
                if(id==IpaSource) updateGuide();
                if(id>=VoiceA && id<=VoiceC) InvalidateRect(get(id),NULL,FALSE);
                if(id==DefaultRole) {
                    int pick=selected(LineBox);
                    ensureRole();
                    populateLines();
                    SendMessageW(get(LineBox),CB_SETCURSEL,pick,0);
                    SendMessageW(get(SentenceList),LB_SETCURSEL,allLines()?0:pick+1,0);
                }
                sync();return;
            }
            if(id==UnitBox) populateLines();
            reset(); return;
        }
        if(event!=BN_CLICKED || after!=After::None) return;
        if((id==CueBack || id==CueNext) && allLines() && (job==Task::None || job==Task::Record)) {
            cueLine(turn+(id==CueNext?1:-1));
            if(job==Task::Record) SendMessageW(get(SentenceList),LB_SETCURSEL,turn+1,0);
            sync(); return;
        }
        if(id==ScoreDetails && !study && finished) {
            expanded=!showingScore || !expanded;
            showingScore=true;
            SetScrollPos(get(ReviewScores),SB_VERT,0,FALSE);
            sync(); return;
        }
        if(id==PersonScore && !study && (running || finished)) {
            showingScore=!showingScore;
            if(running && showingScore) SetScrollPos(get(ReviewScores),SB_VERT,0,FALSE);
            sync();
            return;
        }
        if(id==End) {interrupt(After::Stop);return;}
        if(id==Pause) {if(paused) beginTurn(); else interrupt(After::Hold);return;}
        if(id==Skip) {interrupt(After::Pass);return;}
        if(job!=Task::None) {
            if(id==MainAction) {
                if(job==Task::Record && control.submit) return;
                if(job==Task::Record && control.phase==Phase::Listening) control.submit=true;
                else if(study) interrupt(After::Stop);
            }
            return;
        }
        if(id==HideStudy && editing) {
            int pick=selected(LineBox);
            populateLines();
            SendMessageW(get(LineBox),CB_SETCURSEL,pick,0);
            SendMessageW(get(SentenceList),LB_SETCURSEL,allLines()?0:pick+1,0);
            if(study && checked(HideStudy)) review=false;
            updateGuide();
            return;
        }
        if(id==CustomSentence && study && !editing && !room.visible && !running) {
            SentenceDialog data={this,personalUnit.lines.empty()?wstring():wide(personalUnit.lines.front().text),false};
            if(DialogBoxParamW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(IDD_CUSTOM_SENTENCE),window,
                               sentenceProc,reinterpret_cast<LPARAM>(&data))==IDOK) practiceText(data.text);
            return;
        }
        if(id==StudyBack && customStudy()) {
            catalog=true; populateLines(); reset(); SetFocus(get(CustomSentence)); return;
        }
        if(id==StudyBack && event==BN_CLICKED) {
            if(!study || !grade || editing || room.visible || running || job!=Task::None) return;
            int focus=catalog?FirstGrade+grade-1:FirstCard+selected(UnitBox);
            if(catalog) grade=0;
            catalog=true;
            populateLines();
            reset();
            SetFocus(get(focus));
            return;
        }
        if(id==CheckMic && silentReview()) {begin(Task::Probe);return;}
        if(id==ScoreDetails && silentReview()) {
            expanded=!expanded; SetScrollPos(get(ReviewScores),SB_VERT,0,FALSE);
            sync();return;
        }
        if(id==ScoreDetails && study && review) {toggleDetails();return;}
        if(id==ReviewSwitch) {review=!review;sync();return;}
        if(id>=FirstGrade && id<FirstGrade+GradeCount) {
            grade=id-FirstGrade+1;
            populateLines(); reset(); SetFocus(get(FirstCard)); return;
        }
        if(id>=FirstCard && id<FirstCard+int(units.size())) id=FirstUnit+id-FirstCard;
        if(id==MainAction) {
            checkLicense(); if(picking || !entitlement.permits(language())) {sync();return;}
            settings(true);
            if(study) {
                if(allLines()) SendMessageW(get(SentenceList),LB_SETTOPINDEX,0,0);
                silent=false; review=false; take.clear(); last=Report(); clearText();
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
            catalog=false;
            SendMessageW(get(UnitBox),CB_SETCURSEL,id-FirstUnit,0);
            populateLines(); reset(); return;
        }
        if(id==Study || id==Talk) {
            if(editing) settings(true);
            editing=false;
            study=id==Study; catalog=study; grade=0; populateLines(); reset();
            if(study) SetFocus(get(FirstGrade));
            return;
        }
        if(id==Prev || id==Next) {
            SendMessageW(get(LineBox),CB_SETCURSEL,selected(LineBox)+(id==Next?1:-1),0);reset();
        }
        if(id==PickMP3) {pickReference();return;}
        if(id==OpenWave) {
            wchar_t path[32768] = {};
            OPENFILENAMEW dialog = {};
            dialog.lStructSize=sizeof dialog; dialog.hwndOwner=window;
            dialog.lpstrFilter=L"PCM recording (*.wav)\0*.wav\0";
            dialog.lpstrFile=path; dialog.nMaxFile=32768;
            dialog.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_DONTADDTORECENT;
            if(GetOpenFileNameW(&dialog)) importWave(path);
        }
        if(id==Example) {
            if(allLines() || checked(HideStudy)) review=false;
            if(allLines()) {
                SendMessageW(get(SentenceList),LB_SETTOPINDEX,0,0);
            }
            settings(true); begin(Task::Sample);
        }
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
        for(auto it=hanFonts.begin();it!=hanFonts.end();++it) DeleteObject(it->second);
        HFONT fonts[]={normal,bold,large,title,smallFont,brand};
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
        case WM_ACTIVATEAPP: if(!wp) app->cancelStudyNext(); return 0;
        case WM_SIZE: if(wp!=SIZE_MINIMIZED) app->layout(); return 0;
        case WM_TIMER: app->hover(); app->tick(); return 0;
        case WM_COMMAND: app->command(LOWORD(wp),HIWORD(wp)); return 0;
        case WM_MEASUREITEM: {
            auto d=reinterpret_cast<MEASUREITEMSTRUCT*>(lp);
            if(d->CtlType==ODT_LISTBOX) {d->itemHeight=app->px(40);return TRUE;}
            if(d->CtlType==ODT_COMBOBOX) {d->itemHeight=app->px(34);return TRUE;}
            break;
        }
        case WM_DRAWITEM: {
            auto& d=*reinterpret_cast<DRAWITEMSTRUCT*>(lp);
            if(d.CtlType==ODT_LISTBOX) app->drawSentence(d);
            else if(d.CtlType==ODT_COMBOBOX) app->drawOption(d);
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
            if(msg.message==WM_KEYDOWN && msg.wParam==VK_ESCAPE && app.studyNextAt) {
                app.cancelStudyNext(); continue;
            }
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
