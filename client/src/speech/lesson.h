#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace practice {
static const char assets[] = "app/src/main/assets/";
static const char* const names[] = {"Anna","Ben","Clara"};
struct Language { enum Value { English, Russian, Mandarin }; };
std::string languageDir(Language::Value lang);
struct Mode { enum Value { Words, Basic, Advanced }; };
struct Line { int role; std::string text; };
struct Unit { std::string title, summary; std::vector<Line> lines; };
typedef std::vector<float> Audio;  // mono at 16 kHz, [-1,1]
typedef std::vector<std::array<float,43> > Logits;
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
struct Report {
    std::string heard;
    Report():match(0),score(0),similarity(0) {}
    double match, score; // 0..100
    int similarity;
    std::vector<Word> words;
};
std::vector<Unit> readUnits(Language::Value lang=Language::English);
#ifdef _WIN32
typedef std::wstring WavePath;
#else
typedef std::string WavePath;
#endif
Audio loadWave(const WavePath& path);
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
    std::string pronunciation(const std::string& script) const;
    void validate(const std::string& script) const;
    Report evaluate(const std::string& script,const Logits& logits) const;
};
class Speech {
    struct Impl;
    std::unique_ptr<Impl> impl;
public:
    Speech();
    ~Speech();
    std::string pronunciation(const std::string& script) const;
    Audio speak(const std::string& text,int speaker=0,float speed=1.f,Language::Value lang=Language::English);
    std::string transcribe(const Audio& audio,Language::Value lang=Language::English);
    Report evaluate(const std::string& script,const Audio& audio,Mode::Value mode,bool study,Language::Value lang=Language::English);
};
}
