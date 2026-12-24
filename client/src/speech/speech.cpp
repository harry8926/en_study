#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define NOMINMAX
#include <windows.h>
#ifdef __MINGW32__
#define _stdcall __stdcall
#ifndef _Frees_ptr_opt_
#define _Frees_ptr_opt_
#endif
#endif
#endif
#include "lesson.h"
#include "../../include/reference_mp3.h"
#include "model.h"
#include "../../include/v100_sal.h"
#include "../../include/onnxruntime_c_api.h"
#include <sherpa-onnx/c-api/c-api.h>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <cstring>
#include <fstream>

namespace practice {
using namespace std;
namespace {
template<class T,class F> unique_ptr<const T,F> own(const T* ptr,F release) {
    if(!ptr) throw runtime_error("Speech engine failed. Check the shared model files.");
    return unique_ptr<const T,F>(ptr,release);
}

class Hubert {
    const OrtApi* api;
    OrtEnv* env;
    OrtSession* session;
    OrtMemoryInfo* cpu;
    void check(OrtStatus* s) {
        if(s) {
            string message=api->GetErrorMessage(s);
            api->ReleaseStatus(s);
            throw runtime_error("HuBERT: "+message);
        }
    }
public:
    Hubert():api(NULL),env(NULL),session(NULL),cpu(NULL) {
#ifdef _WIN32
        // sherpa-onnx already links the bundled 1.17.1 runtime.
        auto dll=GetModuleHandleW(L"onnxruntime.dll");
        if(!dll) throw runtime_error("Missing onnxruntime.dll");
        auto address=GetProcAddress(dll,"OrtGetApiBase");
        decltype(&OrtGetApiBase) get=nullptr;
        static_assert(sizeof(get)==sizeof(address),"Unexpected address size");
        memcpy(&get,&address,sizeof(get));
        if(!get) throw runtime_error("Missing ONNX Runtime API");
        api=get()->GetApi(ORT_API_VERSION);
#else
        api=OrtGetApiBase()->GetApi(ORT_API_VERSION);
#endif
        if(!api) throw runtime_error("ONNX Runtime 1.17.1 required.");
    }
    void open() {
        check(api->CreateEnv(ORT_LOGGING_LEVEL_WARNING,"English",&env));
        OrtSessionOptions* options=nullptr;
        check(api->CreateSessionOptions(&options));
        unique_ptr<OrtSessionOptions,decltype(api->ReleaseSessionOptions)> guard(options,api->ReleaseSessionOptions);
        check(api->SetIntraOpNumThreads(options,2));
        check(api->SetInterOpNumThreads(options,1));
        check(api->DisableCpuMemArena(options));
        check(api->DisableMemPattern(options));
        const string file=modelDir()+"study/hubert.onnx";
#ifdef _WIN32
        Model model(file.c_str(),0);
        if(!model.bytes.empty())
            check(api->CreateSessionFromArray(env,&model.bytes[33],model.bytes.size()-33,options,&session));
        else
#endif
            check(api->CreateSession(env,basic_string<ORTCHAR_T>(file.begin(),file.end()).c_str(),options,&session));
        check(api->CreateCpuMemoryInfo(OrtArenaAllocator,OrtMemTypeDefault,&cpu));
    }
    ~Hubert() {
        if(cpu) api->ReleaseMemoryInfo(cpu);
        if(session) api->ReleaseSession(session);
        if(env) api->ReleaseEnv(env);
    }
    Logits infer(Audio samples) {
        if(samples.size()<4800 || samples.size()>240000)
            throw runtime_error("Read the entire line in up to 15 seconds of speech.");
        double mean=accumulate(samples.begin(),samples.end(),0.)/samples.size();
        double variance=inner_product(samples.begin(),samples.end(),samples.begin(),0.)/samples.size()-mean*mean;
        if(!(variance>1e-6)) throw runtime_error("Too quiet. Move closer to the microphone.");
        for(size_t i=0;i<samples.size();++i) samples[i]=float((samples[i]-mean)/sqrt(variance+1e-7));
        const int64_t dims[]={1,int64_t(samples.size())};
        OrtValue *input=nullptr,*output=nullptr;
        check(api->CreateTensorWithDataAsOrtValue(cpu,&samples[0],samples.size()*sizeof(float),
              dims,2,ONNX_TENSOR_ELEMENT_DATA_TYPE_FLOAT,&input));
        unique_ptr<OrtValue,decltype(api->ReleaseValue)> in(input,api->ReleaseValue);
        const char *x="input_values",*y="logits";
        const OrtValue* inputs[]={input};
        check(api->Run(session,nullptr,&x,inputs,1,&y,1,&output));
        unique_ptr<OrtValue,decltype(api->ReleaseValue)> out(output,api->ReleaseValue);
        OrtTensorTypeAndShapeInfo* info=nullptr;
        check(api->GetTensorTypeAndShape(output,&info));
        unique_ptr<OrtTensorTypeAndShapeInfo,decltype(api->ReleaseTensorTypeAndShapeInfo)> shape(info,api->ReleaseTensorTypeAndShapeInfo);
        int64_t sizes[3] = {};
        check(api->GetDimensions(info,sizes,3));
        if(sizes[0]!=1 || sizes[1]<1 || sizes[1]>750 || sizes[2]!=43) throw runtime_error("Unexpected phoneme output.");
        void* raw=nullptr;
        check(api->GetTensorMutableData(output,&raw));
        Logits rows(static_cast<size_t>(sizes[1]));
        memcpy(&rows[0][0],raw,rows.size()*43*sizeof(float));
        return rows;
    }
};
}

struct Speech::Impl {
    Impl():tts(NULL,SherpaOnnxDestroyOfflineTts),rec(NULL,SherpaOnnxDestroyOfflineRecognizer) {}
    Language::Value voiceLanguage, recognitionLanguage;
    int voiceModel;
    struct Example {
        string text;
        int speaker;
        float speed;
        Language::Value language;
        Audio audio;
    };
    vector<Example> examples;
    unique_ptr<Lexicon> dictionary;
    Lexicon& lexicon() {
        if(!dictionary) dictionary.reset(new Lexicon);
        return *dictionary;
    }
    unique_ptr<Hubert> model;
    unique_ptr<const SherpaOnnxOfflineTts,decltype(&SherpaOnnxDestroyOfflineTts)> tts;
    unique_ptr<const SherpaOnnxOfflineRecognizer,decltype(&SherpaOnnxDestroyOfflineRecognizer)> rec;
};
Speech::Speech():impl(new Impl) {}
Speech::~Speech() {}
string Speech::pronunciation(const string& script,bool useEspeak) const {return impl->lexicon().pronunciation(script,useEspeak);}

static Audio resample(const float* samples,int count,int rate) {
    double step=rate/16000.;
    Audio audio(static_cast<size_t>(count/step));
    for(size_t i=0;i<audio.size();i++) {
        double pos=i*step;
        int k=int(pos);
        audio[i]=float(samples[k]+(pos-k)*(samples[min(k+1,count-1)]-samples[k]));
    }
    return audio;
}

Audio loadWave(const WavePath& path,int maxSeconds) {
#ifdef _WIN32
    FILE* file=_wfopen(path.c_str(),L"rb");
#else
    FILE* file=fopen(path.c_str(),"rb");
#endif
    if(!file) throw runtime_error("Cannot open WAV file.");
    unique_ptr<FILE,int(*)(FILE*)> stream(file,fclose);
    fseek(file,0,SEEK_END);
    long n=ftell(file);
    if(n<44 || n>maxSeconds*192000+1048576) throw runtime_error("Choose a smaller mono PCM WAV file.");
    vector<char> bytes(static_cast<size_t>(n));
    rewind(file);
    if(fread(&bytes[0],1,bytes.size(),file)!=bytes.size()) throw runtime_error("Cannot read the WAV file.");
    auto wave=own(SherpaOnnxReadWaveFromBinaryData(&bytes[0],int(bytes.size())),SherpaOnnxFreeWave);
    if(wave->sample_rate<8000 || wave->sample_rate>96000 || wave->num_samples<1 ||
       wave->num_samples>maxSeconds*wave->sample_rate) throw runtime_error("Choose a mono PCM WAV within the displayed time limit.");
    return resample(wave->samples,wave->num_samples,wave->sample_rate);
}

int Speech::prepareVoice(int speaker,Language::Value lang) {
    const char* extra=lang==Language::Russian?RussianVoice::folder(speaker):NULL;
    const bool multi=lang!=Language::English && !extra && speaker>0;
    const bool single=lang==Language::English && speaker>=EnglishVoice::Lessac;
    const int voiceModel=(single || extra)?speaker:multi?1:0;
    const bool aishell=multi && lang==Language::Mandarin;
    if(speaker<0 || speaker>(lang==Language::English?int(EnglishVoice::Ryan):lang==Language::Russian?RussianVoice::Last:174))
        throw runtime_error("Invalid speech voice selection.");
    if(impl->tts && (impl->voiceLanguage!=lang || impl->voiceModel!=voiceModel)) impl->tts.reset();
    if(!impl->tts) {
        SherpaOnnxOfflineTtsConfig cfg = {};
        cfg.model.num_threads=2;
        auto& v=cfg.model.vits;
        const string name=speaker==EnglishVoice::Lessac?"lessac":"ryan";
        const string folder=single?packDir()+"en/"+name+"/":
            lang==Language::English?modelDir()+"voice/":languageDir(lang)+(extra?string(extra)+"/":multi?"multi/":"");
        const string model=folder+(single?"en_US-"+name+"-medium.onnx":
            (multi || extra)?"model.onnx":lang==Language::English?"en_US-libritts-high.onnx":
            lang==Language::Russian?"ru_RU-irina-medium.onnx":"zh_CN-huayan-medium.onnx");
        const string tokens=folder+"tokens.txt";
        if((single || extra) && (!ifstream(model.c_str()).good() || !ifstream(tokens.c_str()).good()))
            throw runtime_error("Missing voice files in "+folder+". Choose another voice in Settings.");
        Model piper(model.c_str(),1);
        v.model=piper.file();
        v.tokens=tokens.c_str();
        const string lexicon=folder+"lexicon.txt";
        const string speechData=modelDir()+"voice/espeak-ng-data";
        const string rules=folder+"phone.fst,"+folder+"date.fst,"+folder+"number.fst";
        if(aishell) {
            v.lexicon=lexicon.c_str();
            cfg.rule_fsts=rules.c_str();
        } else v.data_dir=speechData.c_str();
        impl->voiceModel=voiceModel;
        impl->voiceLanguage=lang;
        impl->tts=own(SherpaOnnxCreateOfflineTts(&cfg),SherpaOnnxDestroyOfflineTts);
    }
    return (single || extra)?0:multi?speaker-1:speaker;
}

Audio Speech::speak(const string& text,int speaker,float speed,Language::Value lang) {
    int voice=prepareVoice(speaker,lang);
    auto p=own(SherpaOnnxOfflineTtsGenerate(impl->tts.get(),text.c_str(),voice,speed),
               SherpaOnnxDestroyOfflineTtsGeneratedAudio);
    if(p->n<1 || p->sample_rate<=0) throw runtime_error("No audio from the selected voice.");
    return resample(p->samples,p->n,p->sample_rate);
}

void Speech::prepareRecognizer(Language::Value lang) {
    if(impl->rec && impl->recognitionLanguage!=lang) impl->rec.reset();
    if(!impl->rec) {
        SherpaOnnxOfflineRecognizerConfig cfg = {};
        auto& m=cfg.model_config;
        impl->recognitionLanguage=lang;
        m.num_threads=2;
        if(lang==Language::English) {
            const string whisper=modelDir()+"whisper/tiny.en-",tokens=whisper+"tokens.txt";
            Model encoder((whisper+"encoder.int8.onnx").c_str(),2);
            Model decoder((whisper+"decoder.int8.onnx").c_str(),3);
            m.whisper.encoder=encoder.file();
            m.whisper.decoder=decoder.file();
            m.whisper.task="transcribe";
            m.whisper.language="en";
            m.tokens=tokens.c_str();
            impl->rec=own(SherpaOnnxCreateOfflineRecognizer(&cfg),SherpaOnnxDestroyOfflineRecognizer);
        } else {
            const string dir=languageDir(lang)+"asr/";
            const string tokens=dir+"tokens.txt",encoder=dir+"encoder.int8.onnx",
                decoder=dir+"decoder.onnx",joiner=dir+"joiner.int8.onnx",model=dir+"model.int8.onnx";
            m.tokens=tokens.c_str();
            if(lang==Language::Russian) {
                m.transducer.encoder=encoder.c_str();
                m.transducer.decoder=decoder.c_str();
                m.transducer.joiner=joiner.c_str();
            } else m.zipformer_ctc.model=model.c_str();
            impl->rec=own(SherpaOnnxCreateOfflineRecognizer(&cfg),SherpaOnnxDestroyOfflineRecognizer);
        }
    }
}

string Speech::transcribe(const Audio& audio,Language::Value lang) {
    prepareRecognizer(lang);
    string heard;
    for(size_t i=0;i<audio.size();i+=384000) {
        auto stream=own(SherpaOnnxCreateOfflineStream(impl->rec.get()),SherpaOnnxDestroyOfflineStream);
        SherpaOnnxAcceptWaveformOffline(stream.get(),16000,&audio[0]+i,int(min<size_t>(384000,audio.size()-i)));
        SherpaOnnxDecodeOfflineStream(impl->rec.get(),stream.get());
        auto r=own(SherpaOnnxGetOfflineStreamResult(stream.get()),SherpaOnnxDestroyOfflineRecognizerResult);
        string text=r->text?r->text:"";
        text.erase(0,text.find_first_not_of(" \t\r\n"));
        if(!text.empty()) heard+=(heard.empty()?"":" ")+text;
    }
    return heard;
}

Audio recordedExample(const string& path,int policy) {
    if(policy==Reference::Piper || path.empty()) return Audio();
#ifdef _WIN32
    int len=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path.c_str(),-1,NULL,0);
    if(!len) throw runtime_error("Invalid MP3 path.");
    vector<wchar_t> filename(len);
    MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path.c_str(),-1,&filename[0],len);
    FILE* file=_wfopen(&filename[0],L"rb");
