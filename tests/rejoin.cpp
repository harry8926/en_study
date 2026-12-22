// Exercise recovery decisions without a network or speech hardware.
#include "../client/include/picojson.h"
#include "../client/src/classroom/rejoin.h"
#include <cassert>
#include <iostream>

using namespace std;
typedef picojson::value Json;

struct Assignment {
    string state;
    int count;
    bool online;
    mutable int starts,saves,finishes;
    Assignment(string s,int n):state(s),count(n),online(true),starts(0),saves(0),finishes(0) {}
    Json enter(const wstring& path) const {
        assert(path==L"/attempts/42");
        if(!online) throw runtime_error("disconnected");
        picojson::object result;
        result["stage"]=Json(state);
        result["answered"]=Json(double(count));
        return Json(result);
    }
    Json stage(const wstring& path,const char* next) const {
        assert(state=="received" && string(next)=="started");
        ++starts;return enter(path);
    }
    Json answer(const wstring& path,int index,const string& response) const {
        assert(state=="started" && index==count && response=="my reply");
        ++saves;return enter(path);
    }
    Json finish(const wstring& path,const string& current) const {
        assert(current==state);
        ++finishes;return enter(path);
    }
};
int main() {
    const wstring path=L"/attempts/42";
    Assignment test("received",0);
    classroom::rejoin(test,path,-1,"",false,false);
    assert(test.starts==0);
    classroom::rejoin(test,path,-1,"",true,false);
    assert(test.starts==1);
    test.state="started";
    classroom::rejoin(test,path,-1,"",true,false);
    assert(test.starts==1);
    test.count=2;
    test.online=false;
    try {classroom::rejoin(test,path,2,"my reply",false,false);assert(false);}
    catch(const runtime_error&) {}
    assert(test.saves==0);
    test.online=true;
    classroom::rejoin(test,path,2,"my reply",false,false);
    assert(test.saves==1);
    test.count=3;
    classroom::rejoin(test,path,2,"my reply",false,false);
    assert(test.saves==1);
    classroom::rejoin(test,path,-1,"",false,true);
    test.state="ended";
    classroom::rejoin(test,path,-1,"",false,false);
    test.state="evaluating";
    classroom::rejoin(test,path,-1,"",false,false);
    test.state="submitted";
    classroom::rejoin(test,path,3,"my reply",false,true);
    assert(test.finishes==3 && test.saves==1);
    cout<<"Re-entry, pending start, answer retry, lost acknowledgement and submission recovery passed.\n";
}
