#pragma once
#include "speech_messages.h"
#include "speech_values.h"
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
        check(file!=INVALID_HANDLE_VALUE,MESSAGE_CANNOT_OPEN_ENCRYPTED_MODEL);
        LARGE_INTEGER size;
        DWORD n=0;
        bool ok=GetFileSizeEx(file,&size) && size.QuadPart>MODEL_HEADER_BYTES && size.QuadPart<=MODEL_FILE_MAX_BYTES;
        try {
            if(ok) bytes.resize(size.LowPart);
        } catch(...) { CloseHandle(file); throw; }
        ok=ok && ReadFile(file,&bytes[0],size.LowPart,&n,NULL) && n==bytes.size();
        CloseHandle(file);
        check(ok && !memcmp(&bytes[0],MODEL_FILE_MARK,MODEL_MARK_BYTES) && bytes[MODEL_MARK_BYTES]==slot &&
              slot<MODEL_KEY_COUNT,
              MESSAGE_INVALID_ENCRYPTED_MODEL);
        Cipher c;
        check(!BCryptOpenAlgorithmProvider(&c.alg,BCRYPT_AES_ALGORITHM,NULL,0) &&
              !BCryptSetProperty(c.alg,BCRYPT_CHAINING_MODE,(PUCHAR)BCRYPT_CHAIN_MODE_GCM,sizeof(BCRYPT_CHAIN_MODE_GCM),0) &&
              !BCryptGenerateSymmetricKey(c.alg,&c.key,NULL,0,keys.bytes+MODEL_KEY_BYTES*slot,
                                          MODEL_KEY_BYTES,0),MESSAGE_AES_GCM_UNAVAILABLE);
        BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO auth;
        BCRYPT_INIT_AUTH_MODE_INFO(auth);
        auth.pbAuthData=&bytes[0]; auth.cbAuthData=MODEL_AUTH_BYTES;
        auth.pbNonce=&bytes[MODEL_NONCE_START]; auth.cbNonce=MODEL_NONCE_BYTES;
        auth.pbTag=&bytes[MODEL_TAG_START]; auth.cbTag=MODEL_TAG_BYTES;
        ULONG len=n-MODEL_HEADER_BYTES,written=0;
        if(BCryptDecrypt(c.key,&bytes[MODEL_HEADER_BYTES],len,&auth,NULL,0,&bytes[MODEL_HEADER_BYTES],len,
                         &written,0) || written!=len) {
            SecureZeroMemory(&bytes[0],bytes.size());
            throw std::runtime_error(MESSAGE_MODEL_CHECK_FAILED);
        }
    }
public:
    licensing::Bytes bytes;
    Model(const char* plain,unsigned slot):path(plain) {
        std::wstring name(path.begin(),path.end());
        name+=L".enc";
        if(GetFileAttributesW(name.c_str())!=INVALID_FILE_ATTRIBUTES) decrypt(name,slot);
        else licensing::check(GetLastError()==ERROR_FILE_NOT_FOUND || GetLastError()==ERROR_PATH_NOT_FOUND,
                              MESSAGE_CANNOT_CHECK_ENCRYPTED_MODEL);
    }
    ~Model() {
        if(!temporary.empty()) DeleteFileW(temporary.c_str());
        if(!bytes.empty()) SecureZeroMemory(&bytes[0],bytes.size());
    }
    // Sherpa's C API takes a path and loads the file synchronously.
    const char* file() {
        using namespace licensing;
        if(bytes.empty()) return path.c_str();
        wchar_t folder[MAX_PATH],name[MODEL_GUID_LETTERS];
        DWORD length=GetTempPathW(MAX_PATH,folder);
        GUID guid;
        check(length && length<MAX_PATH && SUCCEEDED(CoCreateGuid(&guid)) &&
              StringFromGUID2(guid,name,MODEL_GUID_LETTERS),
              MESSAGE_CANNOT_CREATE_MODEL_FILENAME);
        std::wstring dest=std::wstring(folder)+name+L".onnx";
        PSECURITY_DESCRIPTOR acl=NULL;
        check(ConvertStringSecurityDescriptorToSecurityDescriptorW(L"D:P(A;;FA;;;OW)",SDDL_REVISION_1,&acl,NULL)!=0,
              MESSAGE_CANNOT_PROTECT_TEMPORARY_MODEL);
        SECURITY_ATTRIBUTES sa={sizeof sa,acl,FALSE};
        HANDLE h=CreateFileW(dest.c_str(),GENERIC_WRITE,0,&sa,CREATE_NEW,FILE_ATTRIBUTE_TEMPORARY,NULL);
        LocalFree(acl);
        check(h!=INVALID_HANDLE_VALUE,MESSAGE_CANNOT_CREATE_TEMPORARY_MODEL);
        temporary.swap(dest);
        DWORD n=0;
        BOOL ok=WriteFile(h,&bytes[MODEL_HEADER_BYTES],DWORD(bytes.size()-MODEL_HEADER_BYTES),&n,NULL);
        CloseHandle(h);
        check(ok && n==bytes.size()-MODEL_HEADER_BYTES,MESSAGE_CANNOT_WRITE_TEMPORARY_MODEL);
        SecureZeroMemory(&bytes[0],bytes.size());
        Bytes().swap(bytes);
        char utf8[MAX_PATH*UTF8_MAX_BYTES_PER_LETTER];
        check(WideCharToMultiByte(CP_UTF8,0,temporary.c_str(),-1,utf8,sizeof utf8,NULL,NULL)>0,
              MESSAGE_INVALID_TEMPORARY_PATH);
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
