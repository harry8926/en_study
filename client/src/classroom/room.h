// Test room controls and asynchronous actions, included inside App.
typedef classroom::Json Json;
typedef classroom::List JsonList;
struct Room {
    struct Answer {
        Audio audio;
        string transcript;
        Report phones;
    };
    // Index by the server's zero-based prompt number, including after re-entry.
    map<int,Answer> answers;
    int reviewIndex;
    bool reviewing;
    bool visible,library,recording;
    classroom::Api api;
    Worker<Json> work;
    JsonList items;
    Json info;
    wstring message,path,account;
    string action,heard;
    ULONGLONG deadline,serverMs,sampled;
    bool retrySave,retryStart,retryFinish;
    ULONGLONG nowMs() const {return serverMs+(GetTickCount64()-sampled);}
    void adjust(const Json& data) {
        if(!data.get("server_ms").is<double>()) throw runtime_error("Update the classroom server to use its clock.");
        serverMs=ULONGLONG(data.get("server_ms").get<double>());
        sampled=GetTickCount64();
        if(data.get("deadline_ms").is<double>() && classroom::str(data,"stage")=="started") {
            ULONGLONG end=ULONGLONG(data.get("deadline_ms").get<double>());
            ULONGLONG due=sampled+(end>serverMs?end-serverMs:0);
            if(!deadline || due<deadline) deadline=due;
        }
    }
    bool waiting() const {
        return inside() && stage()=="received" && info.get("start_at").is<double>() &&
            nowMs()/1000<ULONGLONG(classroom::number(info,"start_at"));
    }
    int lastSeconds;
    Room():reviewIndex(0),reviewing(false),visible(false),library(false),recording(false),deadline(0),serverMs(0),sampled(0),retrySave(false),retryStart(false),retryFinish(false),lastSeconds(-1) {}
    int remaining() const {
        ULONGLONG now=GetTickCount64();
        return deadline>now?int((deadline-now+999)/1000):0;
    }
    bool expired() const {return deadline && !remaining();}
    bool signedIn() const {return !api.token.empty();}
    bool inside() const {return info.is<picojson::object>();}
    string stage() const {return inside()?classroom::str(info,"stage"):"";}
    int index() const {return classroom::number(info,"answered");}
    const JsonList& prompts() const {return info.get("prompts").get<JsonList>();}
    bool complete() const {return inside() && index()>=int(prompts().size());}
    void leave() {answers.clear();reviewIndex=0;reviewing=false;deadline=serverMs=0;retrySave=retryStart=retryFinish=false;info=Json();path.clear();heard.clear();message.clear();}
    void clear() {
        leave();items.clear();account.clear();api.token.clear();library=false;
    }
} room;
#include "monitor.h"
static wstring twoDigits(int v) {return (v<10?L"0":L"")+num(v);}
static wstring displayTime(ULONGLONG seconds) {
    ULARGE_INTEGER raw;
    raw.QuadPart=(seconds+11644473600ULL)*10000000ULL;
    FILETIME ft={raw.LowPart,raw.HighPart};
    SYSTEMTIME utc={},local={};
    if(!FileTimeToSystemTime(&ft,&utc) || !SystemTimeToTzSpecificLocalTime(NULL,&utc,&local)) return L"--";
    return twoDigits(local.wMonth)+L"/"+twoDigits(local.wDay)+L" "+
        twoDigits(local.wHour)+L":"+twoDigits(local.wMinute)+L":"+twoDigits(local.wSecond);
}
wstring scheduleText(const Json& test) const {
    int minutes=test.get("minutes").is<double>()?classroom::number(test,"minutes"):0;
    wstring text=L"Start  ";
    text+=test.get("start_at").is<double>()?displayTime(classroom::number(test,"start_at")):
        test.get("started_at").is<double>()?displayTime(classroom::number(test,"started_at")):L"On start";
    if(test.get("end_at").is<double>()) text+=L"    End  "+displayTime(classroom::number(test,"end_at"));
    if(minutes) text+=L"    "+num(minutes)+L" min";
    else if(!test.get("end_at").is<double>()) text+=L"    No time limit";
    return text;
}
wstring inputText(int id) const {
    wchar_t text[512]={};
    GetWindowTextW(get(id),text,_countof(text));
    return text;
}
void serverSetting(bool write) {
    if(write) {
        wstring url=inputText(ServerUrl);
        if(room.api.base!=url) {room.clear();room.api.base=url;}
        WritePrivateProfileStringW(L"Practice",L"Server",url.c_str(),ini.c_str());
    } else {
        wchar_t url[512]={};
        GetPrivateProfileStringW(L"Practice",L"Server",L"http://127.0.0.1:18764",url,_countof(url),ini.c_str());
        room.api.base=url; SetWindowTextW(get(ServerUrl),url);
    }
}
Language::Value roomLanguage(const Json& item,bool material) const {
    if(!material) {
        const Json& code=item.get("language");
        if(code.is<string>() && code.get<string>()=="ru") return Language::Russian;
        if(code.is<string>() && code.get<string>()=="zh") return Language::Mandarin;
        return Language::English;
    }
    const wstring sentence=wide(classroom::str(item,"sentence"));
    if(hasHan(sentence)) return Language::Mandarin;
    for(size_t i=0;i<sentence.size();++i)
        if(sentence[i]>=0x400 && sentence[i]<=0x4ff) return Language::Russian;
    return Language::English;
}
void drawRoomRole(HDC dc,int role,int x,int y,int size) {
    if(english()) drawVoice(dc,classroomVoice(role),x,y,size);
    else drawSpeaker(dc,role,x,y,size);
}
void roomLayout() {
    int w=span(),x=left;
    place(TestRoom,14,211,218,39);
    place(ServerUrl,x+153,height-110,w-172,22);
    place(StudentName,x+41,208,w-82,23);
    place(StudentPass,x+41,298,w-82,23);
    place(RoomList,x+28,192,w-56,316);
    place(RoomAction,x,height-72,w,48);
    place(RoomDetails,x+w-180,124,154,40);
    place(RoomPrevious,x+w-252,184,114,36);
    place(RoomNext,x+w-126,184,100,36);
    place(RoomReport,x+26,237,w-52,height-400);
    place(RoomBack,x+w-131,31,131,42);
    place(RoomLibrary,x+28,266,180,42);
    place(RoomRefresh,x+222,266,125,42);
    place(RoomPassword,x+361,266,190,42);
}
const wchar_t* roomCaption() const {
    if(room.work.valid()) return room.recording && control.phase==Phase::Listening?L"Submit recording":L"Working...";
    if(!room.signedIn()) return L"Sign in";
    if(enteringAgain()) return L"Reconnecting...";
    if(!room.inside()) return room.library?L"Hear example":L"Enter test";
    if(room.stage()=="submitted") return L"Return to tests";
    if(testActive() && (monitor.offline || monitor.rejoin)) return L"Reconnecting...";
    if(room.waiting()) return L"Waiting for start";
    if(room.retrySave) return L"Retry saving answer";
    if(room.stage()=="received") return L"Start test";
    if(room.complete()) return L"End, evaluate and submit";
    return L"Record answer";
}
void roomPage(bool idle) {
    bool busy=room.work.valid(),inside=room.inside(),login=!room.signedIn();
    bool lobby=!login && !inside && !enteringAgain();
    bool submitted=room.visible && !onLicense && room.stage()=="submitted";
    bool details=submitted && room.reviewing;
    show(RoomDetails,submitted);
    show(RoomPrevious,details); show(RoomNext,details); show(RoomReport,details);
    if(!inside && GetWindowTextLengthW(get(RoomReport))) SetWindowTextW(get(RoomReport),L"");
    if(submitted) {
        caption(RoomDetails,details?L"Hide details":L"Show details");
        enable(RoomDetails,!busy);
        enable(RoomPrevious,!busy && room.reviewIndex>0);
        enable(RoomNext,!busy && room.reviewIndex+1<int(room.prompts().size()));
    }
    show(ServerUrl,editing&&!onLicense);
    show(TestRoom,true);
    enable(TestRoom,idle&&!busy&&entitlement.permits(language()));
    InvalidateRect(get(TestRoom),NULL,FALSE);
    if(!room.visible || onLicense) {
        for(int i=StudentName;i<=RoomPassword;++i) show(i,false);
        return;
    }
    for(auto it=controls.begin();it!=controls.end();++it) {
        int id=it->first;
        if(id==Study||id==Talk||id==Options||id==LicensePage||id>=FirstUnit) {
            enable(id,!busy); InvalidateRect(it->second,NULL,FALSE);
        } else if(id<TestRoom) show(id,false);
    }
    show(StudentName,login);show(StudentPass,login);
    show(RoomList,lobby&&!room.items.empty());
    show(RoomAction,true);show(RoomBack,!login);
    show(RoomLibrary,lobby);show(RoomRefresh,lobby);
    show(RoomPassword,lobby);
    for(int i=StudentName;i<=RoomPassword;++i)enable(i,!busy);
    caption(RoomBack,enteringAgain()?L"Cancel retry":inside?L"Leave test":L"Sign out");
    caption(RoomLibrary,room.library?L"Assigned tests":L"Study materials");
    caption(RoomAction,roomCaption());
    enable(RoomAction,busy?(room.recording&&control.phase==Phase::Listening&&!control.submit):
        !enteringAgain() && !(testActive() && (monitor.offline || monitor.rejoin)) && !room.waiting() && (!lobby||selected(RoomList)>=0));
}
void paintRoom(HDC dc) {
    int x=left,w=span();
    bool lost=(testActive() || enteringAgain()) && monitor.offline;
    label(dc,x,20,w,22,lost?L"TEST ROOM    /    DISCONNECTED":L"ENGLISH PRACTICE    /    ONLINE",smallFont,lost?amber:accent);
    label(dc,x,44,w-144,38,room.inside()?wide(classroom::str(room.info,"title")):L"Test room",title,ink);
    box(dc,x,103,w,height-246,18,surface);
    if(!room.signedIn()) {
        label(dc,x+28,119,w-56,29,room.api.base,normal,muted);
        label(dc,x+28,161,w-56,27,L"Username",bold,ink);
        label(dc,x+28,251,w-56,27,L"Password",bold,ink);
        field(dc,StudentName,x+28,198,w-56,43);
        field(dc,StudentPass,x+28,288,w-56,43);
        label(dc,x+28,365,w-56,76,L"Change the server in Settings. Use your student account. Test transcripts go to your teacher. Audio stays on this computer.",normal,muted,true);
    } else if(enteringAgain()) {
        label(dc,x+28,143,w-56,60,L"Reconnecting to your test",brand,ink);
        label(dc,x+28,209,w-56,105,L"Connection interrupted during entry. Retrying the same assignment automatically. Choose Cancel retry to return to the list.",normal,amber,true);
    } else if(!room.inside()) {
        label(dc,x+28,129,w-56,40,room.account+(room.library?L"    /    Study materials":L"    /    Open tests"),brand,ink);
        int i=selected(RoomList);
        if(room.items.empty()) label(dc,x+28,191,w-56,42,L"No items available. Refresh after your teacher publishes them.",normal,muted);
        else if(!room.library && i>=0 && i<int(room.items.size())) {
            const Json& test=room.items[i];
            label(dc,x+28,334,w-56,42,scheduleText(test),bold,accent);
            if(test.get("face_required").is<double>() && classroom::number(test,"face_required"))
                label(dc,x+28,380,w-56,94,L"Face authentication required. Enter test opens a USB camera preview. Capture and verify a photo before entry.",normal,muted,true);
            else label(dc,x+28,380,w-56,94,L"Select a test above and click Enter test. Leave test returns to this list. A running timer continues while you are away.",normal,muted,true);
        } else if(room.library && i>=0 && i<int(room.items.size())) {
            string sentence=classroom::str(room.items[i],"sentence");
            int role=promptRole(units,sentence,defaultRole());
            drawRoomRole(dc,role,px(x+28),px(336),px(42));
            label(dc,x+82,332,w-110,93,wide(sentence),brand,ink,true);
            label(dc,x+28,430,w-56,height-583,wide(classroom::str(room.items[i],"notes")),normal,muted,true);
        }
    } else if(room.stage()=="submitted") {
        int total=int(room.prompts().size());
        bool timeout=room.info.get("timed_out").is<bool>() && room.info.get("timed_out").get<bool>();
        label(dc,x+26,114,w-224,22,timeout?L"TIME UP    /    SUBMITTED":L"SUBMITTED",smallFont,accent);
        label(dc,x+26,137,w-224,35,L"Test score    "+num(classroom::number(room.info,"score"))+L" / 100",large,ink);
        if(room.reviewing) {
            label(dc,x+26,184,w-294,36,L"Answer "+num(room.reviewIndex+1)+L" of "+num(total),brand,accent);
        } else {
            label(dc,x+26,195,w-52,30,room.account+L"    /    "+num(room.index())+L" of "+num(total)+L" answers saved",brand,ink);
            label(dc,x+26,242,w-52,120,!english()?L"Choose Show details to compare each transcript with the original and review missing, extra or substituted words and characters.":L"Your test score measures word match. Choose Show details to compare each transcript with the original and check pronunciation for recordings from this session.",normal,muted,true);
            if(english()) label(dc,x+26,371,w-52,90,L"Pronunciation is practice feedback only. Recordings are cleared when you leave the test.",normal,muted,true);
        }
    } else {
        int total=int(room.prompts().size());
        label(dc,x+28,113,w-56,27,scheduleText(room.info),bold,ink);
        label(dc,x+28,143,w-56,27,L"Server time  "+displayTime(room.nowMs()/1000)+
              L"     "+room.account+L"    "+num(room.index())+L" / "+num(total)+L" saved",normal,muted);
        int sec=room.remaining();
        wstring timer=room.deadline?
            L"Time left   "+twoDigits(sec/60)+L":"+twoDigits(sec%60):
            room.waiting()?L"Waiting for scheduled start":room.stage()=="started"?L"No time limit":L"Ready";
        bool showingPrompt=room.stage()=="started" && !room.complete();
        label(dc,x+28,174,w-(showingPrompt?202:56),32,timer,brand,accent);
        if(showingPrompt) {
            int role=promptRole(units,room.prompts()[room.index()].get<string>(),defaultRole());
            drawRoomRole(dc,role,px(x+w-158),px(170),px(40));
            label(dc,x+w-108,174,90,32,wide(names[role]),bold,ink);
        }
        wstring prompt;
        if(room.stage()=="received") prompt=L"Test received. Read each sentence aloud when prompted.";
        else if(room.complete()) prompt=L"All answers saved. Submit to receive your score.";
        else prompt=wide(room.prompts()[room.index()].get<string>());
        label(dc,x+28,214,w-56,158,prompt,prompt.size()>140?brand:large,ink,true);
        if(!room.heard.empty()) label(dc,x+28,377,w-56,max(28,height-611),L"Last response    "+wide(room.heard),normal,muted,true);
    }
    if(testActive()) {
        wstring notice=lost?L"Connection lost. Retrying automatically. The timer continues.":
            monitor.rejoin?L"Connected. Restoring your test...":
            GetTickCount64()<monitor.noticeUntil?L"Reconnected. Your test has resumed.":L"";
        if(!notice.empty()) label(dc,x+28,height-216,w-56,31,notice,bold,lost?amber:accent);
        if(!monitor.alert.empty()) label(dc,x+28,height-181,w-56,30,monitor.alert,bold,amber);
    }
    label(dc,x,height-128,w,54,room.message,normal,monitor.error?amber:muted,true);
}
void roomStart(const string& action,const function<Json()>& task) {
    monitor.error=false;
    room.action=action;room.message=action=="finish"?L"Evaluating and submitting...":L"Contacting server...";
    room.work.start(task);sync();
}
// Use the official transcript for word feedback. Only align matching local
// audio, never a discarded recording or a different device's saved reply.
void showRoomAnswer() {
    int index=room.reviewIndex;
    const string& prompt=room.prompts()[index].get<string>();
    const Json& details=room.info.get("details");
    const Json* saved=details.is<JsonList>() && index<int(details.get<JsonList>().size())?
        &details.get<JsonList>()[index]:NULL;
    Room::Answer& local=room.answers[index];
    wostringstream out;
    out<<L"Original    "<<wide(prompt)<<L"\r\n";
    if(index>=room.index()) out<<L"No answer submitted. Score    0 / 100";
    else if(!saved && local.transcript.empty() && local.audio.empty())
        out<<L"Transcript unavailable. Update the classroom server to review earlier answers.";
    else {
        string heard=saved?classroom::str(*saved,"transcript"):local.transcript;
        bool matching=heard==local.transcript;
        bool pending=english() && matching && !local.audio.empty();
        Report report=matching?local.phones:Report();
        report.compare(prompt,heard);
        Mistakes mistakes;
        collect(mistakes,report,-1);
        bool han=language()==Language::Mandarin;
        out<<L"Recognized    "<<(heard.empty()?wstring(L"No words recognized"):wide(heard))
           <<(han?L"\r\n\r\nCharacter match    ":L"\r\n\r\nWord match    ")<<(saved?classroom::number(*saved,"score"):rounded(report.match))
           <<(han?L" / 100      Character mistakes    ":L" / 100      Word mistakes    ")<<mistakes.words.size()<<L"\r\n";
        for(size_t i=0;i<mistakes.words.size();++i) out<<mistakes.words[i]<<L"\r\n";
        if(english()) out<<L"\r\nPronunciation    ";
        if(!english()) out<<L"\r\nPhoneme scoring is available only in English.";
        else if(pending) out<<L"Analyzing sounds...";
        else if(!mistakes.assessed) out<<L"Unavailable. No matching recording or sound alignment.";
        else {
            out<<rounded(report.pronunciation)<<L" / 100      Flags    "<<mistakes.phones.size()<<L"\r\n";
            for(size_t i=0;i<mistakes.phones.size();++i) out<<mistakes.phones[i]<<L"\r\n";
            if(!report.heardPhones.empty()) out<<L"Detected IPA estimate    "<<wide(report.heardPhones)<<L"\r\n";
            out<<L"Sounds below 60 are flagged for practice.";
        }
        if(pending) {
            roomStart("phones",[this,index,prompt]() -> Json {
                Room::Answer& answer=room.answers.at(index);
                Audio clip;
                clip.swap(answer.audio);
                try {answer.phones=speech->assessPhones(prompt,clip);}
                catch(const exception&) {return Json(false);}
                return Json(true);
            });
            room.message=L"Checking pronunciation on this computer...";
        }
    }
    SetWindowTextW(get(RoomReport),out.str().c_str());
    SendMessageW(get(RoomReport),EM_SETSEL,0,0);
    SendMessageW(get(RoomReport),WM_VSCROLL,SB_TOP,0);
    if(!room.work.valid()) room.message=english()?L"Pronunciation feedback does not affect the official word-match score.":L"Review the original and recognized text for each answer.";
    sync();
}
void roomList(bool library) {
    roomStart(library?"library":"tests",[this,library]() -> Json {
        return room.api.request(L"GET",library?L"/materials":L"/tests");
    });
}
void roomTimeout() {
    monitor.retry=GetTickCount64()+3000;
    room.retrySave=false;
    roomStart("timeout",[this]() -> Json {return room.api.request(L"POST",room.path+L"/result");});
    room.message=L"Test ended. Submitting saved answers...";
}
void roomClock() {
    int seconds=int(room.nowMs()/1000);
    if(seconds!=room.lastSeconds) {
        room.lastSeconds=seconds;
        if(!room.work.valid() && room.stage()=="received") {
            caption(RoomAction,roomCaption()); enable(RoomAction,!room.waiting() && !monitor.offline && !monitor.rejoin);
        }
        InvalidateRect(window,NULL,FALSE);
    }
    if(room.expired()) {
        if(room.recording) control.cancel=true;
        if(!monitor.offline && !room.work.valid() && GetTickCount64()>=monitor.retry) roomTimeout();
    }
}
void roomTick() {
    if(!room.work.valid()) return;
    if(!room.work.ready()) {
        if(room.recording) {
            bool listening=control.phase==Phase::Listening && !control.submit;
            room.message=listening?L"Listening   "+num(control.seconds.load())+L" seconds left":L"Processing your answer...";
            caption(RoomAction,roomCaption());enable(RoomAction,listening);
            InvalidateRect(window,NULL,FALSE);
        }
        return;
    }
    if(room.recording && room.expired()) {
        room.work.wait();
        control.reset();room.recording=false;
        roomTimeout();return;
    }
    room.recording=false;
    try {
        Json result=room.work.get();
        room.message.clear();
        if(room.action=="phones") {
            showRoomAnswer();
            return;
        }
        if(room.action=="login") {
            if(classroom::str(result,"role")!="student") throw runtime_error("Use a student account.");
            string token=classroom::str(result,"token");
            if(token.size()!=64||token.find_first_not_of("0123456789abcdef")!=string::npos) throw runtime_error("Invalid session token.");
            room.account=wide(classroom::str(result,"username"));
            room.api.token=token;
            roomList(false);return;
        } else if(room.action=="face") {
            roomStart("enter",[this]() -> Json {return room.api.enter(room.path);});
            room.message=L"Face verified. Entering test...";
            return;
        } else if(room.action=="tests"||room.action=="library") {
            JsonList items=result.get<JsonList>();
            bool library=room.action=="library";
            vector<wstring> titles;
            for(size_t i=0;i<items.size();++i) {
                wstring title=wide(classroom::str(items[i],"title"));
                if(library) {classroom::str(items[i],"sentence");classroom::str(items[i],"notes");}
                else {
                    classroom::number(items[i],"id");
                    if(items[i].get("class_name").is<string>() && !classroom::str(items[i],"class_name").empty())
                        title=wide(classroom::str(items[i],"class_name"))+L" / "+title;
                    if(items[i].get("test_id").is<double>())
                        title=L"#"+num(classroom::number(items[i],"test_id"))+L"   "+title;
                    int count=classroom::number(items[i],"total");
                    title+=L"   /   "+num(count)+(count==1?L" line   /   ":L" lines   /   ")+wide(classroom::str(items[i],"stage"));
                }
                title=L"["+licensing::languageNames(BYTE(1<<roomLanguage(items[i],library)))+L"]   "+title;
                titles.push_back(title);
            }
            room.library=library; room.items.swap(items);
            SendMessageW(get(RoomList),CB_RESETCONTENT,0,0);
            for(size_t i=0;i<titles.size();++i) item(RoomList,titles[i]);
            SendMessageW(get(RoomList),CB_SETCURSEL,0,0);
        } else if(room.action=="logout") room.clear();
        else if(room.action=="password") room.message=L"Password changed. Other sessions signed out.";
        else if(room.action=="record") {
            room.heard=result.get<string>();
            int index=room.index();
            roomStart("save",[this,index]() -> Json {return room.api.answer(room.path,index,room.heard);});
            return;
        } else if(room.action!="example") {
            classroom::str(result,"title");
            string stage=classroom::str(result,"stage");
            const JsonList& prompts=result.get("prompts").get<JsonList>();
            if(prompts.empty() || classroom::number(result,"answered")>int(prompts.size()))
                throw runtime_error("Invalid answer count.");
            for(size_t i=0;i<prompts.size();++i) prompts[i].get<string>();
            if(stage=="submitted") classroom::number(result,"score");
            room.adjust(result);
            if(stage!="started") room.deadline=0;
            room.retrySave=room.retryStart=room.retryFinish=false;
            room.info=result;
            if(room.action=="resume" || stage=="submitted") {
                if(monitor.offline) incident("connection_restored");
                monitor.offline=monitor.rejoin=false;
                if(room.action=="resume") monitor.noticeUntil=GetTickCount64()+6000;
            }
            if(stage=="started"&&!room.complete()) room.message=L"Record up to 15 seconds. Each transcript is saved when you submit.";
        }
    } catch(const exception& e) {
        if(!room.path.empty()) incident(room.action=="save"?"save_error":room.action=="record"?"record_error":
            room.action=="finish"||room.action=="timeout"?"submit_error":"request_error");
        monitor.error=true;
        const string failure=e.what();
        if(room.action=="logout" || failure=="Sign in again to continue.") room.clear();
        if((testActive() || room.action=="enter" || enteringAgain()) && room.action!="record" &&
           room.signedIn() && transportFailure(failure)) {
            if(room.action=="start") room.retryStart=true;
            if(room.action=="finish") room.retryFinish=true;
            disconnected();
        } else if(room.action=="resume" || room.action=="enter") {
            if(!room.inside()) room.leave();
            monitor.rejoin=monitor.offline=false;
        }
        if(room.action=="face") room.leave();
        if(room.action=="save" && testActive()) room.retrySave=true;
        if(room.action=="timeout") monitor.retry=GetTickCount64()+3000;
        room.message=room.action=="save"?L"Answer not confirmed. ":room.action=="record"?L"Recording failed. ":
            room.action=="timeout" || room.action=="finish"?L"Submission not confirmed. ":room.action=="resume"?L"Unable to resume. ":L"";
        room.message+=wide(e.what());
    }
    sync();
}
void roomCommand(int id) {
    if(room.work.valid()) {
        if(id==RoomAction && room.recording && control.phase==Phase::Listening) control.submit=true;
        return;
    }
    if(enteringAgain()) {
        if(id==RoomBack) {room.leave();resetMonitor();sync();}
        return;
    }
    if(testActive() && (monitor.offline || monitor.rejoin) && id!=RoomBack) return;
    if(room.expired() && id!=RoomBack) {roomTimeout();return;}
    if(id==RoomPassword && room.signedIn() && !room.inside()) {
        classroom::Object body;
        if(DialogBoxParamW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(IDD_PASSWORD),window,passwordDialog,
                reinterpret_cast<LPARAM>(&body))==IDOK)
            roomStart("password",[this,body]() -> Json {return room.api.request(L"PUT",L"/password",body);});
        return;
    }
    if(id>=RoomDetails && id<=RoomNext && room.stage()=="submitted") {
        if(id==RoomDetails) room.reviewing=!room.reviewing;
        else room.reviewIndex=bounded(room.reviewIndex+(id==RoomNext?1:-1),0,int(room.prompts().size())-1);
        if(room.reviewing) showRoomAnswer();
        else {room.message.clear();sync();}
        return;
    }
    if(id==RoomBack) {
        if(room.inside()) {if(testActive()) incident("left");room.leave();roomList(false);}
        else roomStart("logout",[this]() -> Json {return room.api.request(L"DELETE",L"/session");});
        return;
    }
    if(id==RoomLibrary||id==RoomRefresh) {roomList(id==RoomLibrary?!room.library:room.library);return;}
    if(id!=RoomAction)return;
    if(!room.signedIn()) {
        classroom::Object body;
        body["username"]=Json(classroom::utf8(inputText(StudentName)));
        body["password"]=Json(classroom::utf8(inputText(StudentPass)));
        SetWindowTextW(get(StudentPass),L"");
        roomStart("login",[this,body]() -> Json {return room.api.request(L"POST",L"/login",body);});
    } else if(!room.inside()) {
        int index=selected(RoomList);
        if(index<0||index>=int(room.items.size()))return;
        Language::Value targetLanguage=roomLanguage(room.items[index],room.library);
        if(targetLanguage!=language()) {
            wstring name=licensing::languageNames(BYTE(1<<targetLanguage));
            room.message=entitlement.permits(targetLanguage)?L"Choose Home, select "+name+L", then return to Test room.":L"Your license does not include "+name+L".";
            sync();return;
        }
        if(room.library) {
            control.reset();
            string target=classroom::str(room.items[index],"sentence");
            int role=promptRole(units,target,defaultRole());
            int speaker=english()?classroomVoice(role):max(0,selected(VoiceA+role)),volume=number(Volume,0,100);
            float speed=number(Speed,50,150)/100.f;
            roomStart("example",[this,target,speaker,volume,speed,targetLanguage]() -> Json {
                play(speech->speak(target,speaker,speed,targetLanguage),volume,control);return Json();
            });
            room.message=L"Playing example...";
        } else {
            resetMonitor();
            const Json& selectedTest=room.items[index];
            room.path=L"/attempts/"+num(classroom::number(selectedTest,"id"));
            if(selectedTest.get("face_required").is<double>() && classroom::number(selectedTest,"face_required")) {
                string jpeg;
                if(!captureFace(window,jpeg)) {
                    room.leave();room.message=L"Face verification cancelled. Enter test to retry.";sync();return;
                }
                roomStart("face",[this,jpeg]() -> Json {
                    classroom::Object body;body["photo"]=Json(jpeg);
                    return room.api.request(L"POST",room.path+L"/face",body);
                });
                room.message=L"Comparing your photo with the enrolled photo...";
                return;
            }
            roomStart("enter",[this]() -> Json {return room.api.enter(room.path);});
        }
    } else if(room.stage()=="submitted") {room.leave();roomList(false);}
    else if(room.stage()=="received") {
        if(!room.waiting() && checkDevices(window,true) && room.inside() && !room.work.valid() && !monitor.offline && !monitor.rejoin) roomStart("start",[this]() -> Json {return room.api.stage(room.path,"started");});
    }
    else if(room.retrySave) {
        int index=room.index();
        roomStart("save",[this,index]() -> Json {return room.api.answer(room.path,index,room.heard);});
    }
    else if(room.complete()) roomStart("finish",[this]() -> Json {return room.api.finish(room.path,room.stage());});
    else {
        control.reset();room.recording=true;
        int index=room.index();
        Language::Value lang=language();
        roomStart("record",[this,index,lang]() -> Json {
            Audio audio=Microphone().capture(control,15,true);
            if(control.cancel || audio.empty()) throw runtime_error("No speech captured. Record again.");
            string transcript=speech->transcribe(audio,lang);
            Room::Answer& answer=room.answers[index];
            answer.transcript=transcript;
            if(lang==Language::English) answer.audio.swap(audio);
            return Json(transcript);
        });
        room.message=L"Opening microphone...";
    }
}
