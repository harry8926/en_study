// Test room controls and asynchronous actions, included inside App.
// Positions and sizes are the UI_ROOM_ macros in ui_metrics.h.
#define ROOM_DEFAULT_SERVER L"http://127.0.0.1:18764"
#define ROOM_RETRY_DELAY_MS 3000        // wait before sending the result again
#define ROOM_RECONNECTED_NOTICE_MS 6000 // how long "Reconnected" stays visible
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
        if(data.get("deadline_ms").is<double>() && classroom::str(data,"stage")==TEST_STAGE_STARTED) {
            ULONGLONG end=ULONGLONG(data.get("deadline_ms").get<double>());
            ULONGLONG due=sampled+(end>serverMs?end-serverMs:0);
            if(!deadline || due<deadline) deadline=due;
        }
    }
    bool waiting() const {
        return inside() && stage()==TEST_STAGE_RECEIVED && info.get("start_at").is<double>() &&
            nowMs()/MS_PER_SECOND<ULONGLONG(classroom::number(info,"start_at"));
    }
    int lastSeconds;
    Room():reviewIndex(0),reviewing(false),visible(false),library(false),recording(false),deadline(0),serverMs(0),sampled(0),retrySave(false),retryStart(false),retryFinish(false),lastSeconds(-1) {}
    int remaining() const {
        ULONGLONG now=GetTickCount64();
        return deadline>now?int((deadline-now+MS_PER_SECOND-1)/MS_PER_SECOND):0;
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
    wstring text=uiText(IDS_TEST_STARTS_LABEL);
    text+=test.get("start_at").is<double>()?displayTime(classroom::number(test,"start_at")):
        test.get("started_at").is<double>()?displayTime(classroom::number(test,"started_at")):uiText(IDS_ON_START);
    if(test.get("end_at").is<double>()) text+=uiText(IDS_TEST_ENDS_LABEL)+displayTime(classroom::number(test,"end_at"));
    if(minutes) text+=L"    "+num(minutes)+uiText(IDS_MINUTES_SUFFIX);
    else if(!test.get("end_at").is<double>()) text+=uiText(IDS_NO_TIME_LIMIT_SUFFIX);
    return text;
}
wstring inputText(int id) const {
    wchar_t text[INPUT_BUFFER_LETTERS]={};
    GetWindowTextW(get(id),text,_countof(text));
    return text;
}
void serverSetting(bool write) {
    if(write) {
        wstring url=inputText(ServerUrl);
        if(room.api.base!=url) {room.clear();room.api.base=url;}
        WritePrivateProfileStringW(SETTINGS_SECTION,SETTING_SERVER,url.c_str(),ini.c_str());
    } else {
        wchar_t url[INPUT_BUFFER_LETTERS]={};
        GetPrivateProfileStringW(SETTINGS_SECTION,SETTING_SERVER,ROOM_DEFAULT_SERVER,url,_countof(url),ini.c_str());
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
        if(IS_RUSSIAN_LETTER(sentence[i])) return Language::Russian;
    return Language::English;
}
void drawRoomRole(HDC dc,int role,int x,int y,int size) {
    if(english()) drawVoice(dc,classroomVoice(role),x,y,size);
    else drawSpeaker(dc,role,x,y,size);
}
void roomLayout() {
    int w=span(),x=left;
    const int accountY=height-UI_NAME_ROW_BOTTOM+UI_TEXT_BOX_PADDING_Y;
    place(UserName,x+UI_NAME_FIELD_LEFT+UI_NAME_ROW_PADDING_X,accountY,
          UI_NAME_FIELD_WIDTH-2*UI_NAME_ROW_PADDING_X,UI_NAME_TEXT_HEIGHT);
    place(ServerUrl,x+UI_SERVER_FIELD_LEFT+UI_NAME_ROW_PADDING_X,accountY,
          w-UI_SERVER_FIELD_LEFT-2*UI_NAME_ROW_PADDING_X,UI_NAME_TEXT_HEIGHT);
    // The sign-in text boxes sit inside the frames drawn by paintRoom().
    const int loginX=UI_PANEL_PADDING+UI_ROOM_LOGIN_PADDING_X;
    const int loginHeight=UI_ROOM_LOGIN_FIELD_HEIGHT-2*UI_ROOM_LOGIN_PADDING_Y;
    place(StudentName,x+loginX,UI_ROOM_USERNAME_FIELD_TOP+UI_ROOM_LOGIN_PADDING_Y,w-2*loginX,loginHeight);
    place(StudentPass,x+loginX,UI_ROOM_PASSWORD_FIELD_TOP+UI_ROOM_LOGIN_PADDING_Y,w-2*loginX,loginHeight);
    place(RoomList,x+UI_PANEL_PADDING,UI_ROOM_LIST_TOP,w-2*UI_PANEL_PADDING,UI_ROOM_OPEN_LIST_HEIGHT);
    PLACE_BOTTOM_WIDE(RoomAction);
    PLACE_RIGHT(RoomDetails);
    PLACE_RIGHT(RoomPrevious);
    PLACE_RIGHT(RoomNext);
    place(RoomReport,x+UI_ROOM_RESULT_PADDING,UI_ROOM_REPORT_TOP,w-2*UI_ROOM_RESULT_PADDING,
          height-UI_ROOM_REPORT_TOP-UI_ROOM_REPORT_BOTTOM);
    PLACE_RIGHT(RoomBack);
    PLACE_LEFT(RoomLibrary);
    PLACE_LEFT(RoomRefresh);
    PLACE_LEFT(RoomPassword);
}
const wchar_t* roomCaption() const {
    if(room.work.valid()) return room.recording &&
        control.phase==Phase::Listening?uiText(IDS_SUBMIT_RECORDING):uiText(IDS_WORKING_ON_TEST);
    if(!room.signedIn()) return uiText(IDS_SIGN_IN);
    if(enteringAgain()) return uiText(IDS_RECONNECTING);
    if(!room.inside()) return room.library?uiText(IDS_HEAR_EXAMPLE):uiText(IDS_ENTER_TEST);
    if(room.stage()==TEST_STAGE_SUBMITTED) return uiText(IDS_RETURN_TO_TESTS);
    if(testActive() && (monitor.offline || monitor.rejoin)) return uiText(IDS_RECONNECTING);
    if(room.waiting()) return uiText(IDS_WAITING_FOR_START);
    if(room.retrySave) return uiText(IDS_RETRY_SAVING_ANSWER);
    if(room.stage()==TEST_STAGE_RECEIVED) return uiText(IDS_START_TEST);
    if(room.complete()) return uiText(IDS_END_EVALUATE_AND_SUBMIT);
    return uiText(IDS_RECORD_ANSWER);
}
void roomPage(bool idle) {
    bool busy=room.work.valid(),inside=room.inside(),login=!room.signedIn();
    bool lobby=!login && !inside && !enteringAgain();
    bool submitted=room.visible && !onLicense && room.stage()==TEST_STAGE_SUBMITTED;
    bool details=submitted && room.reviewing;
    show(RoomDetails,submitted);
    show(RoomPrevious,details); show(RoomNext,details); show(RoomReport,details);
    if(!inside && GetWindowTextLengthW(get(RoomReport))) SetWindowTextW(get(RoomReport),L"");
    if(submitted) {
        caption(RoomDetails,details?uiText(IDS_HIDE_DETAILS):uiText(IDS_SHOW_DETAILS));
        enable(RoomDetails,!busy);
        enable(RoomPrevious,!busy && room.reviewIndex>0);
        enable(RoomNext,!busy && room.reviewIndex+1<int(room.prompts().size()));
    }
    show(ServerUrl,editing&&!onLicense);
    show(UserName,editing&&!onLicense);
    show(TestRoom,true);
    enable(TestRoom,idle&&!busy&&entitlement.permits(language()));
    if(!room.visible || onLicense) {
        for(int i=StudentName;i<=RoomPassword;++i) show(i,false);
        return;
    }
    for(auto it=controls.begin();it!=controls.end();++it) {
        int id=it->first;
        if(id==Study||id==Talk||id==Options||id==LicensePage||id>=FirstUnit) {
            enable(id,!busy);
        } else if(id<TestRoom) show(id,false);
    }
    show(StudentName,login);show(StudentPass,login);
    show(RoomList,lobby&&!room.items.empty());
    show(RoomAction,true);show(RoomBack,!login);
    show(RoomLibrary,lobby);show(RoomRefresh,lobby);
    show(RoomPassword,lobby);
    for(int i=StudentName;i<=RoomPassword;++i)enable(i,!busy);
    caption(RoomBack,enteringAgain()?uiText(IDS_CANCEL_RETRY):inside?uiText(IDS_LEAVE_TEST):uiText(IDS_SIGN_OUT));
    caption(RoomLibrary,room.library?uiText(IDS_ASSIGNED_TESTS):uiText(IDS_STUDY_MATERIALS));
    caption(RoomAction,roomCaption());
    enable(RoomAction,busy?(room.recording&&control.phase==Phase::Listening&&!control.submit):
        !enteringAgain() && !(testActive() && (monitor.offline || monitor.rejoin)) && !room.waiting() && (!lobby||selected(RoomList)>=0));
}
void paintRoom(HDC dc) {
    int x=left,w=span();
    // Text inside the white panel, and the narrower margin of a submitted test.
    const int textX=x+UI_PANEL_PADDING,textWidth=w-2*UI_PANEL_PADDING;
    const int resultX=x+UI_ROOM_RESULT_PADDING,resultWidth=w-2*UI_ROOM_RESULT_PADDING;
    bool lost=(testActive() || enteringAgain()) && monitor.offline;
    label(dc,x,UI_ROOM_CAPTION_TOP,w,UI_ROOM_CAPTION_HEIGHT,
          lost?uiText(IDS_TEST_ROOM_OFFLINE_HEADING):uiText(IDS_TEST_ROOM_ONLINE_HEADING),smallFont,
            lost?amber:accent);
    label(dc,x,UI_ROOM_TITLE_TOP,w-UI_ROOM_TITLE_BUTTON_SPACE,UI_ROOM_TITLE_HEIGHT,
            room.inside()?wide(classroom::str(room.info,"title")):uiText(IDS_TEST_ROOM),title,ink);
    box(dc,x,UI_ROOM_PANEL_TOP,w,height-UI_ROOM_PANEL_TOP-UI_ROOM_PANEL_BOTTOM,UI_PANEL_CORNER,surface);
    if(!room.signedIn()) {
        label(dc,textX,UI_ROOM_SERVER_TOP,textWidth,UI_ROOM_SERVER_HEIGHT,room.api.base,normal,muted);
        label(dc,textX,UI_ROOM_USERNAME_FIELD_TOP-UI_ROOM_LOGIN_LABEL_ABOVE_FIELD,textWidth,
              UI_ROOM_LOGIN_LABEL_HEIGHT,uiText(IDS_USERNAME),bold,ink);
        label(dc,textX,UI_ROOM_PASSWORD_FIELD_TOP-UI_ROOM_LOGIN_LABEL_ABOVE_FIELD,textWidth,
              UI_ROOM_LOGIN_LABEL_HEIGHT,uiText(IDS_PASSWORD),bold,ink);
        field(dc,StudentName,textX,UI_ROOM_USERNAME_FIELD_TOP,textWidth,UI_ROOM_LOGIN_FIELD_HEIGHT);
        field(dc,StudentPass,textX,UI_ROOM_PASSWORD_FIELD_TOP,textWidth,UI_ROOM_LOGIN_FIELD_HEIGHT);
        label(dc,textX,UI_ROOM_LOGIN_HELP_TOP,textWidth,UI_ROOM_LOGIN_HELP_HEIGHT,
                uiText(IDS_SIGN_IN_HINT),normal,muted,true);
    } else if(enteringAgain()) {
        label(dc,textX,UI_ROOM_RECONNECT_TITLE_TOP,textWidth,UI_ROOM_RECONNECT_TITLE_HEIGHT,
              uiText(IDS_RECONNECTING_TO_YOUR_TEST),brand,ink);
        label(dc,textX,UI_ROOM_RECONNECT_HELP_TOP,textWidth,UI_ROOM_RECONNECT_HELP_HEIGHT,
                uiText(IDS_RECONNECT_HINT),normal,amber,true);
    } else if(!room.inside()) {
        label(dc,textX,UI_ROOM_LIST_HEADING_TOP,textWidth,UI_ROOM_LIST_HEADING_HEIGHT,
                accountName()+(room.library?uiText(IDS_STUDY_MATERIALS_TITLE):uiText(IDS_OPEN_TESTS_TITLE)),
                    brand,ink);
        int i=selected(RoomList);
        if(room.items.empty()) label(dc,textX,UI_ROOM_EMPTY_LIST_TOP,textWidth,UI_ROOM_EMPTY_LIST_HEIGHT,
                uiText(IDS_NO_TESTS_AVAILABLE),normal,muted);
        else if(!room.library && i>=0 && i<int(room.items.size())) {
            const Json& test=room.items[i];
            label(dc,textX,UI_ROOM_SCHEDULE_TOP,textWidth,UI_ROOM_SCHEDULE_HEIGHT,scheduleText(test),bold,accent);
            if(test.get("face_required").is<double>() && classroom::number(test,"face_required"))
                label(dc,textX,UI_ROOM_TEST_HELP_TOP,textWidth,UI_ROOM_TEST_HELP_HEIGHT,
                        uiText(IDS_FACE_CHECK_REQUIRED),normal,muted,true);
            else label(dc,textX,UI_ROOM_TEST_HELP_TOP,textWidth,UI_ROOM_TEST_HELP_HEIGHT,
                    uiText(IDS_SELECT_TEST_HINT),normal,muted,true);
        } else if(room.library && i>=0 && i<int(room.items.size())) {
            string sentence=classroom::str(room.items[i],"sentence");
            int role=promptRole(lessons.study,sentence,defaultRole());
            drawRoomRole(dc,role,px(textX),px(UI_ROOM_MATERIAL_AVATAR_TOP),px(UI_ROOM_MATERIAL_AVATAR_SIZE));
            label(dc,x+UI_ROOM_MATERIAL_TEXT_LEFT,UI_ROOM_MATERIAL_TEXT_TOP,
                    w-UI_ROOM_MATERIAL_TEXT_LEFT-UI_PANEL_PADDING,UI_ROOM_MATERIAL_TEXT_HEIGHT,wide(sentence),brand,ink,true);
            label(dc,textX,UI_ROOM_MATERIAL_NOTES_TOP,textWidth,
                    height-UI_ROOM_MATERIAL_NOTES_TOP-UI_ROOM_MATERIAL_NOTES_BOTTOM,
                    wide(classroom::str(room.items[i],"notes")),normal,muted,true);
        }
    } else if(room.stage()==TEST_STAGE_SUBMITTED) {
        int total=int(room.prompts().size());
        bool timeout=room.info.get("timed_out").is<bool>() && room.info.get("timed_out").get<bool>();
        label(dc,resultX,UI_ROOM_RESULT_CAPTION_TOP,resultWidth-UI_ROOM_DETAILS_BUTTON_SPACE,UI_ROOM_RESULT_CAPTION_HEIGHT,
                timeout?uiText(IDS_TIME_UP_SUBMITTED):uiText(IDS_SUBMITTED),smallFont,accent);
        label(dc,resultX,UI_ROOM_RESULT_SCORE_TOP,resultWidth-UI_ROOM_DETAILS_BUTTON_SPACE,UI_ROOM_RESULT_SCORE_HEIGHT,
                uiText(IDS_TEST_SCORE_LABEL)+num(classroom::number(room.info,"score"))+L" / 100",large,ink);
        if(room.reviewing) {
            label(dc,resultX,UI_ROOM_ANSWER_NUMBER_TOP,resultWidth-UI_ROOM_PREVIOUS_NEXT_SPACE,UI_ROOM_ANSWER_NUMBER_HEIGHT,
                    uiText(IDS_ANSWER_NUMBER)+num(room.reviewIndex+1)+uiText(IDS_NUMBER_OF_TOTAL)+num(total),brand,accent);
        } else {
            label(dc,resultX,UI_ROOM_SAVED_ANSWERS_TOP,resultWidth,UI_ROOM_SAVED_ANSWERS_HEIGHT,
                    accountName()+L"    /    "+num(room.index())+uiText(IDS_NUMBER_OF_TOTAL)+num(total)+uiText(IDS_ANSWERS_SAVED_SUFFIX),brand,ink);
            label(dc,resultX,UI_ROOM_RESULT_HELP_TOP,resultWidth,UI_ROOM_RESULT_HELP_HEIGHT,
                    !english()?uiText(IDS_SHOW_DETAILS_HINT):
                    uiText(IDS_SHOW_DETAILS_AND_SOUND_HINT),normal,muted,true);
            if(english()) label(dc,resultX,UI_ROOM_PRONUNCIATION_NOTE_TOP,resultWidth,UI_ROOM_PRONUNCIATION_NOTE_HEIGHT,
                    uiText(IDS_PRONUNCIATION_PRACTICE_ONLY),
                    normal,muted,true);
        }
    } else {
        int total=int(room.prompts().size());
        label(dc,textX,UI_ROOM_TEST_SCHEDULE_TOP,textWidth,UI_ROOM_TEST_LINE_HEIGHT,scheduleText(room.info),bold,ink);
        label(dc,textX,UI_ROOM_TEST_CLOCK_TOP,textWidth,UI_ROOM_TEST_LINE_HEIGHT,
              uiText(IDS_SERVER_TIME_LABEL)+displayTime(room.nowMs()/MS_PER_SECOND)+
              L"     "+accountName()+L"    "+num(room.index())+L" / "+num(total)+uiText(IDS_SAVED_SUFFIX),
                  normal,muted);
        int sec=room.remaining();
        wstring timer=room.deadline?
            uiText(IDS_TIME_LEFT_LABEL)+twoDigits(sec/SECONDS_PER_MINUTE)+L":"+twoDigits(sec%SECONDS_PER_MINUTE):
            room.waiting()?uiText(IDS_WAITING_FOR_SCHEDULED_START):room.stage()==TEST_STAGE_STARTED?uiText(IDS_NO_TIME_LIMIT):uiText(IDS_READY);
        bool showingPrompt=room.stage()==TEST_STAGE_STARTED && !room.complete();
        label(dc,textX,UI_ROOM_TIMER_TOP,showingPrompt?w-UI_PANEL_PADDING-UI_ROOM_TIMER_RIGHT:textWidth,UI_ROOM_TIMER_HEIGHT,timer,
                brand,accent);
        if(showingPrompt) {
            int role=promptRole(lessons.study,room.prompts()[room.index()].get<string>(),defaultRole());
            drawRoomRole(dc,role,px(x+w-UI_ROOM_SPEAKER_AVATAR_RIGHT),px(UI_ROOM_SPEAKER_AVATAR_TOP),
                    px(UI_ROOM_SPEAKER_AVATAR_SIZE));
            label(dc,x+w-UI_ROOM_SPEAKER_NAME_RIGHT,UI_ROOM_TIMER_TOP,UI_ROOM_SPEAKER_NAME_WIDTH,UI_ROOM_TIMER_HEIGHT,
                    wide(names[role]),bold,ink);
        }
        wstring prompt;
        if(room.stage()==TEST_STAGE_RECEIVED) prompt=uiText(IDS_TEST_RECEIVED);
        else if(room.complete()) prompt=uiText(IDS_ALL_ANSWERS_SAVED);
        else prompt=wide(room.prompts()[room.index()].get<string>());
        label(dc,textX,UI_ROOM_SENTENCE_TOP,textWidth,UI_ROOM_SENTENCE_HEIGHT,prompt,
                prompt.size()>UI_ROOM_LONG_SENTENCE_LETTERS?brand:large,ink,true);
        if(!room.heard.empty()) label(dc,textX,UI_ROOM_LAST_RESPONSE_TOP,textWidth,
                max(UI_ROOM_LAST_RESPONSE_MIN_HEIGHT,height-UI_ROOM_LAST_RESPONSE_TOP-UI_ROOM_LAST_RESPONSE_BOTTOM),
                uiText(IDS_LAST_RESPONSE_LABEL)+wide(room.heard),normal,muted,true);
    }
    if(testActive()) {
        wstring notice=lost?uiText(IDS_CONNECTION_LOST):
            monitor.rejoin?uiText(IDS_CONNECTED_RESTORING_YOUR_TEST):
            GetTickCount64()<monitor.noticeUntil?uiText(IDS_RECONNECTED):L"";
        if(!notice.empty()) label(dc,textX,height-UI_ROOM_CONNECTION_NOTICE_BOTTOM,textWidth,UI_ROOM_CONNECTION_NOTICE_HEIGHT,notice,bold,
                lost?amber:accent);
        if(!monitor.alert.empty()) label(dc,textX,height-UI_ROOM_ALERT_BOTTOM,textWidth,UI_ROOM_ALERT_HEIGHT,monitor.alert,bold,amber);
    }
    label(dc,x,height-UI_ROOM_MESSAGE_BOTTOM,w,UI_ROOM_MESSAGE_HEIGHT,room.message,normal,
            monitor.error?amber:muted,true);
}
void roomStart(const string& action,const function<Json()>& task) {
    monitor.error=false;
    room.action=action;room.message=action==ROOM_ACTION_FINISH?uiText(IDS_EVALUATING_AND_SUBMITTING):uiText(IDS_CONTACTING_SERVER);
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
    out<<uiText(IDS_ORIGINAL_LABEL)<<wide(prompt)<<L"\r\n";
    if(index>=room.index()) out<<uiText(IDS_NO_ANSWER_SUBMITTED);
    else if(!saved && local.transcript.empty() && local.audio.empty())
        out<<uiText(IDS_TRANSCRIPT_UNAVAILABLE);
    else {
        string heard=saved?classroom::str(*saved,"transcript"):local.transcript;
        bool matching=heard==local.transcript;
        bool pending=english() && matching && !local.audio.empty();
        Report report=matching?local.phones:Report();
        report.compare(prompt,heard);
        Mistakes mistakes;
        collect(mistakes,report,-1);
        bool han=language()==Language::Mandarin;
        out<<uiText(IDS_RECOGNIZED_LABEL)<<(heard.empty()?wstring(uiText(IDS_NO_WORDS_RECOGNIZED)):wide(heard))
           <<(han?uiText(IDS_ANSWER_CHARACTER_MATCH):uiText(IDS_ANSWER_WORD_MATCH))<<(saved?classroom::number(*saved,"score"):rounded(report.match))
           <<(han?uiText(IDS_ANSWER_CHARACTER_MISTAKES):uiText(IDS_ANSWER_WORD_MISTAKES))<<mistakes.words.size()<<L"\r\n";
        for(size_t i=0;i<mistakes.words.size();++i) out<<mistakes.words[i]<<L"\r\n";
        if(english()) out<<uiText(IDS_ANSWER_PRONUNCIATION);
        if(!english()) out<<uiText(IDS_SOUND_SCORES_ENGLISH_ONLY);
        else if(pending) out<<uiText(IDS_ANALYZING_SOUNDS);
        else if(!mistakes.assessed) out<<uiText(IDS_SOUND_SCORES_UNAVAILABLE);
        else {
            out<<rounded(report.pronunciation)<<uiText(IDS_ANSWER_FLAGS)<<mistakes.phones.size()<<L"\r\n";
            for(size_t i=0;i<mistakes.phones.size();++i) out<<mistakes.phones[i]<<L"\r\n";
            if(!report.heardPhones.empty()) out<<uiText(IDS_DETECTED_IPA_LABEL)<<wide(report.heardPhones)<<L"\r\n";
            out<<uiText(IDS_LOW_SOUNDS_FLAGGED);
        }
        if(pending) {
            roomStart(ROOM_ACTION_CHECK_PRONUNCIATION,[this,index,prompt]() -> Json {
                Room::Answer& answer=room.answers.at(index);
                Audio clip;
                clip.swap(answer.audio);
                try {answer.phones=speech->assessPhones(prompt,clip);}
                catch(const exception&) {return Json(false);}
                return Json(true);
            });
            room.message=uiText(IDS_CHECKING_PRONUNCIATION);
        }
    }
    SetWindowTextW(get(RoomReport),out.str().c_str());
    SendMessageW(get(RoomReport),EM_SETSEL,0,0);
    SendMessageW(get(RoomReport),WM_VSCROLL,SB_TOP,0);
    if(!room.work.valid()) room.message=english()?uiText(IDS_PRONUNCIATION_NOT_IN_SCORE):uiText(IDS_REVIEW_ANSWERS);
    sync();
}
void roomList(bool library) {
    roomStart(library?ROOM_ACTION_LIST_MATERIALS:ROOM_ACTION_LIST_TESTS,[this,library]() -> Json {
        return room.api.request(L"GET",library?L"/materials":L"/tests");
    });
}
void roomTimeout() {
    monitor.retry=GetTickCount64()+ROOM_RETRY_DELAY_MS;
    room.retrySave=false;
    roomStart(ROOM_ACTION_TIME_UP,[this]() -> Json {return room.api.request(L"POST",room.path+L"/result");});
    room.message=uiText(IDS_TEST_ENDED);
}
void roomClock() {
    int seconds=int(room.nowMs()/MS_PER_SECOND);
    if(seconds!=room.lastSeconds) {
        room.lastSeconds=seconds;
        if(!room.work.valid() && room.stage()==TEST_STAGE_RECEIVED) {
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
            room.message=listening?uiText(IDS_LISTENING_LABEL)+num(control.seconds.load())+uiText(IDS_SECONDS_LEFT_SUFFIX):uiText(IDS_PROCESSING_YOUR_ANSWER);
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
        if(room.action==ROOM_ACTION_CHECK_PRONUNCIATION) {
            showRoomAnswer();
            return;
        }
        if(room.action==ROOM_ACTION_SIGN_IN) {
            if(classroom::str(result,"role")!="student") throw runtime_error("Use a student account.");
            string token=classroom::str(result,"token");
            if(token.size()!=SESSION_TOKEN_LETTERS||
               token.find_first_not_of("0123456789abcdef")!=string::npos) throw runtime_error("Invalid session token.");
            room.account=wide(classroom::str(result,"username"));
            room.api.token=token;
            roomList(false);return;
        } else if(room.action==ROOM_ACTION_CHECK_FACE) {
            roomStart(ROOM_ACTION_ENTER,[this]() -> Json {return room.api.enter(room.path);});
            room.message=uiText(IDS_FACE_VERIFIED_ENTERING_TEST);
            return;
        } else if(room.action==ROOM_ACTION_LIST_TESTS||room.action==ROOM_ACTION_LIST_MATERIALS) {
            JsonList items=result.get<JsonList>();
            bool library=room.action==ROOM_ACTION_LIST_MATERIALS;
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
                    title+=L"   /   "+num(count)+(count==1?uiText(IDS_ONE_LINE_SUFFIX):uiText(IDS_LINES_SUFFIX))+wide(classroom::str(items[i],"stage"));
                }
                title=L"["+licensing::languageNames(BYTE(1<<roomLanguage(items[i],library)))+L"]   "+title;
                titles.push_back(title);
            }
            room.library=library; room.items.swap(items);
            SendMessageW(get(RoomList),CB_RESETCONTENT,0,0);
            for(size_t i=0;i<titles.size();++i) item(RoomList,titles[i]);
            SendMessageW(get(RoomList),CB_SETCURSEL,0,0);
        } else if(room.action==ROOM_ACTION_SIGN_OUT) room.clear();
        else if(room.action==ROOM_ACTION_CHANGE_PASSWORD) room.message=uiText(IDS_PASSWORD_CHANGED);
        else if(room.action==ROOM_ACTION_RECORD) {
            room.heard=result.get<string>();
            int index=room.index();
            roomStart(ROOM_ACTION_SAVE_ANSWER,
                      [this,index]() -> Json {return room.api.answer(room.path,index,room.heard);});
            return;
        } else if(room.action!=ROOM_ACTION_PLAY_EXAMPLE) {
            classroom::str(result,"title");
            string stage=classroom::str(result,"stage");
            const JsonList& prompts=result.get("prompts").get<JsonList>();
            if(prompts.empty() || classroom::number(result,"answered")>int(prompts.size()))
                throw runtime_error("Invalid answer count.");
            for(size_t i=0;i<prompts.size();++i) prompts[i].get<string>();
            if(stage==TEST_STAGE_SUBMITTED) classroom::number(result,"score");
            room.adjust(result);
            if(stage!=TEST_STAGE_STARTED) room.deadline=0;
            room.retrySave=room.retryStart=room.retryFinish=false;
            room.info=result;
            if(room.action==ROOM_ACTION_RESUME || stage==TEST_STAGE_SUBMITTED) {
                if(monitor.offline) incident(INCIDENT_CONNECTION_RESTORED);
                monitor.offline=monitor.rejoin=false;
                if(room.action==ROOM_ACTION_RESUME) monitor.noticeUntil=GetTickCount64()+ROOM_RECONNECTED_NOTICE_MS;
            }
            if(stage==TEST_STAGE_STARTED&&!room.complete()) room.message=uiText(IDS_RECORD_UP_TO)+num(RECORDING_MAX_SECONDS)+uiText(IDS_SECONDS_AND_TRANSCRIPT_SAVED);
        }
    } catch(const exception& e) {
        if(!room.path.empty())
            incident(room.action==ROOM_ACTION_SAVE_ANSWER?INCIDENT_SAVE_ERROR:
                     room.action==ROOM_ACTION_RECORD?INCIDENT_RECORD_ERROR:
                     room.action==ROOM_ACTION_FINISH||room.action==ROOM_ACTION_TIME_UP?INCIDENT_SUBMIT_ERROR:
                     INCIDENT_REQUEST_ERROR);
        monitor.error=true;
        const string failure=e.what();
        if(room.action==ROOM_ACTION_SIGN_OUT || failure=="Sign in again to continue.") room.clear();
        if((testActive() || room.action==ROOM_ACTION_ENTER || enteringAgain()) && room.action!=ROOM_ACTION_RECORD &&
           room.signedIn() && transportFailure(failure)) {
            if(room.action==ROOM_ACTION_START) room.retryStart=true;
            if(room.action==ROOM_ACTION_FINISH) room.retryFinish=true;
            disconnected();
        } else if(room.action==ROOM_ACTION_RESUME || room.action==ROOM_ACTION_ENTER) {
            if(!room.inside()) room.leave();
            monitor.rejoin=monitor.offline=false;
        }
        if(room.action==ROOM_ACTION_CHECK_FACE) room.leave();
        if(room.action==ROOM_ACTION_SAVE_ANSWER && testActive()) room.retrySave=true;
        if(room.action==ROOM_ACTION_TIME_UP) monitor.retry=GetTickCount64()+ROOM_RETRY_DELAY_MS;
        room.message=
            room.action==ROOM_ACTION_SAVE_ANSWER?uiText(IDS_ANSWER_NOT_CONFIRMED):
            room.action==ROOM_ACTION_RECORD?uiText(IDS_RECORDING_FAILED):
            room.action==ROOM_ACTION_TIME_UP || room.action==ROOM_ACTION_FINISH?uiText(IDS_SUBMISSION_NOT_CONFIRMED):
            room.action==ROOM_ACTION_RESUME?uiText(IDS_UNABLE_TO_RESUME):L"";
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
            roomStart(ROOM_ACTION_CHANGE_PASSWORD,
                      [this,body]() -> Json {return room.api.request(L"PUT",L"/password",body);});
        return;
    }
    if(id>=RoomDetails && id<=RoomNext && room.stage()==TEST_STAGE_SUBMITTED) {
        if(id==RoomDetails) room.reviewing=!room.reviewing;
        else room.reviewIndex=bounded(room.reviewIndex+(id==RoomNext?1:-1),0,int(room.prompts().size())-1);
        if(room.reviewing) showRoomAnswer();
        else {room.message.clear();sync();}
        return;
    }
    if(id==RoomBack) {
        if(room.inside()) {if(testActive()) incident(INCIDENT_STUDENT_LEFT);room.leave();roomList(false);}
        else roomStart(ROOM_ACTION_SIGN_OUT,[this]() -> Json {return room.api.request(L"DELETE",L"/session");});
        return;
    }
    if(id==RoomLibrary||id==RoomRefresh) {roomList(id==RoomLibrary?!room.library:room.library);return;}
    if(id!=RoomAction)return;
    if(!room.signedIn()) {
        classroom::Object body;
        body["username"]=Json(classroom::utf8(inputText(StudentName)));
        body["password"]=Json(classroom::utf8(inputText(StudentPass)));
        SetWindowTextW(get(StudentPass),L"");
        roomStart(ROOM_ACTION_SIGN_IN,[this,body]() -> Json {return room.api.request(L"POST",L"/login",body);});
    } else if(!room.inside()) {
        int index=selected(RoomList);
        if(index<0||index>=int(room.items.size()))return;
        Language::Value targetLanguage=roomLanguage(room.items[index],room.library);
        if(targetLanguage!=language()) {
            wstring name=licensing::languageNames(BYTE(1<<targetLanguage));
            room.message=entitlement.permits(targetLanguage)?uiText(IDS_CHOOSE_HOME_AND_SELECT)+name+uiText(IDS_THEN_RETURN_TO_TEST_ROOM):uiText(IDS_LICENSE_DOES_NOT_INCLUDE)+name+L".";
            sync();return;
        }
        if(room.library) {
            control.reset();
            string target=classroom::str(room.items[index],"sentence");
            int role=promptRole(lessons.study,target,defaultRole());
            int speaker=english()?classroomVoice(role):max(0,selected(VoiceA+role)),
                volume=number(Volume,0,VOLUME_MAX_PERCENT);
            float speed=number(Speed,SPEED_MIN_PERCENT,SPEED_MAX_PERCENT)/100.f;
            roomStart(ROOM_ACTION_PLAY_EXAMPLE,[this,target,speaker,volume,speed,targetLanguage]() -> Json {
                play(speech->speak(target,speaker,speed,targetLanguage),volume,control);return Json();
            });
            room.message=uiText(IDS_PLAYING_EXAMPLE);
        } else {
            resetMonitor();
            const Json& selectedTest=room.items[index];
            room.path=L"/attempts/"+num(classroom::number(selectedTest,"id"));
            if(selectedTest.get("face_required").is<double>() && classroom::number(selectedTest,"face_required")) {
                string jpeg;
                if(!captureFace(window,jpeg)) {
                    room.leave();room.message=uiText(IDS_FACE_CHECK_CANCELLED);sync();return;
                }
                roomStart(ROOM_ACTION_CHECK_FACE,[this,jpeg]() -> Json {
                    classroom::Object body;body["photo"]=Json(jpeg);
                    return room.api.request(L"POST",room.path+L"/face",body);
                });
                room.message=uiText(IDS_COMPARING_PHOTO);
                return;
            }
            roomStart(ROOM_ACTION_ENTER,[this]() -> Json {return room.api.enter(room.path);});
        }
    } else if(room.stage()==TEST_STAGE_SUBMITTED) {room.leave();roomList(false);}
    else if(room.stage()==TEST_STAGE_RECEIVED) {
        if(!room.waiting() && checkDevices(window,true) && room.inside() && !room.work.valid() &&
           !monitor.offline && !monitor.rejoin) roomStart(ROOM_ACTION_START,
                                                          [this]() -> Json {return room.api.stage(room.path,
                                                              TEST_STAGE_STARTED);});
    }
    else if(room.retrySave) {
        int index=room.index();
        roomStart(ROOM_ACTION_SAVE_ANSWER,
                  [this,index]() -> Json {return room.api.answer(room.path,index,room.heard);});
    }
    else if(room.complete()) roomStart(ROOM_ACTION_FINISH,
                                       [this]() -> Json {return room.api.finish(room.path,room.stage());});
    else {
        control.reset();room.recording=true;
        int index=room.index();
        Language::Value lang=language();
        roomStart(ROOM_ACTION_RECORD,[this,index,lang]() -> Json {
            Audio audio=Microphone().capture(control,RECORDING_MAX_SECONDS,true);
            if(control.cancel || audio.empty()) throw runtime_error("No speech captured. Record again.");
            string transcript=speech->transcribe(audio,lang);
            Room::Answer& answer=room.answers[index];
            answer.transcript=transcript;
            if(lang==Language::English) answer.audio.swap(audio);
            return Json(transcript);
        });
        room.message=uiText(IDS_OPENING_TEST_MICROPHONE);
    }
}
