#include "../shared/signature.h"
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
static void issue(const wchar_t* secret,const wchar_t* id,const wchar_t* output) {
    Bytes blob=readFile(secret);
    check(blob[0]==PRIVATEKEYBLOB,"A private key is required.");
    Crypto crypto;
    crypto.import(&blob[0],DWORD(blob.size()));
    SecureZeroMemory(&blob[0],blob.size());
    crypto.digest(id);
    DWORD n=SignatureSize;
    Bytes signature(n);
    check(CryptSignHashW(crypto.hash,AT_SIGNATURE,NULL,0,&signature[0],&n)!=0 && n==SignatureSize,
          "Cannot sign with this key. Use a 3072-bit RSA signing key.");
    createFile(output,signature);
    std::cout<<"Created a perpetual English Practice license for this installation.\n";
}
int wmain(int argc,wchar_t** argv) {
    try {
        if(argc==4 && std::wstring(argv[1])==L"init") initialize(argv[2],argv[3]);
        else if(argc==5 && std::wstring(argv[1])==L"issue") issue(argv[2],argv[3],argv[4]);
        else {
            std::cerr<<"EnglishKeygen init PRIVATE.key issuer_public.h\n"
                     <<"EnglishKeygen issue PRIVATE.key INSTALLATION_ID EnglishPractice.lic\n";
            return 2;
        }
        return 0;
    } catch(const std::exception& e) {std::cerr<<e.what()<<"\n";return 1;}
}
