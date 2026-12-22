#pragma once
#include <windows.h>
#include <wincrypt.h>
#include <string>
#include <vector>
#include <stdexcept>
#include <cstring>

namespace licensing {
typedef std::vector<BYTE> Bytes;
const DWORD SignatureSize=384;
inline void check(bool ok,const char* message) {
    if(!ok) throw std::runtime_error(message);
}
struct Crypto {
    HCRYPTPROV provider;
    HCRYPTKEY key;
    HCRYPTHASH hash;
    Crypto():provider(0),key(0),hash(0) {
        check(CryptAcquireContextW(&provider,NULL,NULL,PROV_RSA_AES,CRYPT_VERIFYCONTEXT)!=0,
              "Windows cryptography provider unavailable.");
    }
    ~Crypto() {
        if(hash) CryptDestroyHash(hash);
        if(key) CryptDestroyKey(key);
        if(provider) CryptReleaseContext(provider,0);
    }
    void import(const BYTE* blob,DWORD size) {
        check(CryptImportKey(provider,blob,size,0,0,&key)!=0,"Cannot import signing or verification key.");
    }
    void digest(const std::wstring& id,const BYTE* wrapped=NULL) {
        check(id.size()==32 && id.find_first_not_of(L"0123456789ABCDEF")==std::wstring::npos,
              "Use the 32-character uppercase installation ID from English Practice.");
        const std::string message=std::string(wrapped?"EnglishPractice/v1/models/":"EnglishPractice/v1/perpetual/")+std::string(id.begin(),id.end());
        check(CryptCreateHash(provider,CALG_SHA_256,0,0,&hash)!=0 &&
              CryptHashData(hash,reinterpret_cast<const BYTE*>(message.c_str()),DWORD(message.size()),0)!=0 &&
              (!wrapped || CryptHashData(hash,wrapped,SignatureSize,0)!=0),
              "Unable to hash the license.");
    }
private:
    Crypto(const Crypto&);
    Crypto& operator=(const Crypto&);
};
inline Bytes readFile(const wchar_t* path) {
    HANDLE h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    check(h!=INVALID_HANDLE_VALUE,"Cannot open the selected file.");
    BYTE data[8193];
    DWORD n=0;
    BOOL ok=ReadFile(h,data,sizeof data,&n,NULL);
    CloseHandle(h);
    check(ok && n>0 && n<sizeof data,"Invalid file size.");
    Bytes result(data,data+n);
    SecureZeroMemory(data,sizeof data);
    return result;
}
inline void createFile(const wchar_t* path,const Bytes& data) {
    HANDLE h=CreateFileW(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    check(h!=INVALID_HANDLE_VALUE,"Cannot create output. Choose a new filename in a writable folder.");
    DWORD n=0;
    BOOL ok=WriteFile(h,&data[0],DWORD(data.size()),&n,NULL);
    CloseHandle(h);
    if(!ok || n!=data.size()) {
        DeleteFileW(path);
        throw std::runtime_error("Cannot write output file.");
    }
}
}
