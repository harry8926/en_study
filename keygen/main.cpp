#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include "../shared/model_keys.h"
#include <iostream>
#include <sstream>
using namespace licensing;

static Bytes exportBlob(Crypto& crypto,DWORD type) {
    DWORD n=0;
    check(CryptExportKey(crypto.key,0,type,0,NULL,&n)!=0,"Cannot size key.");
    Bytes blob(n);
    check(CryptExportKey(crypto.key,0,type,0,&blob[0],&n)!=0,"Cannot export key.");
    return blob;
}
static void initialize(const wchar_t* secret,const wchar_t* header) {
    Crypto crypto;
    check(CryptGenKey(crypto.provider,AT_SIGNATURE,(3072u<<16)|CRYPT_EXPORTABLE,&crypto.key)!=0,
          "Cannot generate RSA key.");
    Bytes pub=exportBlob(crypto,PUBLICKEYBLOB);
    std::ostringstream s;
    s<<"#pragma once\nstatic const unsigned char issuerKey[]={\n";
    for(size_t i=0;i<pub.size();++i) s<<unsigned(pub[i])<<","<<(i%16==15?"\n":" ");
    s<<"\n};\n";
    std::string source=s.str();
    Bytes key=exportBlob(crypto,PRIVATEKEYBLOB);
    createFile(secret,key);
    SecureZeroMemory(&key[0],key.size());
    createFile(header,Bytes(source.begin(),source.end()));
    std::cout<<"Keep the private key offline. Rebuild the app with the matching public header.\n";
}
static BYTE parseLanguages(std::wstring text) {
    BYTE mask=0;
    for(size_t i=0;i<text.size();++i)
        if(text[i]>=L'A' && text[i]<=L'Z') text[i]+=L'a'-L'A';
    for(size_t pos=0;;) {
        size_t end=text.find(L',',pos);
        std::wstring code=text.substr(pos,end-pos);
        int bit=code==L"en"?1:code==L"ru"?2:(code==L"ch"||code==L"zh")?4:0;
        check(bit && !(mask&bit),"Use unique comma-separated languages: en,ru,ch (zh also means Chinese).");
        mask|=bit;
        if(end==std::wstring::npos) return mask;
        pos=end+1;
    }
}
static void issue(const wchar_t* secret,const wchar_t* id,const wchar_t* output,BYTE mask,const BYTE* wrapped=NULL) {
    Bytes blob=readFile(secret);
    check(blob[0]==PRIVATEKEYBLOB,"A private key is required.");
    Crypto crypto;
    crypto.import(&blob[0],DWORD(blob.size()));
    SecureZeroMemory(&blob[0],blob.size());
    crypto.digest(id,wrapped,mask);
    DWORD n=SignatureSize;
    Bytes signature(n);
    check(CryptSignHashW(crypto.hash,AT_SIGNATURE,NULL,0,&signature[0],&n)!=0 && n==SignatureSize,
          "Cannot sign with this key. Use a 3072-bit RSA signing key.");
    if(wrapped) signature.insert(signature.end(),wrapped,wrapped+SignatureSize);
    signature.push_back(mask);
    createFile(output,signature);
    std::wcout<<L"Created perpetual license for "<<id<<L" ("<<languageNames(mask)<<L").\n";
}
static void issueModels(const wchar_t* secret,const wchar_t* request,const wchar_t* bundle,const wchar_t* output,BYTE mask) {
    check((mask&1)!=0,"Only English uses encrypted models. Use issue without English.");
    Bytes req=readFile(request);
    check(req.size()>32+sizeof(BCRYPT_RSAKEY_BLOB),"Invalid request.");
    std::wstring id(req.begin(),req.begin()+32);
    BCRYPT_RSAKEY_BLOB header;
    memcpy(&header,&req[32],sizeof header);
    check(header.Magic==BCRYPT_RSAPUBLIC_MAGIC && header.BitLength==3072 &&
          header.cbModulus==SignatureSize && header.cbPublicExp<=4 &&
          req.size()==32+sizeof header+header.cbPublicExp+SignatureSize,"Invalid public key.");
    BCRYPT_ALG_HANDLE alg=NULL;
    BCRYPT_KEY_HANDLE key=NULL;
    check(!BCryptOpenAlgorithmProvider(&alg,BCRYPT_RSA_ALGORITHM,NULL,0),"RSA unavailable.");
    NTSTATUS status=BCryptImportKeyPair(alg,NULL,BCRYPT_RSAPUBLIC_BLOB,&key,&req[32],ULONG(req.size()-32),0);
    BCryptCloseAlgorithmProvider(alg,0);
    check(!status,"Cannot import installation key.");
    Bytes keys=readFile(bundle), wrapped(SignatureSize);
    BCRYPT_OAEP_PADDING_INFO padding={BCRYPT_SHA256_ALGORITHM,NULL,0};
    ULONG n=0;
    bool ok=keys.size()==BundleSize && !BCryptEncrypt(key,&keys[0],BundleSize,&padding,NULL,0,
                                                     &wrapped[0],SignatureSize,&n,BCRYPT_PAD_OAEP);
    SecureZeroMemory(&keys[0],keys.size());
    BCryptDestroyKey(key);
    check(ok && n==SignatureSize,"Cannot wrap the model keys. Check the bundle file.");
    issue(secret,id.c_str(),output,mask,&wrapped[0]);
}
#include "dialog.inc"
int wmain(int argc,wchar_t** argv) {
    if(argc==1) {
        FreeConsole();
        return DialogBoxParamW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(ISSUER_DIALOG),NULL,issuerDialog,0)==-1?1:0;
    }
    try {
        if(argc==4 && std::wstring(argv[1])==L"init") initialize(argv[2],argv[3]);
        else if((argc==5 || argc==6) && std::wstring(argv[1])==L"issue")
            issue(argv[2],argv[3],argv[4],argc==6?parseLanguages(argv[5]):AllLanguages);
        else if((argc==6 || argc==7) && std::wstring(argv[1])==L"issue-models")
            issueModels(argv[2],argv[3],argv[4],argv[5],argc==7?parseLanguages(argv[6]):AllLanguages);
        else {
            std::cerr<<"EnglishKeygen init PRIVATE.key issuer_public.h\n"
                     <<"EnglishKeygen issue PRIVATE.key INSTALLATION_ID EnglishPractice.lic [en,ru,ch]\n"
                     <<"EnglishKeygen issue-models PRIVATE.key DEVICE.req BUNDLE.key EnglishPractice.lic [en,ru,ch]\n";
            return 2;
        }
        return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
}
