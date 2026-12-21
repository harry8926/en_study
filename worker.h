#pragma once
#include <process.h>
#include <functional>
#include <stdexcept>
#include <string>

// One outstanding speech job. WaitForSingleObject synchronizes the result.
template<class T> class Worker {
    HANDLE handle;
    T result;
    std::string error;
    std::function<T()> task;
    Worker(const Worker&);
    Worker& operator=(const Worker&);
    static unsigned __stdcall run(void* context) {
        Worker* self=static_cast<Worker*>(context);
        try { self->result=self->task(); }
        catch(const std::exception& e) {self->error=e.what();}
        catch(...) {self->error="Speech processing failed.";}
        return 0;
    }
public:
    Worker():handle(NULL) {}
    ~Worker() {wait();}
    bool valid() const {return handle!=NULL;}
    void start(const std::function<T()>& fn) {
        if(valid()) throw std::runtime_error("Speech worker is busy.");
        error.clear();
        task=fn;
        handle=reinterpret_cast<HANDLE>(_beginthreadex(NULL,0,run,this,0,NULL));
        if(!handle) throw std::runtime_error("Cannot start speech worker.");
    }
    bool ready() const {return handle && WaitForSingleObject(handle,0)==WAIT_OBJECT_0;}
    void wait() {
        if(!handle) return;
        WaitForSingleObject(handle,INFINITE);
        CloseHandle(handle);
        handle=NULL;
        task=std::function<T()>();
    }
    T get() {
        wait();
        if(!error.empty()) throw std::runtime_error(error);
        return std::move(result);
    }
};
