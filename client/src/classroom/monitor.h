// Included in App. Only the UI thread changes room state and the incident queue.
struct Monitor {
    Worker<Json> poll,send;
    Worker<int> devices;
    ULONGLONG nextPoll,nextScan,nextSend,retry;
    unsigned generation,pollGeneration,scanGeneration;
    int mask;
    bool offline,rejoin,error;
    ULONGLONG noticeUntil;
    wstring folder,alert;
    JsonList pending;
    size_t sending;
    Monitor():nextPoll(0),nextScan(0),nextSend(0),retry(0),generation(0),
        pollGeneration(0),scanGeneration(0),mask(-1),offline(false),rejoin(false),error(false),noticeUntil(0),sending(0) {}
} monitor;

bool testActive() const {return room.inside() && room.stage()!=TEST_STAGE_SUBMITTED;}
bool enteringAgain() const {
    return room.signedIn() && !room.inside() && !room.path.empty() && monitor.rejoin;
}
void resetMonitor() {
    ++monitor.generation;
    monitor.nextPoll=monitor.nextScan=monitor.retry=0;
    monitor.mask=-1;
    monitor.offline=monitor.rejoin=monitor.error=false;
    monitor.noticeUntil=0;
    monitor.alert.clear();
}
void loadIncidents(const wstring& folder) {
    monitor.folder=folder;
    ifstream in((folder+L"\\PendingTests.jsonl").c_str());
    string line;
    while(getline(in,line)) {
        Json j;
        if(!picojson::parse(j,line).empty() || !j.is<classroom::Object>()) continue;
        if(j.get("server").is<string>() && j.get("who").is<string>() && j.get("event").is<string>()
           && j.get("at").is<double>() && j.get("attempt").is<double>()) monitor.pending.push_back(j);
    }
}
void saveIncidents() {
    wstring file=monitor.folder+L"\\PendingTests.jsonl",tmp=file+L".tmp";
    ofstream out(tmp.c_str(),ios::trunc);
    for(size_t i=0;i<monitor.pending.size();++i) out<<monitor.pending[i].serialize()<<"\n";
    out.close();
    if(!out || !MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        monitor.alert=uiText(IDS_CANNOT_SAVE_INCIDENTS);
}
void incident(const string& code) {
    if(room.path.empty() || !room.signedIn()) return;
    classroom::Object event;
    event["server"]=Json(classroom::utf8(room.api.base));
    event["who"]=Json(classroom::utf8(room.account));
    event["attempt"]=Json(double(_wtoi(room.path.substr(room.path.rfind(L'/')+1).c_str())));
    event["event"]=Json(code);
    event["at"]=Json(double(room.serverMs?room.nowMs()/MS_PER_SECOND:time(NULL)));
    event["time"]=Json(classroom::utf8(displayTime(ULONGLONG(event["at"].get<double>()))));
    event["level"]=Json(string(code==INCIDENT_STUDENT_LEFT || code==INCIDENT_CONNECTION_RESTORED?"info":"error"));
    ofstream log((monitor.folder+L"\\TestClient.log").c_str(),ios::app);
    log<<Json(event).serialize()<<"\n";
    log.close();
    if(!log) monitor.alert=uiText(IDS_CANNOT_WRITE_TESTCLIENT_LOG);
    monitor.pending.push_back(Json(event));
    saveIncidents();
}
void sendIncidents(ULONGLONG tick) {
    if(monitor.send.ready()) {
        try {
            monitor.send.get();
            monitor.pending.erase(monitor.pending.begin()+monitor.sending);
            saveIncidents();
        } catch(const exception&) {monitor.nextSend=tick+INCIDENT_RETRY_MS;}
    }
    if(!room.signedIn() || monitor.send.valid() || tick<monitor.nextSend || monitor.pending.empty()) return;
    for(size_t i=0;i<monitor.pending.size();++i) {
        const Json& item=monitor.pending[i];
        if(classroom::str(item,"server")!=classroom::utf8(room.api.base) ||
           classroom::str(item,"who")!=classroom::utf8(room.account)) continue;
        classroom::Object b;
        b["event"]=item.get("event"); b["at"]=item.get("at");
        classroom::Api api=room.api;
        wstring url=L"/attempts/"+num(classroom::number(item,"attempt"))+L"/incidents";
        monitor.sending=i;
        monitor.send.start([api,url,b]() -> Json {return api.request(L"POST",url,b);});
        break;
    }
}
static bool transportFailure(const string& error) {
    return error.find("Cannot reach server")==0 || error.find("Connection interrupted")==0 ||
        error.find("Classroom server unavailable")==0 || error.find("Missing HTTP response")==0 ||
        error.find("Cannot initialize HTTP connection")==0;
}
void disconnected() {
    if(!monitor.offline) incident(INCIDENT_CONNECTION_LOST);
    monitor.offline=true;
    monitor.rejoin=true;
    monitor.noticeUntil=0;
    sync();
}
void roomMonitor() {
    ULONGLONG tick=GetTickCount64();
    sendIncidents(tick);
    if(monitor.devices.ready()) {
        try {
            int mask=monitor.devices.get();
            if(testActive() && monitor.scanGeneration==monitor.generation) {
                int lost=(monitor.mask<0?DEVICE_ALL:monitor.mask)&~mask;
                if(lost&DEVICE_MICROPHONE) incident(INCIDENT_MICROPHONE_LOST);
                if(lost&DEVICE_HEADPHONES) incident(INCIDENT_HEADPHONES_LOST);
                if(lost&DEVICE_CAMERA) incident(INCIDENT_CAMERA_LOST);
                if(mask!=monitor.mask) {
                    monitor.alert=mask==DEVICE_ALL?L"":uiText(IDS_DEVICES_MISSING);
                    if(!(mask&DEVICE_MICROPHONE)) monitor.alert+=uiText(IDS_MISSING_MICROPHONE);
                    if(!(mask&DEVICE_HEADPHONES)) monitor.alert+=uiText(IDS_MISSING_HEADPHONES);
                    if(!(mask&DEVICE_CAMERA)) monitor.alert+=uiText(IDS_MISSING_CAMERA);
                }
                monitor.mask=mask;
            }
        } catch(const exception&) {
            if(testActive()) {
                monitor.alert=uiText(IDS_DEVICE_CHECK_FAILED);
                monitor.mask=-1;
                incident(INCIDENT_DEVICE_CHECK_ERROR);
            }
        }
    }
    if(monitor.poll.ready()) {
        bool current=(testActive() || enteringAgain()) && monitor.pollGeneration==monitor.generation;
        try {
            Json snapshot=monitor.poll.get();
            if(current) {
                if(room.inside()) room.adjust(snapshot);
                if(monitor.offline) {
                    incident(INCIDENT_CONNECTION_RESTORED);
                    monitor.offline=false;
                    monitor.rejoin=true;
                }
                string stage=classroom::str(snapshot,"stage");
                if(!classroom::number(snapshot,"is_open") || stage==TEST_STAGE_SUBMITTED) {
                    monitor.rejoin=false;
                    if((!room.inside() || stage==TEST_STAGE_RECEIVED) && !room.work.valid()) {
                        room.leave();room.message=uiText(IDS_TEST_CLOSED_BY_TEACHER);sync();
                    } else if(stage!=TEST_STAGE_RECEIVED) room.deadline=tick;
                }
            }
        } catch(const exception& e) {
            if(current) {
                if(string(e.what())=="Sign in again to continue.") {
                    if(!room.work.valid()) {
                        incident(INCIDENT_REQUEST_ERROR);
                        room.clear();
                        resetMonitor();
                        monitor.error=true;
                        room.message=uiText(IDS_SESSION_EXPIRED);
                        sync();
                    }
                } else if(transportFailure(e.what())) disconnected();
                else if(!room.work.valid()) {
                    incident(INCIDENT_REQUEST_ERROR);
                    room.leave();
                    resetMonitor();
                    monitor.error=true;
                    room.message=uiText(IDS_TEST_UNAVAILABLE)+wide(e.what());
                    sync();
                }
            }
        }
    }
    if(!testActive() && !enteringAgain()) return;
    // Wait for an in-flight recording or save. Never restart an active microphone.
    if(monitor.rejoin && !monitor.offline && !room.expired() && !room.work.valid()) {
        const classroom::Api api=room.api;
        const wstring path=room.path;
        const int pending=room.retrySave?room.index():-1;
        const string answer=room.heard;
        const bool start=room.retryStart,finish=room.retryFinish;
        roomStart(ROOM_ACTION_RESUME,[api,path,pending,answer,start,finish]() -> Json {
            return classroom::rejoin(api,path,pending,answer,start,finish);
        });
    }
    if(testActive() && !monitor.devices.valid() && tick>=monitor.nextScan) {
        monitor.scanGeneration=monitor.generation;
        monitor.nextScan=tick+DEVICE_CHECK_INTERVAL_MS;
        monitor.devices.start(connectedTestDevices);
    }
    if(!monitor.poll.valid() && tick>=monitor.nextPoll) {
        monitor.pollGeneration=monitor.generation;
        monitor.nextPoll=tick+TEST_STATE_CHECK_INTERVAL_MS;
        classroom::Api api=room.api;
        wstring path=room.path+L"/clock";
        monitor.poll.start([api,path]() -> Json {return api.request(L"GET",path);});
    }
}