#else
    FILE* file=fopen(path.c_str(),"rb");
#endif
    if(!file) return Audio();
    unique_ptr<FILE,int(*)(FILE*)> stream(file,fclose);
    fseek(file,0,SEEK_END);
    long size=ftell(file);
    if(size<=0 || size>MP3_MAX_BYTES) throw runtime_error("Reference must be 1 byte to 4 MiB: "+path);
    vector<unsigned char> data(static_cast<size_t>(size));
    rewind(file);
    if(fread(&data[0],1,data.size(),file)!=data.size()) throw runtime_error("Cannot read "+path);
    Audio audio(MP3_MAX_SAMPLES);
    int n=decode_reference(&data[0],int(size),&audio[0]);
    if(!n) throw runtime_error("Invalid, silent or too long MP3 (0.2-30 s): "+path);
    audio.resize(n);
    return audio;
}

void Speech::clearExamples() {
    impl->examples.clear();
}

// Only generated clips are cached. Always check the current MP3 first so a
// recording added or replaced during a lesson takes precedence immediately.
Audio Speech::cachedExample(const Line& line,int speaker,float speed,Language::Value lang,int policy) {
    Audio recorded=recordedExample(line.reference,policy);
    if(!recorded.empty()) return recorded;
    vector<Impl::Example>& cache=impl->examples;
    for(size_t i=0;i<cache.size();++i) {
        const Impl::Example& clip=cache[i];
        if(clip.language==lang && clip.speaker==speaker && clip.speed==speed && clip.text==line.text)
            return clip.audio;
    }
    Audio audio=speak(line.text,speaker,speed,lang);
    if(audio.size()<=30*16000) {
        Impl::Example entry={line.text,speaker,speed,lang,audio};
        if(cache.size()>=3) cache.erase(cache.begin());
        cache.push_back(std::move(entry));
    }
    return audio;
}

