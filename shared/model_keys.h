#pragma once
#include "signature.h"
#include <bcrypt.h>
#include <ncrypt.h>

namespace licensing {
const DWORD BundleSize=4*32;
struct KeyBundle {
    BYTE bytes[SignatureSize];
    ~KeyBundle() { SecureZeroMemory(bytes,sizeof bytes); }
};
struct DeviceKey {
    NCRYPT_PROV_HANDLE provider;
    NCRYPT_KEY_HANDLE key;
    DeviceKey():provider(0),key(0) {}
    ~DeviceKey() {
        if(key) NCryptFreeObject(key);
        if(provider) NCryptFreeObject(provider);
    }
    void open(const std::wstring& id,bool create) {
        std::wstring name=L"EnglishPractice."+id;
        check(!NCryptOpenStorageProvider(&provider,MS_KEY_STORAGE_PROVIDER,0),"Cannot open Windows key storage.");
        SECURITY_STATUS status=NCryptOpenKey(provider,&key,name.c_str(),0,0);
        if(!status) return;
        check(create && status==NTE_BAD_KEYSET,"Missing installation key. Export a new model request.");
        DWORD bits=3072;
        check(!NCryptCreatePersistedKey(provider,&key,NCRYPT_RSA_ALGORITHM,name.c_str(),0,0) &&
              !NCryptSetProperty(key,NCRYPT_LENGTH_PROPERTY,(PBYTE)&bits,sizeof bits,0) &&
              !NCryptFinalizeKey(key,0),"Cannot create the installation key.");
    }
    void exportRequest(const std::wstring& id,const wchar_t* path) {
        open(id,true);
        DWORD n=0;
        check(!NCryptExportKey(key,0,BCRYPT_RSAPUBLIC_BLOB,NULL,NULL,0,&n,0),"Cannot size public key.");
        Bytes data(id.begin(),id.end());
        data.resize(32+n);
        check(!NCryptExportKey(key,0,BCRYPT_RSAPUBLIC_BLOB,NULL,&data[32],n,&n,0),"Cannot export public key.");
        createFile(path,data);
    }
    void unwrap(const std::wstring& id,Bytes& license,KeyBundle& bundle) {
        open(id,false);
        BCRYPT_OAEP_PADDING_INFO padding={BCRYPT_SHA256_ALGORITHM,NULL,0};
        DWORD n=0;
        check(license.size()==SignatureSize*2 &&
              !NCryptDecrypt(key,&license[SignatureSize],SignatureSize,&padding,bundle.bytes,sizeof bundle.bytes,&n,NCRYPT_PAD_OAEP_FLAG)
              && n==BundleSize,"Model license does not match this Windows account.");
    }
};
}
