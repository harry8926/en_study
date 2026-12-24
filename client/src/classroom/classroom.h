#pragma once
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <windows.h>
#include <winhttp.h>
#include <stdexcept>
#include <sstream>
#include <string>
#define PICOJSON_USE_RVALUE_REFERENCE 0
#define PICOJSON_ASSERT(x) do {if(!(x)) throw std::runtime_error("Invalid JSON response.");} while(0)
#include "../../include/picojson.h"
#include "../app_values.h"
#include "rejoin.h"
namespace classroom {
using std::string;
using std::wstring;
typedef picojson::value Json;
typedef picojson::object Object;
typedef picojson::array List;

inline string utf8(const wstring& s) {
    if(s.empty()) return string();
    int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.c_str(),int(s.size()),NULL,0,NULL,NULL);
    if(!n) throw std::runtime_error("Invalid text.");
    string out(n,' ');
    WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,s.c_str(),int(s.size()),&out[0],n,NULL,NULL);
    return out;
}
inline string str(const Json& j,const string& name) {return j.get(name).get<string>();}
inline int number(const Json& j,const string& name) {
    double n=j.get(name).get<double>();
    if(!(n>=0 && n<=SERVER_NUMBER_MAX) || n!=int(n)) throw std::runtime_error("Invalid number from server.");
    return int(n);
}
struct Handle {
    HINTERNET h;
    explicit Handle(HINTERNET handle):h(handle) {
        if(!h) throw std::runtime_error("Cannot initialize HTTP connection.");
    }
    ~Handle(){WinHttpCloseHandle(h);}
private:
    Handle(const Handle&);
    Handle& operator=(const Handle&);
};
struct Api {
    wstring base;
    string token;
    Json request(const wchar_t* verb,const wstring& path,const Object& body=Object()) const {
        URL_COMPONENTS url={};
        url.dwStructSize=sizeof url;
        url.dwHostNameLength=url.dwUrlPathLength=url.dwExtraInfoLength=DWORD(-1);
        url.dwUserNameLength=url.dwPasswordLength=DWORD(-1);
        if(!WinHttpCrackUrl(base.c_str(),0,0,&url)||!url.dwHostNameLength||url.dwExtraInfoLength||
           url.dwUserNameLength||url.dwPasswordLength||
           (url.dwUrlPathLength && wstring(url.lpszUrlPath,url.dwUrlPathLength)!=L"/"))
            throw std::runtime_error("In Settings enter a server origin, e.g. https://school.example.org");
        wstring host(url.lpszHostName,url.dwHostNameLength);
        bool secure=url.nScheme==INTERNET_SCHEME_HTTPS;
        if(!secure && (url.nScheme!=INTERNET_SCHEME_HTTP || (host!=L"127.0.0.1" && host!=L"localhost")))
            throw std::runtime_error("Use HTTPS for remote servers. HTTP is allowed only on localhost.");
        Handle session(WinHttpOpen(L"EnglishPractice/1.3",WINHTTP_ACCESS_TYPE_NO_PROXY,NULL,NULL,0));
        bool monitor=path.find(L"/clock")!=wstring::npos || path.find(L"/incidents")!=wstring::npos;
        if(monitor) WinHttpSetTimeouts(session.h,MONITOR_CONNECT_TIMEOUT_MS,MONITOR_CONNECT_TIMEOUT_MS,
                                       MONITOR_CONNECT_TIMEOUT_MS,MONITOR_ANSWER_TIMEOUT_MS);
        else WinHttpSetTimeouts(session.h,SERVER_CONNECT_TIMEOUT_MS,SERVER_CONNECT_TIMEOUT_MS,
                                SERVER_SEND_TIMEOUT_MS,SERVER_ANSWER_TIMEOUT_MS);
        Handle connection(WinHttpConnect(session.h,host.c_str(),url.nPort,0));
        Handle req(WinHttpOpenRequest(connection.h,verb,(L"/api"+path).c_str(),NULL,NULL,NULL,
                                      secure?WINHTTP_FLAG_SECURE:0));
        DWORD disable=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES;
        if(!WinHttpSetOption(req.h,WINHTTP_OPTION_DISABLE_FEATURE,&disable,sizeof disable))
            throw std::runtime_error("Unable to configure HTTP request.");
        wstring headers=L"Content-Type: application/json\r\nAccept: application/json\r\n";
        if(!token.empty()) headers+=L"Authorization: Bearer "+wstring(token.begin(),token.end())+L"\r\n";
        string data=(wstring(verb)==L"GET"||wstring(verb)==L"DELETE")?"":Json(body).serialize();
        if(!WinHttpSendRequest(req.h,headers.c_str(),DWORD(-1),data.empty()?NULL:&data[0],DWORD(data.size()),DWORD(data.size()),0)
            ||!WinHttpReceiveResponse(req.h,NULL)) throw std::runtime_error("Cannot reach server. Check the URL, network and certificate.");
        DWORD status=0,len=sizeof status;
        if(!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,NULL,&status,&len,NULL))
            throw std::runtime_error("Missing HTTP response status.");
        string response;
        for(;;) {
            char buffer[SERVER_READ_BUFFER_BYTES];DWORD n=0;
            if(!WinHttpReadData(req.h,buffer,sizeof buffer,&n)) throw std::runtime_error("Connection interrupted during download.");
            if(!n) break;
            if(response.size()+n>SERVER_ANSWER_MAX_BYTES) throw std::runtime_error("Response too large.");
            response.append(buffer,n);
        }
        if(status==HTTP_STATUS_DENIED && !token.empty()) throw std::runtime_error("Sign in again to continue.");
        if(status>=HTTP_STATUS_SERVER_ERROR ||
           status==HTTP_STATUS_REQUEST_TIMEOUT) throw std::runtime_error("Classroom server unavailable.");
        Json result;
        if(!picojson::parse(result,response).empty()) throw std::runtime_error("Expected a JSON response from English Practice.");
        if(status!=HTTP_STATUS_OK) throw std::runtime_error(str(result,"error"));
        return result;
    }
    Json stage(const wstring& path,const char* next) const {
        Object b;b["stage"]=Json(string(next));return request(L"POST",path+L"/status",b);
    }
    Json enter(const wstring& path) const {
        Json info=request(L"POST",path+L"/enter");
        const List& lines=info.get("prompts").get<List>();
        if(lines.empty()||lines.size()>TEST_MAX_SENTENCES) throw std::runtime_error("Invalid test length.");
        for(size_t i=0;i<lines.size();++i) lines[i].get<string>();
        return str(info,"stage")==TEST_STAGE_ENTERED?stage(path,TEST_STAGE_RECEIVED):info;
    }
    Json answer(const wstring& path,int index,const string& transcript) const {
        Object b;b["index"]=Json(double(index));b["transcript"]=Json(transcript);
        return request(L"PUT",path+L"/answers",b);
    }
    Json finish(const wstring& path,const string& current) const {
        if(current==TEST_STAGE_STARTED) stage(path,TEST_STAGE_ENDED);
        if(current!=TEST_STAGE_EVALUATING) stage(path,TEST_STAGE_EVALUATING);
        return request(L"POST",path+L"/result");
    }
};
}
