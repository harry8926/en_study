// Included by lesson.cpp in its anonymous namespace. The Windows build uses
// the eSpeak NG C interface exported by the existing sherpa-onnx DLL.
class EnglishPhones {
    typedef int (*Init)(int,int,const char*,int);
    typedef const char* (*Info)(const char**);
    typedef int (*Voice)(const char*);
    typedef const char* (*Translate)(const void**,int,int);
    Voice voice;
    Translate translate;
public:
    EnglishPhones():voice(NULL),translate(NULL) {
#ifdef _WIN32
        HMODULE module=GetModuleHandleW(L"sherpa-onnx-c-api.dll");
        if(!module) return;
        #define IPA_SYMBOL(name) GetProcAddress(module,name)
#else
        void* module=dlopen("libespeak-ng.so.1",RTLD_NOW|RTLD_LOCAL);
        if(!module) return;
        #define IPA_SYMBOL(name) dlsym(module,name)
#endif
        Init init=reinterpret_cast<Init>(IPA_SYMBOL("espeak_Initialize"));
        Info info=reinterpret_cast<Info>(IPA_SYMBOL("espeak_Info"));
        voice=reinterpret_cast<Voice>(IPA_SYMBOL("espeak_SetVoiceByName"));
        Translate fn=reinterpret_cast<Translate>(IPA_SYMBOL("espeak_TextToPhonemes"));
        #undef IPA_SYMBOL
        if(!init || !info || !voice || !fn) return;
        const char* path=NULL;
        info(&path);
        // Piper may already have initialized this process-wide engine.
        if((!path || !*path) && init(ESPEAK_SYNCHRONOUS,0,(modelDir()+FOLDER_ESPEAK_DATA).c_str(),
                                     ESPEAK_DONT_EXIT)<=0) return;
        translate=fn;
    }
    string convert(const string& text,bool asIPA,const char* language) const {
        if(!translate || voice(language)!=0) return "";
        const void* p=text.c_str();
        string result;
        while(p) {
            const void* before=p;
            const char* part=translate(&p,ESPEAK_TEXT_UTF8,asIPA?ESPEAK_IPA:ESPEAK_SEPARATED_PHONES);
            if(!part || p==before) return "";
            if(*part) {
                if(!result.empty()) result+=" ";
                result+=part;
            }
        }
        return result;
    }
};
string phonemize(const string& text,bool asIPA,const char* language="en-us") {
    static EnglishPhones engine;
    return engine.convert(text,asIPA,language);
}

// Approximate American English eSpeak mnemonics with HuBERT's 39 ARPAbet
// phones. Decline alignment if any segment cannot be represented.
IDs estimatedPhones(const string& word) {
    static const char* const table[][2]={
        {"a","AE"},{"a#","AE"},{"0","AA"},{"A:","AA"},{"A","AA"},{"A@","AA R"},
        {"V","AH"},{"@","AH"},{"@-","AH"},{"@2","AH"},{"@L","AH L"},{"@r","ER"},
        {"O","AO"},{"O:","AO"},{"O2","AO"},{"O@","AO R"},{"o@","AO R"},
        {"aU","AW"},{"aI","AY"},{"aI3","AY ER"},{"aU3","AW ER"},{"b","B"},
        {"tS","CH"},{"d","D"},{"D","DH"},{"E","EH"},{"e@","EH R"},
        {"3","ER"},{"3:","ER"},{"eI","EY"},{"f","F"},{"g","G"},{"h","HH"},
        {"I","IH"},{"I2","IH"},{"I@","IH R"},{"i@3","IH R"},{"i:","IY"},
        {"i","IY"},{"i@","IY AH"},{"dZ","JH"},{"k","K"},{"l","L"},{"m","M"},
        {"n","N"},{"N","NG"},{"oU","OW"},{"OI","OY"},{"p","P"},{"r","R"},
        {"s","S"},{"S","SH"},{"t","T"},{"t#","T"},{"t2","T"},{"T","TH"},
        {"U","UH"},{"U@","UH R"},{"u:","UW"},{"u","UW"},{"v","V"},{"w","W"},
        {"j","Y"},{"z","Z"},{"Z","ZH"}
    };
    string raw=phonemize(word,false);
    replace(raw.begin(),raw.end(),ESPEAK_PHONE_SEPARATOR,' ');
    istringstream input(raw);
    IDs phones;
    for(string token;input>>token;) {
        token.erase(0,token.find_first_not_of("',%="));
        if(token.empty() || token==";" || token[0]=='_') continue;
        size_t index=0;
        while(index<sizeof(table)/sizeof(table[0]) && token!=table[index][0]) ++index;
        if(index==sizeof(table)/sizeof(table[0])) return IDs();
        istringstream parts(table[index][1]);
        for(string ph;parts>>ph;) phones.push_back(int(find(arpa.begin(),arpa.end(),ph)-arpa.begin()));
    }
    return phones;
}