Audio Speech::example(const Line& line,int speaker,float speed,Language::Value lang,int policy) {
    Audio audio=recordedExample(line.reference,policy);
    if(audio.empty()) return speak(line.text,speaker,speed,lang);
    return audio;
}

Report Speech::passage(const vector<Line>& lines,const Audio& audio,Language::Value lang,int policy,float speed,
                       function<void(const Report&)> scored) {
    if(lines.empty() || audio.size()<4800) throw runtime_error("Read the entire unit and submit again.");
    string script;
    for(size_t i=0;i<lines.size();++i) script+=(i?" ":"")+lines[i].text;
    Report result;
    // Recognition, forced alignment and reference comparison can fail independently.
    const string transcript=transcribe(audio,lang);
    if(lang==Language::English) try {
        preparePronunciation();
        Logits frames;
        // Keep windows under 15 seconds. Cut near quiet pauses on the 20 ms
        // frame grid, with one extra frame of context for the convolution.
        size_t start=0;
        while(start<audio.size()) {
            size_t end=audio.size();
            if(end-start>240000) {
                double best=1e100;
                for(size_t i=start+160000;i<=start+233600;i+=320) {
                    double energy=inner_product(audio.begin()+i-800,audio.begin()+i+800,audio.begin()+i-800,0.);
                    if(energy<=best) {best=energy;end=i+320;}
                }
            }
            if(end-start<4800) break;
            Logits rows=impl->model->infer(Audio(audio.begin()+start,audio.begin()+end));
            frames.insert(frames.end(),rows.begin(),rows.end());
            if(end==audio.size()) break;
            start+=rows.size()*320;
        }
        try {result=impl->lexicon().passage(lines,frames);}
        catch(const AlignmentError&) {result.lineScores.assign(lines.size(),-1);}
        if(find(result.lineScores.begin(),result.lineScores.end(),-1)!=result.lineScores.end())
            result.heardPhones=Report::detectedPhones(frames);
    } catch(const runtime_error&) {
        result.lineScores.assign(lines.size(),-1);
    }
    result.compare(script,transcript);
    if(result.pronunciation<0) result.score=result.match;
    if(scored) scored(result);
    try {
        Audio reference;
        size_t files=0;
        for(size_t i=0;i<lines.size();++i) {
            Audio part=recordedExample(lines[i].reference,policy);
            if(part.empty()) part=speak(lines[i].text,max(0,lines[i].voice),speed,lang);
            else ++files;
            reference.insert(reference.end(),part.begin(),part.end());
        }
        const string generated=lang==Language::Mandarin?"TTS":"Piper";
        const string source=!files?generated:files==lines.size()?"MP3":"MP3 + "+generated;
        result.similarity=basicSimilarity(audio,reference);
        result.source=source;
    } catch(const runtime_error&) {
        result.source="Audio comparison unavailable";
    }
    return result;
}

