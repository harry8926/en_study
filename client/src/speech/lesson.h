#pragma once
#include "speech_messages.h"
#include "speech_values.h"
#include <array>
#include <functional>
#include <stdexcept>
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace practice {
static const char assets[] = FOLDER_INSTALLED_DATA;
static const char* const names[] = {"Anna","Ben","Clara"};
struct Language { enum Value { English, Russian, Mandarin }; };
std::string projectDir();
std::string modelDir(); // English speech files: whisper, voice, study
std::string packDir();  // language packs: en, ru, zh
std::string languageDir(Language::Value lang);
std::string localGuide(Language::Value lang,const std::string& text,bool ipaOnly,const std::string& curated="");
struct Progression {
    enum Value { Manual, Automatic, PassScore };
    static bool advance(int policy,double score,int goal,int line,int count,bool custom) {
        return !custom && line>=0 && line+1<count && score>=0 &&
            (policy==Automatic || (policy==PassScore && score>=goal));
    }
};
struct Mode { enum Value { Words, Basic, Advanced }; };
struct Reference {
    enum Value { Auto, Piper };
    // A previous release stored MP3-only as 2. Prefer MP3 with fallback for that value.
    static Value saved(int value) {return value==Piper?Piper:Auto;}
};
// Internal voice selections following the 904 LibriTTS IDs. Dedicated
// models always receive speaker zero and never appear as numeric TXT IDs.
struct EnglishVoice {
    enum { Lessac=ENGLISH_VOICE_COUNT, Ryan };
    static int choice(int model,int id) {
        return model==1?Lessac:model==2?Ryan:id;
    }
};
struct RussianVoice {
    // Preserve the saved Irina, Dmitri and Denis choices at positions 0–2.
    enum { FirstSingle=3, Last=6 };
    static const char* folder(int choice) {
        static const char* const dirs[]={"ruslan","kat580","nara426","sova200"};
        return choice>=FirstSingle && choice<=Last?dirs[choice-FirstSingle]:NULL;
    }
};
struct Line {
    int role;
    std::string text, pinyin, reference;
    int voice;
    Line():role(-1),voice(-1) {}
    int speakerRole(int fallback) const {return role<0?fallback:role;}
    int speakerVoice(Language::Value lang,int configured,bool useMyVoices=false) const {
        // Non-English roles use the saved selection, never an English TXT ID.
        if(lang!=Language::English)
            return configured>=0 && configured<=(lang==Language::Russian?RussianVoice::Last:MANDARIN_VOICE_COUNT)?configured:0;
        return configured>=EnglishVoice::Lessac || useMyVoices || voice<0?configured:voice;
    }
};
Line parseUnitLine(const std::string& row);
struct Unit { std::string title, summary; std::vector<Line> lines; };
// Classroom prompts contain plain text, with no role field.
inline int promptRole(const std::vector<Unit>& units,const std::string& text,int fallback) {
    int match=-1;
    for(size_t u=0;u<units.size();++u) {
        const std::vector<Line>& lines=units[u].lines;
        for(size_t i=0;i<lines.size();++i) {
            if(lines[i].text!=text) continue;
            int role=lines[i].speakerRole(fallback);
            if(match>=0 && role!=match) return fallback;
            match=role;
        }
    }
    return match<0?fallback:match;
}
typedef std::vector<float> Audio;  // mono at 16 kHz, [-1,1]
bool silentTake(const Audio& samples);
typedef std::vector<std::array<float,PHONE_MODEL_OUTPUTS> > Logits;
struct Phone {
    std::string ipa, rival;
    int startMs, endMs;
    double logGop;
    int score() const;
};
struct Word {
    std::string text;
    std::vector<Phone> phones;
    int score() const;
};
struct AlignmentError : std::runtime_error {
    AlignmentError():std::runtime_error(MESSAGE_COULD_NOT_ALIGN) {}
};
struct Difference {
    std::string expected, heard;
    int position;
};
struct Report {
    std::string heard, heardPhones;
    Report():match(0),score(0),pronunciation(-1),similarity(-1) {}
    double match, score; // 0..100
    double pronunciation; // English GOP before applying the selected scoring mode, -1 if unavailable
    int similarity;
    std::string source;
    static std::string detectedPhones(const Logits& frames);
    std::vector<Difference> differences;
    void compare(const std::string& target,const std::string& transcript);
    std::vector<Word> words;
    std::vector<int> lineScores;
};
std::vector<Unit> readUnits(Language::Value lang=Language::English,const std::string& materials="");
// Conversations written for grades 1 to GradeCount-1. The last grade uses the complete units.
std::vector<std::vector<Unit> > readConversations(Language::Value lang,const std::string& materials="");
#ifdef _WIN32
typedef std::wstring WavePath;
#else
typedef std::string WavePath;
#endif
Audio recordedExample(const std::string& path,int policy);
Audio loadWave(const WavePath& path,int maxSeconds=RECORDING_MAX_SECONDS);
enum { GradeCount=GRADE_COUNT };
int gradeLength(const Unit& unit,int grade);
template<class T> T bounded(T v,T lo,T hi) {return std::max(lo,std::min(v,hi));}
inline int rounded(double v) {return int(std::floor(v+0.5));}
int autoSeconds(const std::string& text);
double wordMatch(const std::string& target,const std::string& heard);
std::string feedback(int score);
int basicSimilarity(const Audio& recording,const Audio& reference);
class Lexicon {
    typedef std::vector<std::vector<int> > Variants;
    struct Data;
    std::shared_ptr<Data> data;
public:
    Lexicon();
    std::string pronunciation(const std::string& script,bool useEspeak=false) const;
    void validate(const std::string& script) const;
    Report passage(const std::vector<Line>& lines,const Logits& x) const;
    Report evaluate(const std::string& script,const Logits& logits) const;
};
class Speech {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    Speech();
    ~Speech();
    int prepareVoice(int speaker,Language::Value lang);
    void prepareRecognizer(Language::Value lang);
    void preparePronunciation();
    std::string pronunciation(const std::string& script,bool useEspeak=false) const;
    Audio speak(const std::string& text,int speaker=0,float speed=1.f,Language::Value lang=Language::English);
    std::string transcribe(const Audio& audio,Language::Value lang=Language::English);
    void clearExamples();
    Audio cachedExample(const Line& line,int speaker,float speed,Language::Value lang,int policy);
    Audio example(const Line& line,int speaker,float speed,Language::Value lang,int policy);
    Report passage(const std::vector<Line>& lines,const Audio& audio,Language::Value lang,int policy=Reference::Auto,float speed=1.f,
        std::function<void(const Report&)> scored=std::function<void(const Report&)>());
    Report assessPhones(const std::string& script,const Audio& audio);
    Report evaluate(const std::string& script,const Audio& audio,Mode::Value mode,bool study,Language::Value lang=Language::English,const Audio* recorded=NULL,int speaker=0,float speed=1.f);
};
}
