// Test room controls and asynchronous actions, included inside App.
typedef classroom::Json Json;
typedef classroom::List JsonList;
struct Room {
    bool visible,library,recording;
    classroom::Api api;
    Worker<Json> work;
    JsonList items;
    Json info;
    wstring message,path,account;
    string action,heard;
    ULONGLONG deadline;
    int lastSeconds;
    Room():visible(false),library(false),recording(false),deadline(0),lastSeconds(-1) {}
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
    void leave() {deadline=0;info=Json();path.clear();heard.clear();message.clear();}
    void clear() {
        leave();items.clear();account.clear();api.token.clear();library=false;
    }
} room;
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
void roomLayout() {
    int w=span(),x=left;
    place(TestRoom,14,204,218,43);
    place(ServerUrl,x+153,height-110,w-172,22);
    place(StudentName,x+41,208,w-82,23);
    place(StudentPass,x+41,298,w-82,23);
    place(RoomList,x+28,192,w-56,316);
    place(RoomAction,x,height-72,w,48);
    place(RoomBack,x+w-131,31,131,42);
    place(RoomLibrary,x+28,266,180,42);
    place(RoomRefresh,x+222,266,125,42);
}
const wchar_t* roomCaption() const {
    if(room.work.valid()) return room.recording && control.phase==Phase::Listening?L"Submit recording":L"Working...";
    if(!room.signedIn()) return L"Sign in";
    if(!room.inside()) return room.library?L"Hear example":L"Enter test";
    if(room.stage()=="submitted") return L"Return to tests";
    if(room.stage()=="received") return L"Start test";
    if(room.complete()) return L"End, evaluate and submit";
    return L"Record answer";
}
void roomPage(bool idle) {
    bool busy=room.work.valid(),inside=room.inside(),login=!room.signedIn();
    bool lobby=!login && !inside;
    show(ServerUrl,editing&&!onLicense);
    show(TestRoom,true);
    enable(TestRoom,idle&&!busy&&entitlement.allowed());
    InvalidateRect(get(TestRoom),NULL,FALSE);
    if(!room.visible || onLicense) {
        for(int i=StudentName;i<=RoomRefresh;++i) show(i,false);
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
    for(int i=StudentName;i<=RoomRefresh;++i)enable(i,!busy);
    caption(RoomBack,inside?L"Leave test":L"Sign out");
    caption(RoomLibrary,room.library?L"Assigned tests":L"Study materials");
    caption(RoomAction,roomCaption());
    enable(RoomAction,busy?(room.recording&&control.phase==Phase::Listening&&!control.submit):
        !lobby||selected(RoomList)>=0);
}
void paintRoom(HDC dc) {
    int x=left,w=span();
    label(dc,x,20,w,22,L"ENGLISH PRACTICE    /    ONLINE",small,accent);
    label(dc,x,44,w-144,38,room.inside()?wide(classroom::str(room.info,"title")):L"Test room",title,ink);
    box(dc,x,103,w,height-246,18,surface);
    if(!room.signedIn()) {
        label(dc,x+28,119,w-56,29,room.api.base,normal,muted);
        label(dc,x+28,161,w-56,27,L"Username",bold,ink);
        label(dc,x+28,251,w-56,27,L"Password",bold,ink);
        field(dc,StudentName,x+28,198,w-56,43);
        field(dc,StudentPass,x+28,288,w-56,43);
        label(dc,x+28,365,w-56,76,L"Change the server in Settings. Use your student account. Test transcripts go to your teacher. Audio stays on this computer.",normal,muted,true);
    } else if(!room.inside()) {
        label(dc,x+28,129,w-56,40,room.account+(room.library?L"    /    Study materials":L"    /    Open tests"),brand,ink);
        int i=selected(RoomList);
        if(room.items.empty()) label(dc,x+28,191,w-56,42,L"No items available. Refresh after your teacher publishes them.",normal,muted);
        else if(!room.library && i>=0 && i<int(room.items.size())) {
            const Json& test=room.items[i];
            int minutes=test.get("minutes").is<double>()?classroom::number(test,"minutes"):0;
            wstring limit=minutes?num(minutes)+L" min":L"No time limit";
            label(dc,x+28,334,w-56,42,limit,bold,accent);
            label(dc,x+28,380,w-56,94,L"Select a test above and click Enter test. Leave test returns to this list. A running timer continues while you are away.",normal,muted,true);
        } else if(room.library && i>=0 && i<int(room.items.size())) {
            label(dc,x+28,332,w-56,93,wide(classroom::str(room.items[i],"sentence")),brand,ink,true);
            label(dc,x+28,430,w-56,height-583,wide(classroom::str(room.items[i],"notes")),normal,muted,true);
        }
    } else {
        int total=int(room.prompts().size());
        label(dc,x+28,132,w-56,35,room.account+L"    /    "+num(room.index())+L" of "+num(total)+L" saved",bold,accent);
        if(room.deadline) {
            int sec=room.remaining();
            label(dc,x+28,164,w-56,26,L"Time left   "+num(sec/60)+L":"+(sec%60<10?L"0":L"")+num(sec%60),bold,accent);
        } else if(room.stage()=="received" && room.info.get("minutes").is<double>()) {
            int limit=classroom::number(room.info,"minutes");
            if(limit) label(dc,x+28,164,w-56,26,L"Time limit   "+num(limit)+L" minutes",bold,accent);
        }
        wstring prompt;
        if(room.stage()=="submitted") prompt=wstring(room.info.get("timed_out").is<bool>()&&room.info.get("timed_out").get<bool>()?L"Time expired. Submitted   ":L"Submitted   ")+num(classroom::number(room.info,"score"))+L" / 100";
        else if(room.stage()=="received") prompt=L"Test received. Read each sentence aloud when prompted.";
        else if(room.complete()) prompt=L"All answers saved. Submit to receive your word-match score.";
        else prompt=wide(room.prompts()[room.index()].get<string>());
        label(dc,x+28,193,w-56,180,prompt,prompt.size()>140?brand:large,ink,true);
        if(!room.heard.empty()) label(dc,x+28,386,w-56,115,L"Last response    "+wide(room.heard),normal,muted,true);
    }
    label(dc,x,height-122,w,48,room.message,normal,muted,true);
}
void roomStart(const string& action,const function<Json()>& task) {
    room.action=action;room.message=action=="finish"?L"Evaluating and submitting...":L"Contacting server...";
    room.work.start(task);sync();
}
void roomList(bool library) {
    roomStart(library?"library":"tests",[this,library]() -> Json {
        return room.api.request(L"GET",library?L"/materials":L"/tests");
    });
}
void roomTimeout() {
    roomStart("timeout",[this]() -> Json {return room.api.request(L"POST",room.path+L"/result");});
    room.message=L"Time expired. Submitting saved answers...";
}
void roomClock() {
    int seconds=room.remaining();
    if(seconds!=room.lastSeconds) {
        room.lastSeconds=seconds;
        InvalidateRect(window,NULL,FALSE);
    }
    if(!seconds) {
        if(room.recording) control.cancel=true;
        if(!room.work.valid()) roomTimeout();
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
        if(room.action=="login") {
            if(classroom::str(result,"role")!="student") throw runtime_error("Use a student account.");
            string token=classroom::str(result,"token");
            if(token.size()!=64||token.find_first_not_of("0123456789abcdef")!=string::npos) throw runtime_error("Invalid session token.");
            room.account=wide(classroom::str(result,"username"));
            room.api.token=token;
            roomList(false);return;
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
                titles.push_back(title);
            }
            room.library=library; room.items.swap(items);
            SendMessageW(get(RoomList),CB_RESETCONTENT,0,0);
            for(size_t i=0;i<titles.size();++i) item(RoomList,titles[i]);
            SendMessageW(get(RoomList),CB_SETCURSEL,0,0);
        } else if(room.action=="logout") room.clear();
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
            if(stage=="started" && result.get("remaining_ms").is<double>()) {
                ULONGLONG due=GetTickCount64()+classroom::number(result,"remaining_ms");
                if(!room.deadline || due<room.deadline) room.deadline=due;
            } else room.deadline=0;
            room.info=result;
            if(stage=="started"&&!room.complete()) room.message=L"Record up to 15 seconds. Each transcript is saved when you submit.";
        }
    } catch(const exception& e) {
        if(room.action=="logout" || string(e.what())=="Sign in again to continue.") room.clear();
        if(room.action=="save"||room.action=="finish"||room.action=="timeout") room.leave();
        room.message=wide(e.what());
    }
    sync();
}
void roomCommand(int id) {
    if(room.work.valid()) {
        if(id==RoomAction && room.recording && control.phase==Phase::Listening) control.submit=true;
        return;
    }
    if(room.expired()) {roomTimeout();return;}
    if(id==RoomBack) {
        if(room.inside()) {room.leave();roomList(false);}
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
        if(room.library) {
            control.reset();
            string target=classroom::str(room.items[index],"sentence");
            int speaker=number(VoiceA,0,903),volume=number(Volume,0,100);
            float speed=number(Speed,50,150)/100.f;
            roomStart("example",[this,target,speaker,volume,speed]() -> Json {
                play(speech->speak(target,speaker,speed),volume,control);return Json();
            });
            room.message=L"Playing example...";
        } else {
            room.path=L"/attempts/"+num(classroom::number(room.items[index],"id"));
            roomStart("enter",[this]() -> Json {return room.api.enter(room.path);});
        }
    } else if(room.stage()=="submitted") {room.leave();roomList(false);}
    else if(room.stage()=="received") roomStart("start",[this]() -> Json {return room.api.stage(room.path,"started");});
    else if(room.complete()) roomStart("finish",[this]() -> Json {return room.api.finish(room.path,room.stage());});
    else {
        control.reset();room.recording=true;
        roomStart("record",[this]() -> Json {
            Audio audio=Microphone().capture(control,15,true);
            if(control.cancel || audio.empty()) throw runtime_error("No speech captured. Record again.");
            return Json(speech->transcribe(audio));
        });
        room.message=L"Opening microphone...";
    }
}