// A submitted test already has a transcript. Only run acoustic alignment here.
void Speech::preparePronunciation() {
    impl->lexicon();
    if(!impl->model) {
        unique_ptr<Hubert> m(new Hubert);
        m->open();
        impl->model=std::move(m);
    }
}

Report Speech::assessPhones(const string& target,const Audio& audio) {
    preparePronunciation();
    Logits frames=impl->model->infer(audio);
    try {return impl->lexicon().evaluate(target,frames);}
    catch(const AlignmentError&) {
        Report r;
        r.heardPhones=Report::detectedPhones(frames);
        return r;
    }
}

Report Speech::evaluate(const string& target,const Audio& audio,Mode::Value mode,bool study,Language::Value lang,const Audio* recorded,int speaker,float speed) {
    Report r;
    if(audio.size()<3200) throw runtime_error("No speech detected. Try again.");
    // Word and Basic retain their own score, with supplemental sound feedback
    // when the take fits HuBERT. Never lose a text result if this extra pass fails.
    bool required=study || mode==Mode::Advanced;
    if(lang==Language::English && (required || (audio.size()>=4800 && audio.size()<=240000))) {
        try {
            r=assessPhones(target,audio);
        } catch(const runtime_error&) {
            if(required) throw;
        }
    }
    r.compare(target,transcribe(audio,lang));
    if(audio.size()<=180*16000) {
        if(recorded && !recorded->empty()) {
            r.similarity=basicSimilarity(audio,*recorded);
            r.source="MP3";
        } else {
            r.similarity=basicSimilarity(audio,speak(target,speaker,speed,lang));
            r.source=lang==Language::Mandarin && speaker>0?"AISHELL-3":"Piper";
        }
    }
    if(lang!=Language::English || (!study && mode!=Mode::Advanced)) {
        r.score=lang==Language::English && mode==Mode::Basic && r.similarity>=0?
            .7*r.similarity+.3*r.match:r.match;
    }
    return r;
}
}
