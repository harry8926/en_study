#pragma once
#include <string>
#ifdef _WIN32
#include "../licensing/license.h"
#include <sddl.h>
#endif

namespace practice {
class Model {
    std::string path;
#ifdef _WIN32
    std::wstring temporary;
    struct Cipher {
        BCRYPT_ALG_HANDLE alg;
        BCRYPT_KEY_HANDLE key;
        Cipher():alg(NULL),key(NULL) {}
        ~Cipher() {
            if(key) BCryptDestroyKey(key);
            if(alg) BCryptCloseAlgorithmProvider(alg,0);
        }
    };
    void decrypt(const std::wstring& name,unsigned slot) {
        using namespace licensing;
        KeyBundle keys;
        License().modelKeys(keys);
        HANDLE file=CreateFileW(name.c_str(),GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
        check(file!=INVALID_HANDLE_VALUE,"Cannot open encrypted model.");
        LARGE_INTEGER size;
        DWORD n=0;
        bool ok=GetFileSizeEx(file,&size) && size.QuadPart>33 && size.QuadPart<=256*1024*1024;
        try {
            if(ok) bytes.resize(size.LowPart);
        } catch(...) { CloseHandle(file); throw; }
        ok=ok && ReadFile(file,&bytes[0],size.LowPart,&n,NULL) && n==bytes.size();
        CloseHandle(file);
        check(ok && !memcmp(&bytes[0],"EPM1",4) && bytes[4]==slot && slot<4,"Invalid encrypted model.");
        Cipher c;
        check(!BCryptOpenAlgorithmProvider(&c.alg,BCRYPT_AES_ALGORITHM,NULL,0) &&
              !BCryptSetProperty(c.alg,BCRYPT_CHAINING_MODE,(PUCHAR)BCRYPT_CHAIN_MODE_GCM,sizeof(BCRYPT_CHAIN_MODE_GCM),0) &&
              !BCryptGenerateSymmetricKey(c.alg,&c.key,NULL,0,keys.bytes+32*slot,32,0),"AES-GCM unavailable.");
        BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO auth;
        BCRYPT_INIT_AUTH_MODE_INFO(auth);
        auth.pbAuthData=&bytes[0]; auth.cbAuthData=5;
        auth.pbNonce=&bytes[5]; auth.cbNonce=12;
        auth.pbTag=&bytes[17]; auth.cbTag=16;
        ULONG len=n-33,written=0;
        if(BCryptDecrypt(c.key,&bytes[33],len,&auth,NULL,0,&bytes[33],len,&written,0) || written!=len) {
            SecureZeroMemory(&bytes[0],bytes.size());
            throw std::runtime_error("Model authentication failed. Check the installed pack and license.");
        }
    }
public:
    licensing::Bytes bytes;
    Model(const char* plain,unsigned slot):path(plain) {
        std::wstring name(path.begin(),path.end());
        name+=L".enc";
        if(GetFileAttributesW(name.c_str())!=INVALID_FILE_ATTRIBUTES) decrypt(name,slot);
        else licensing::check(GetLastError()==ERROR_FILE_NOT_FOUND || GetLastError()==ERROR_PATH_NOT_FOUND,
                              "Cannot check encrypted model.");
    }
    ~Model() {
        if(!temporary.empty()) DeleteFileW(temporary.c_str());
        if(!bytes.empty()) SecureZeroMemory(&bytes[0],bytes.size());
    }
    // Sherpa's C API takes a path and loads the file synchronously.
    const char* file() {
        using namespace licensing;
        if(bytes.empty()) return path.c_str();
        wchar_t folder[MAX_PATH],name[40];
        DWORD length=GetTempPathW(MAX_PATH,folder);
        GUID guid;
        check(length && length<MAX_PATH && SUCCEEDED(CoCreateGuid(&guid)) && StringFromGUID2(guid,name,40),
              "Cannot create model filename.");
        std::wstring dest=std::wstring(folder)+name+L".onnx";
        PSECURITY_DESCRIPTOR acl=NULL;
        check(ConvertStringSecurityDescriptorToSecurityDescriptorW(L"D:P(A;;FA;;;OW)",SDDL_REVISION_1,&acl,NULL)!=0,
              "Cannot protect temporary model.");
        SECURITY_ATTRIBUTES sa={sizeof sa,acl,FALSE};
        HANDLE h=CreateFileW(dest.c_str(),GENERIC_WRITE,0,&sa,CREATE_NEW,FILE_ATTRIBUTE_TEMPORARY,NULL);
        LocalFree(acl);
        check(h!=INVALID_HANDLE_VALUE,"Cannot create temporary model.");
        temporary.swap(dest);
        DWORD n=0;
        BOOL ok=WriteFile(h,&bytes[33],DWORD(bytes.size()-33),&n,NULL);
        CloseHandle(h);
        check(ok && n==bytes.size()-33,"Cannot write temporary model.");
        SecureZeroMemory(&bytes[0],bytes.size());
        Bytes().swap(bytes);
        char utf8[MAX_PATH*4];
        check(WideCharToMultiByte(CP_UTF8,0,temporary.c_str(),-1,utf8,sizeof utf8,NULL,NULL)>0,"Invalid temporary path.");
        path=utf8;
        return path.c_str();
    }
#else
public:
    Model(const char* plain,unsigned):path(plain) {}
    const char* file() {return path.c_str();}
#endif
};
}
