#pragma once
#include "../../../shared/model_keys.h"
#include "issuer_public.h"
#include <sstream>

namespace licensing {
const ULONGLONG Day=ULONGLONG(86400)*10000000;
const int TrialDays=30;
inline int daysLeft(ULONGLONG start,ULONGLONG latest,ULONGLONG now) {
    if(!start || latest<start || now<start || (now<latest && latest-now>ULONGLONG(300)*10000000)) return 0;
    ULONGLONG elapsed=(now>latest?now:latest)-start;
    return elapsed>=Day*TrialDays?0:TrialDays-int(elapsed/Day);
}
inline bool valid(const std::wstring& code,const Bytes& signature) {
        if(!languageMask(signature)) return false;
        Crypto crypto;
        crypto.import(issuerKey,sizeof issuerKey);
        crypto.digest(code,hasModelBundle(signature)?&signature[SignatureSize]:NULL,
                      signature.size()%SignatureSize ? signature.back() : 0);
        return CryptVerifySignatureW(crypto.hash,&signature[0],SignatureSize,crypto.key,NULL,0)!=0;
    }
class License {
    struct Trial {ULONGLONG start,latest;BYTE installation[16];};
    HKEY registry;
    std::wstring code;
    int days;
    bool paid;
    bool encrypted;
    BYTE mask;
    License(const License&);
    License& operator=(const License&);
    Bytes read(const wchar_t* name) {
        BYTE bytes[8192];
        DWORD n=sizeof bytes,type=0;
        LONG status=RegQueryValueExW(registry,name,NULL,&type,bytes,&n);
        if(status==ERROR_FILE_NOT_FOUND) return Bytes();
        check(status==ERROR_SUCCESS && type==REG_BINARY && n>0,"Cannot read the local license record.");
        return Bytes(bytes,bytes+n);
    }
    void store(const wchar_t* name,const Bytes& bytes) {
        check(RegSetValueExW(registry,name,0,REG_BINARY,&bytes[0],DWORD(bytes.size()))==ERROR_SUCCESS,
              "Cannot save the local license record.");
    }
    void saveTrial(Trial& t) {
        DATA_BLOB src={sizeof t,reinterpret_cast<BYTE*>(&t)},out={};
        check(CryptProtectData(&src,L"English Practice",NULL,NULL,NULL,CRYPTPROTECT_UI_FORBIDDEN,&out)!=0,
              "Unable to protect trial data.");
        Bytes data(out.pbData,out.pbData+out.cbData);
        LocalFree(out.pbData);
        store(L"Trial",data);
    }
public:
    License():registry(NULL),days(0),paid(false),encrypted(false),mask(0) {}
    ~License() {if(registry) RegCloseKey(registry);}
    const std::wstring& id() const {return code;}
    bool protectedModels() const {return encrypted;}
    bool allowed() const {return paid||(!encrypted && days>0);}
    BYTE languages() const {return paid?mask:allowed()?AllLanguages:0;}
    bool permits(int index) const {return index>=0 && index<3 && (languages()&(1<<index))!=0;}
    bool activated() const {return paid;}
    std::wstring status() const {
        if(paid) return L"License active";
        if(encrypted) return L"Model activation required";
        if(!days) return L"Trial ended";
        std::wostringstream s;
        s<<days<<(days==1?L" day left":L" days left");
        return s.str();
    }
    void refresh() {
        days=0; paid=false; mask=0;
        DWORD disposition=0;
        if(!registry) {
            check(RegCreateKeyExW(HKEY_CURRENT_USER,L"Software\\VoiceNotes\\EnglishPractice",0,NULL,0,
              KEY_READ|KEY_WRITE,NULL,&registry,&disposition)==ERROR_SUCCESS,"Cannot open the local license registry.");
        }
        FILETIME ft; GetSystemTimeAsFileTime(&ft);
        ULONGLONG now=(ULONGLONG(ft.dwHighDateTime)<<32)|ft.dwLowDateTime;
        Trial t={};
        if(disposition==REG_CREATED_NEW_KEY) {
            Crypto crypto;
            check(CryptGenRandom(crypto.provider,16,t.installation)!=0,"Cannot create installation ID.");
            t.start=t.latest=now;
            saveTrial(t);
            store(L"Installation",Bytes(t.installation,t.installation+16));
        }
        Bytes bytes=read(L"Installation");
        check(bytes.size()==16,"The installation record is unavailable.");
        code.clear();
        const wchar_t* hex=L"0123456789ABCDEF";
        for(size_t i=0;i<bytes.size();++i) {code+=hex[bytes[i]>>4];code+=hex[bytes[i]&15];}
        encrypted=GetFileAttributesW(L"app/src/main/assets/study/hubert.onnx.enc")!=INVALID_FILE_ATTRIBUTES;
        Bytes license=read(L"License");
        mask=languageMask(license);
        paid=valid(code,license) && (!encrypted || !(mask&1) || hasModelBundle(license));
        if(paid) return;
        check(license.empty(),"Invalid or incompatible license. Open a valid license for this installation.");
        Bytes data=read(L"Trial");
        if(data.empty()) return;
        DATA_BLOB src={DWORD(data.size()),&data[0]},out={};
        if(!CryptUnprotectData(&src,NULL,NULL,NULL,NULL,CRYPTPROTECT_UI_FORBIDDEN,&out)) return;
        bool ok=out.cbData==sizeof t;
        if(ok) memcpy(&t,out.pbData,sizeof t);
        LocalFree(out.pbData);
        if(!ok || memcmp(t.installation,&bytes[0],16)!=0) return;
        days=daysLeft(t.start,t.latest,now);
        if(now>t.latest && now-t.latest>=ULONGLONG(60)*10000000) {t.latest=now;saveTrial(t);}
    }
    void modelKeys(KeyBundle& keys) {
        refresh();
        Bytes data=read(L"License");
        check(hasModelBundle(data) && valid(code,data) && (languageMask(data)&1),"Encrypted models require activation. Export a model request on the License page.");
        DeviceKey().unwrap(code,data,keys);
    }
    void activate(const wchar_t* path) {
        Bytes candidate=readFile(path);
        check(valid(code,candidate),"Invalid license. Check that the file was issued for this installation ID.");
        check(!encrypted || !(languageMask(candidate)&1) || hasModelBundle(candidate),"Export a model request and obtain a model license.");
        if(hasModelBundle(candidate)) {
            KeyBundle keys;
            DeviceKey().unwrap(code,candidate,keys);
        }
        store(L"License",candidate);
        mask=languageMask(candidate);
        paid=true;
    }
};
}
