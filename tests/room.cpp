// Integration check for a disposable assignment containing the first bicycle line.
// Run from stt-dev with the application DLLs on PATH. This submits a real result.
#include "../client/src/classroom/classroom.h"
#include "../client/src/speech/lesson.h"
#include <iostream>
#include <cstdlib>

int wmain(int argc,wchar_t** argv) {
    using namespace classroom;
    if(argc!=4 || !std::getenv("TEST_PASSWORD")) {
        std::cerr<<"Usage: room-test SERVER USER ATTEMPT_ID with TEST_PASSWORD set\n";
        return 2;
    }
    try {
        Api api;
        api.base=argv[1];
        Object login;
        login["username"]=Json(utf8(argv[2]));
        login["password"]=Json(string(std::getenv("TEST_PASSWORD")));
        api.token=str(api.request(L"POST",L"/login",login),"token");
        wstring path=wstring(L"/attempts/")+argv[3];
        Json info=api.enter(path);
        const List& lines=info.get("prompts").get<List>();
        if(lines.size()!=1 || lines[0].get<string>()!="Look at that bright red bicycle!")
            throw std::runtime_error("Expected the bicycle test.");
        if(str(info,"stage")=="received") info=api.stage(path,"started");
        if(str(info,"stage")=="started" && !number(info,"answered")) {
            practice::Speech speech;
            string heard=speech.transcribe(practice::loadWave(L"english/tests/bride.wav"));
            std::cout<<"Transcript: "<<heard<<std::endl;
            if(heard.empty()) throw std::runtime_error("Empty transcript");
            info=api.answer(path,0,heard);
        }
        Json result=api.finish(path,str(info,"stage"));
        if(str(result,"stage")!="submitted") throw std::runtime_error("No result");
        std::cout<<"Submitted: "<<number(result,"score")<<"/100\n";
        api.request(L"DELETE",L"/session");
        return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
}
