#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#include "lesson.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <set>
#include <fstream>
#include <iomanip>
#include <limits>
#include <map>
#include <numeric>
#include <sstream>
#include <stdexcept>

namespace practice {
using namespace std;
namespace {
bool validNumber(double x) {
    return x>=-numeric_limits<double>::max() && x<=numeric_limits<double>::max();
}
const char* const arpaData[]={"AA","AE","AH","AO","AW","AY","B","CH","D","DH","EH","ER","EY","F","G","HH","IH","IY","JH","K","L","M","N","NG","OW","OY","P","R","S","SH","T","TH","UH","UW","V","W","Y","Z","ZH"};
const vector<string> arpa(arpaData,arpaData+sizeof(arpaData)/sizeof(*arpaData));
const char* const ipaData[]={"\xc9\x91","\xc3\xa6","\xca\x8c","\xc9\x94","a\xca\x8a","a\xc9\xaa","b","t\xca\x83","d","\xc3\xb0","\xc9\x9b","\xc9\x9d","e\xc9\xaa","f","\xc9\xa1","h","\xc9\xaa","i","d\xca\x92","k","l","m","n","\xc5\x8b","o\xca\x8a","\xc9\x94\xc9\xaa","p","\xc9\xb9","s","\xca\x83","t","\xce\xb8","\xca\x8a","u","v","w","j","z","\xca\x92"};
const vector<string> ipa(ipaData,ipaData+sizeof(ipaData)/sizeof(*ipaData));
typedef vector<int> IDs;
typedef vector<vector<double> > Matrix;
const int blank=PHONE_BLANK;
const double neg=-numeric_limits<double>::infinity();

#include "english_phones.h"

// Compare Traditional and Simplified forms in the Mandarin lessons.
map<string,string> lessonVariants() {
    ifstream input((languageDir(Language::Mandarin)+FILE_CHINESE_VARIANTS).c_str());
    map<string,string> variants;
    for(string from,to;input>>from>>to;) variants[from]=to;
    return variants;
}
// Group Russian letters into words. Compare Han characters individually.
vector<string> tokens(string text) {
    string normalized;
    for(size_t i=0;i<text.size();++i) {
        unsigned char c=text[i];
        if(UTF8_IS_ONE_BYTE(c)) {normalized+=text[i];continue;}
        unsigned cp=0;
        if(UTF8_STARTS_TWO(c) && i+1<text.size()) {
            cp=UTF8_LETTER_OF_TWO(c,text[i+1]); ++i;
        } else if(UTF8_STARTS_THREE(c) && i+2<text.size()) {
            cp=UTF8_LETTER_OF_THREE(c,text[i+1],text[i+2]); i+=2;
        }
        if(cp==RIGHT_QUOTE || cp==LEFT_QUOTE) {normalized+='\'';continue;}
        if(cp==RUSSIAN_CAPITAL_YO || cp==RUSSIAN_SMALL_YO) cp=RUSSIAN_SMALL_YE;
        if(IS_RUSSIAN_CAPITAL(cp)) cp+=CAPITAL_TO_SMALL;
        if(IS_RUSSIAN_SMALL(cp)) {
            normalized+=UTF8_FIRST_BYTE(cp); normalized+=UTF8_SECOND_BYTE(cp);
        } else if(IS_CHINESE_CHARACTER(cp)) {
            static const map<string,string> variants=lessonVariants();
            const string han=text.substr(i-(UTF8_CHINESE_BYTES-1),UTF8_CHINESE_BYTES);
            auto it=variants.find(han);
            normalized+=" "+(it==variants.end()?han:it->second)+" ";
        } else normalized+=' ';
    }
    text.swap(normalized);
    for(size_t i=0;i<text.size();++i) {
        char& c=text[i];
        if(c>='A' && c<='Z') c=char(c+CAPITAL_TO_SMALL);
        if(!UTF8_IS_ONE_BYTE((unsigned char)c)) continue;
        if(!(c>='a' && c<='z') && !(c>='0' && c<='9') && c!='\'') c=' ';
    }
    vector<string> result;
    istringstream input(text);
    for(string w; input>>w;) result.push_back(w);
    return result;
}
template<class T> int distanceOf(const vector<T>& a,const vector<T>& b) {
    vector<int> cost(b.size()+1);
    for(size_t i=0;i<cost.size();++i) cost[i]=int(i);
    for(size_t i=0;i<a.size();++i) {
        const T& v=a[i];
        int diag=cost[0]++;
        for(size_t j=1;j<=b.size();++j) {
            int old=cost[j];
            cost[j]=min(min(old+1,cost[j-1]+1),diag+(v!=b[j-1]));
            diag=old;
        }
    }
    return cost.back();
}
double addLog(double a,double b) {
    if(a==neg || b==neg) return max(a,b);
    return max(a,b)+log(1.0+exp(-abs(a-b)));
}
IDs flatten(const vector<IDs>& parts) {
    IDs ids;
    for(size_t i=0;i<parts.size();++i) ids.insert(ids.end(),parts[i].begin(),parts[i].end());
    return ids;
}
typedef vector<vector<unsigned char> > Path;
// CTC chain: blank, phone 1, blank, phone 2, ... . A trace requests
// Viterbi alignment. Without it we sum the mass of all legal paths.
Matrix trellis(const Logits& x,const IDs& p,bool reverse=false,Path* trace=nullptr) {
    int T=int(x.size()), S=int(2*p.size()+1);
    Matrix a(T+1,vector<double>(S,neg));
    a[0][0]=0;
    for(int t=0;t<T;++t) {
        const auto& row=x[reverse ? T-1-t:t];
        for(int s=0;s<S;++s) {
            int k=reverse ? int(p.size())-1-s/2 : s/2;
            int id=(s%2) ? p[k] : blank;
            bool leap=s>=3 && s%2 && id!=p[k+(reverse?1:-1)];
            double stay=a[t][s], step=s ? a[t][s-1]:neg, jump=leap ? a[t][s-2]:neg;
            if(trace) {
                double best=max(max(stay,step),jump);
                (*trace)[t][s]=best==stay ? 0 : best==step ? 1 : 2;
                a[t+1][s]=best+row[id];
            } else a[t+1][s]=addLog(addLog(stay,step),jump)+row[id];
        }
    }
    return a;
}
double likelihood(const Logits& x,const IDs& p) {
    auto table=trellis(x,p);
    const auto& end=table.back();
    return p.empty() ? end.back() : addLog(end.back(),end[end.size()-2]);
}
// Combine prefix and suffix tables for each competing phone. Repeated
// labels must be separated by a blank. Logit normalizers cancel in GOP.
double substitute(const Logits& x,const IDs& p,int k,int q,const Matrix& f,const Matrix& b) {
    int left=2*k,right=2*(int(p.size())-k-1);
    double run=neg,total=neg;
    for(size_t t=0;t<x.size();++t) {
        double enter=f[t][left];
        if(left && p[k-1]!=q) enter=addLog(enter,f[t][left-1]);
        run=addLog(run,enter)+x[t][q];
        const auto& suffix=b[x.size()-1-t];
        double leave=suffix[right];
        if(right && p[k+1]!=q) leave=addLog(leave,suffix[right-1]);
        total=addLog(total,run+leave);
    }
    return total;
}
void retry() { throw AlignmentError(); }
vector<Phone> phoneTimes(const Logits& x,const IDs& p) {
    int n=int(p.size());
    Path path(x.size(),vector<unsigned char>(2*n+1));
    auto end=trellis(x,p,false,&path).back();
    int s=end.back()>end[2*n-1] ? 2*n : 2*n-1;
    if(!validNumber(end[s])) retry();
    vector<Phone> out(n,Phone());
    for(int t=int(x.size())-1;t>=0;--t) {
        if(s%2) {
            auto& ph=out[s/2];
            ph.startMs=PHONE_FRAME_MS*t;
            if(!ph.endMs) ph.endMs=PHONE_FRAME_MS*(t+1);
        }
        s-=path[t][s];
    }
    return out;
}
vector<Phone> alignPhones(const Logits& x,const IDs& p) {
    int n=int(p.size());
    vector<Phone> out=phoneTimes(x,p);
    auto f=trellis(x,p);
    auto b=trellis(x,p,true);
    for(int k=0;k<n;++k) {
        IDs drop=p;
        drop.erase(drop.begin()+k);
        double best=likelihood(x,drop), denom=best, target=neg;
        out[k].ipa=ipa[p[k]];
        for(int q=0;q<int(ipa.size());++q) {
            double value=substitute(x,p,k,q,f,b);
            denom=addLog(denom,value);
            if(q==p[k]) target=value;
            else if(value>best) { best=value; out[k].rival=ipa[q]; }
        }
        out[k].logGop=min(0.,target-denom);
    }
    return out;
}
} // namespace

int Phone::score() const { return int(rounded(SCORE_MAX*exp(logGop))); }
int Word::score() const {
    double sum=0;
    for(size_t i=0;i<phones.size();++i) sum+=exp(phones[i].logGop);
    return phones.empty()?0:int(rounded(SCORE_MAX*sum/phones.size()));
}
int autoSeconds(const string& s) { return max(AUTO_REPLY_MIN_SECONDS,
                                              AUTO_REPLY_EXTRA_SECONDS+int(tokens(s).size())); }
static vector<string> comparisonTokens(string s) {
    s.erase(remove(s.begin(),s.end(),'\''),s.end());
    return tokens(s);
}
static double matchPercent(size_t count,int edits) {
    return count?max(0.,double(SCORE_MAX)*(1.-double(edits)/count)):0.;
}
double wordMatch(const string& target,const string& heard) {
    vector<string> a=comparisonTokens(target);
    return matchPercent(a.size(),distanceOf(a,comparisonTokens(heard)));
}
// Apply the same 20 ms energy gate to microphone and imported Study audio.
bool silentTake(const Audio& samples) {
    const double limit=double(SILENCE_LEVEL)/SAMPLE_LIMIT;
    size_t first=samples.size(),last=0;
    for(size_t i=0;i<samples.size();i+=SILENCE_BLOCK_SAMPLES) {
        size_t end=min(i+SILENCE_BLOCK_SAMPLES,samples.size());
        double power=0;
        for(size_t j=i;j<end;++j) power+=double(samples[j])*samples[j];
        if(power>limit*limit*(end-i)) {
            first=min(first,i);
            last=end;
            if(last-first>=REPLY_MIN_SAMPLES) return false;
        }
    }
    return true;
}
void Report::compare(const string& target,const string& transcript) {
    heard=transcript;
    differences.clear();
    vector<string> a=comparisonTokens(target), b=comparisonTokens(heard);
    // Keep the edit path so feedback uses exactly the same costs as wordMatch.
    vector<vector<int> > d(a.size()+1,vector<int>(b.size()+1));
    for(size_t i=0;i<=a.size();++i) d[i][0]=int(i);
    for(size_t j=0;j<=b.size();++j) d[0][j]=int(j);
    for(size_t i=1;i<=a.size();++i)
        for(size_t j=1;j<=b.size();++j)
            d[i][j]=min(1+min(d[i-1][j],d[i][j-1]),d[i-1][j-1]+(a[i-1]!=b[j-1]));
    size_t i=a.size(),j=b.size();
    match=matchPercent(i,d[i][j]);
    while(i || j) {
        if(i && j && a[i-1]==b[j-1]) {--i;--j;continue;}
        Difference edit;
        if(i && j && d[i][j]==d[i-1][j-1]+1) {
            edit.expected=a[--i]; edit.heard=b[--j];
        } else if(i && d[i][j]==d[i-1][j]+1) edit.expected=a[--i];
        else edit.heard=b[--j];
        edit.position=int(i)+1;
        differences.push_back(edit);
    }
    reverse(differences.begin(),differences.end());
}
string feedback(int s) {
    return s==FEEDBACK_EXCELLENT_POINTS?MESSAGE_FEEDBACK_EXCELLENT:
        s>=FEEDBACK_CONGRATULATIONS_POINTS?MESSAGE_FEEDBACK_CONGRATULATIONS:
        s>=FEEDBACK_GOOD_POINTS?MESSAGE_FEEDBACK_GOOD:
        s>=FEEDBACK_NORMAL_POINTS?MESSAGE_FEEDBACK_NORMAL:MESSAGE_FEEDBACK_POOR;
}
string projectDir() {
    return ifstream(FOLDER_PROJECT FILE_PROJECT).good()?FOLDER_PROJECT:FOLDER_OLD_PROJECT;
}
// All projects in stt-dev share its coredata directory. An installed copy has no
// such directory and keeps the files in the places used by the setup program.
string modelDir() {
    return ifstream(FOLDER_SHARED_DATA FILE_LESSON_WORDS).good()?FOLDER_SHARED_DATA:assets;
}
string packDir() {
    return ifstream(FOLDER_SHARED_DATA FOLDER_RUSSIAN FILE_LESSONS).good()?
        FOLDER_SHARED_DATA:projectDir()+FOLDER_INSTALLED_MODELS;
}
string languageDir(Language::Value lang) {
    if(lang==Language::English) return assets;
    return packDir()+(lang==Language::Russian?FOLDER_RUSSIAN:FOLDER_MANDARIN);
}
// The bucket offsets and UTF-8 records are generated by tools_readings.py.
// Only read the requested buckets, especially for the large Russian lexicon.
class ReadingIndex {
    ifstream file;
    static unsigned offset(const unsigned char* b) {
        return b[0]+256u*b[1]+65536u*b[2]+16777216u*b[3];
    }
public:
    ReadingIndex(Language::Value lang):file((languageDir(lang)+FILE_READINGS).c_str(),ios::binary) {}
    string findWord(const string& key) {
        unsigned hash=0;
        for(size_t i=0;i<key.size();++i) hash=(hash*HASH_FACTOR+(unsigned char)key[i])&(READING_BUCKETS-1);
        unsigned char buf[2*READING_OFFSET_BYTES];
        if(!file.seekg(hash*READING_OFFSET_BYTES) || !file.read(reinterpret_cast<char*>(buf),sizeof buf)) return "";
        unsigned start=offset(buf),end=offset(buf+READING_OFFSET_BYTES);
        if(end<=start || end-start>READING_MAX_BYTES) return "";
        string records(end-start,' ');
        if(!file.seekg(start) || !file.read(&records[0],end-start)) return "";
        for(size_t i=0;i+2<=records.size();) {
            size_t n=(unsigned char)records[i],m=(unsigned char)records[i+1];
            i+=2;
            if(i+n+m>records.size()) break;
            if(records.compare(i,n,key)==0) return records.substr(i+n,m);
            i+=n+m;
        }
        return "";
    }
    string mandarin(const string& text) {
        string result;
        bool space=false;
        for(size_t i=0;i<text.size();) {
            size_t end=i;
            while(end+UTF8_CHINESE_BYTES<=text.size() &&
                  end<i+CHINESE_WORD_MAX_LETTERS*UTF8_CHINESE_BYTES) {
                unsigned char c=text[end],b=text[end+1];
                if(!UTF8_STARTS_CHINESE(c,b)) break;
                end+=UTF8_CHINESE_BYTES;
            }
            if(end==i) {result+=text[i++];space=false;continue;}
            string match;
            for(;end>i;end-=UTF8_CHINESE_BYTES) {
                match=findWord(text.substr(i,end-i));
                if(!match.empty()) break;
            }
            if(match.empty()) return "";
            if(space) result+=" ";
            result+=match; space=true; i=end;
        }
        return result;
    }
    string russian(const string& text) {
        string result;
        for(size_t i=0;i<text.size();) {
            size_t begin=i;
            string key;
            while(i+UTF8_RUSSIAN_BYTES<=text.size()) {
                unsigned char c=text[i],b=text[i+1];
                if(!UTF8_STARTS_RUSSIAN(c) || !UTF8_CONTINUES(b)) break;
                int cp=UTF8_LETTER_OF_TWO(c,b);
                if(cp==RUSSIAN_CAPITAL_YO) cp=RUSSIAN_SMALL_YO;
                if(IS_RUSSIAN_CAPITAL(cp)) cp+=CAPITAL_TO_SMALL;
                if(!IS_RUSSIAN_SMALL(cp) && cp!=RUSSIAN_SMALL_YO) break;
                key+=UTF8_FIRST_BYTE(cp);key+=UTF8_SECOND_BYTE(cp);i+=UTF8_RUSSIAN_BYTES;
            }
            if(i==begin) {result+=text[i++];continue;}
            string word=text.substr(begin,i-begin);
            int position=0;
            istringstream stress(findWord(key));
            if((stress>>position) && position>0 && size_t(position)*UTF8_RUSSIAN_BYTES<=word.size() &&
               key.find(UTF8_SMALL_YO)==string::npos) word.insert(position*UTF8_RUSSIAN_BYTES,UTF8_STRESS_MARK);
            result+=word;
        }
        return result;
    }
};

string localGuide(Language::Value lang,const string& text,bool ipaOnly,const string& curated) {
    if(!ipaOnly && !curated.empty()) return curated;
    ReadingIndex index(lang);
    if(!ipaOnly && lang==Language::Mandarin) {
        string value=index.mandarin(text);
        if(!value.empty()) return value;
    }
    string ipaText=phonemize(text,true,lang==Language::Russian?"ru":"cmn");
    if(!ipaText.empty()) ipaText="/"+ipaText+"/";
    if(lang==Language::Russian && !ipaOnly) return index.russian(text)+"  "+ipaText;
    return ipaText;
}

static string trimField(const string& field) {
    size_t first=field.find_first_not_of(" \t\r");
    if(first==string::npos) return "";
    return field.substr(first,field.find_last_not_of(" \t\r")-first+1);
}
Line parseUnitLine(const string& row) {
    Line line;
    string s=trimField(row);
    size_t sep=s.find('|');
    line.text=trimField(s.substr(0,sep));
    if(sep==string::npos) {
        // Original family.txt files prefix a role. A trailing | forces literal text.
        if(s.size()>=2 && s[0]>='A' && s[0]<='C' && s[1]==' ') {
            line.role=s[0]-'A';
            line.text=trimField(s.substr(2));
        }
    } else {
        size_t voiceSep=s.find('|',sep+1);
        string speaker=trimField(s.substr(sep+1,voiceSep-sep-1));
        for(int i=0;i<SPEAKER_COUNT;++i)
            if(speaker==names[i] || speaker==string(1,char('A'+i))) line.role=i;
        string id;
        if(voiceSep!=string::npos) {
            if(line.role<0 && !speaker.empty()) throw runtime_error(MESSAGE_SPEAKER_EXPECTED);
            size_t audioSep=s.find('|',voiceSep+1);
            id=trimField(s.substr(voiceSep+1,audioSep-voiceSep-1));
            if(audioSep!=string::npos) {
                string name=trimField(s.substr(audioSep+1));
                if(!name.empty()) {
                    if(name.size()<MP3_NAME_MIN_LETTERS || name.size()>MP3_NAME_MAX_LETTERS || name[0]=='.' ||
                       name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-. ")!=string::npos ||
                       name.substr(name.size()-strlen(MP3_ENDING))!=MP3_ENDING)
                        throw runtime_error(MESSAGE_MP3_NAME_EXPECTED);
                    line.reference=name;
                }
            }
        } else if(line.role<0) id=speaker;
        if(!id.empty()) {
            if(id.size()>ENGLISH_VOICE_MAX_DIGITS || id.find_first_not_of("0123456789")!=string::npos)
                throw runtime_error(MESSAGE_SPEAKER_OR_VOICE_EXPECTED);
            istringstream input(id);
            input>>line.voice;
            if(line.voice>=ENGLISH_VOICE_COUNT) throw runtime_error(MESSAGE_VOICE_NUMBER_LIMIT);
        }
    }
    if(line.text.empty()) throw runtime_error(MESSAGE_MISSING_SENTENCE);
    return line;
}
static vector<Unit> readUnitFile(istream& input,const string& path,Language::Value lang,map<string,string>& readings,const Unit* original=NULL) {
    vector<Unit> units;
    bool plain=false;
    int rowNumber=0;
    for(string s;getline(input,s);) {
        ++rowNumber;
        if(rowNumber==1 && s.compare(0,UTF8_FILE_MARK_BYTES,UTF8_FILE_MARK)==0) s.erase(0,UTF8_FILE_MARK_BYTES);
        s=trimField(s);
        if(s.empty() || s[0]=='#') continue;
        if(s[0]=='@') {
            auto i=s.find('|');
            if(i==string::npos || trimField(s.substr(1,i-1)).empty() || trimField(s.substr(i+1)).empty()) {
                ostringstream message;
                message<<path<<MESSAGE_LINE<<rowNumber<<MESSAGE_TITLE_EXPECTED;
                throw runtime_error(message.str());
            }
            Unit u; u.title=s.substr(1,i-1); u.summary=s.substr(i+1);
            units.push_back(u);
        } else {
            if(units.empty() && original) {
                Unit u;
                u.title=original->title;
                u.summary=original->summary;
                units.push_back(u);
                plain=true;
            }
            if(units.empty()) throw runtime_error(MESSAGE_TITLE_BEFORE_SENTENCES);
            Line line;
            // Headerless overrides use literal text, including an initial "A ".
            try {line=parseUnitLine(plain && s.find('|')==string::npos ? s+"|" : s);}
            catch(const runtime_error& error) {
                ostringstream message;
                message<<path<<MESSAGE_LINE<<rowNumber<<": "<<error.what();
                throw runtime_error(message.str());
            }
            if(lang==Language::Mandarin) line.pinyin=readings[line.text];
            units.back().lines.push_back(line);
        }
    }
    if(units.empty()) throw runtime_error(MESSAGE_MISSING_OR_EMPTY_LESSON+path);
    for(size_t i=0;i<units.size();++i) {
        if(units[i].lines.empty()) throw runtime_error(MESSAGE_EMPTY_UNIT+units[i].title);
    }
    return units;
}
static const char* languageCode(Language::Value lang) {
    return lang==Language::English?"en":lang==Language::Russian?"ru":"zh";
}
static map<string,string> readPinyin(const string& path) {
    map<string,string> readings;
    ifstream file(path.c_str());
    for(string row;getline(file,row);) {
        if(!row.empty() && row[row.size()-1]=='\r') row.resize(row.size()-1);
        size_t sep=row.find('|');
        if(sep!=string::npos) readings[row.substr(0,sep)]=row.substr(sep+1);
    }
    return readings;
}
vector<vector<Unit> > readConversations(Language::Value lang,const string& materials) {
    const string code=languageCode(lang),folder=packDir()+code+FOLDER_CONVERSATION;
    map<string,string> readings;
    if(lang==Language::Mandarin) readings=readPinyin(folder+FILE_PINYIN);
    vector<vector<Unit> > grades;
    for(int grade=1;grade<GradeCount;++grade) {
        ostringstream name;
        name<<folder<<grade<<".txt";
        ifstream input(name.str().c_str());
        grades.push_back(readUnitFile(input,name.str(),lang,readings));
        if(materials.empty()) continue;
        vector<Unit>& units=grades.back();
        for(size_t i=0;i<units.size();++i)
            for(size_t j=0;j<units[i].lines.size();++j) {
                Line& entry=units[i].lines[j];
                ostringstream audio;
                audio<<materials<<"/"<<code<<FOLDER_CONVERSATION<<grade<<"/"<<i+1<<"/";
                if(entry.reference.empty()) audio<<setfill('0')<<setw(MP3_NUMBER_DIGITS)<<j+1<<MP3_ENDING;
                else audio<<entry.reference;
                entry.reference=audio.str();
            }
    }
    return grades;
}
vector<Unit> readUnits(Language::Value lang,const string& materials) {
    string path=languageDir(lang)+FILE_LESSONS;
    ifstream input(path.c_str());
    map<string,string> readings;
    if(lang==Language::Mandarin) readings=readPinyin(languageDir(lang)+FILE_PINYIN);
    vector<Unit> units=readUnitFile(input,path,lang,readings);
    if(!materials.empty()) {
        const char* code=languageCode(lang);
        for(size_t i=0;i<units.size();++i) {
            ostringstream file;
            file<<materials<<"/"<<code<<"/"<<i+1<<".txt";
            ifstream custom(file.str().c_str());
            if(custom) {
                vector<Unit> replacement=readUnitFile(custom,file.str(),lang,readings,&units[i]);
                if(replacement.size()!=1) throw runtime_error(MESSAGE_EXPECTED_ONE_UNIT_IN+file.str());
                units[i]=replacement.front();
            }
            for(size_t j=0;j<units[i].lines.size();++j) {
                Line& entry=units[i].lines[j];
                ostringstream audio;
                audio<<materials<<"/"<<code<<"/"<<i+1<<"/";
                if(entry.reference.empty()) audio<<setfill('0')<<setw(MP3_NUMBER_DIGITS)<<j+1<<MP3_ENDING;
                else audio<<entry.reference;
                entry.reference=audio.str();
            }
        }
    }
    return units;
}

struct Lexicon::Data {
    map<string,Variants> dict;
    map<string,string> estimates;
    map<string,int> id;
    set<string> checkedWords;
    string cmu;
    vector<vector<size_t> > offsets;
    bool indexed;

    Data():indexed(false) {
        for(size_t n=0;n<arpa.size();++n) id[arpa[n]]=int(n);
    }
    void add(const string& line) {
        istringstream input(line);
        string w,ph;
        if(!(input>>w) || w[0]=='#') return;
        size_t variant=w.find('(');
        if(variant!=string::npos) w.resize(variant);
        IDs ids;
        while(input>>ph && ph[0]!='#') {
            if(ph[ph.size()-1]>='0' && ph[ph.size()-1]<='2') ph.resize(ph.size()-1);
            if(!id.count(ph)) throw runtime_error(MESSAGE_UNKNOWN_PHONEME+ph);
            ids.push_back(id[ph]);
        }
        if(ids.empty()) return;
        Variants& list=dict[w];
        if(find(list.begin(),list.end(),ids)==list.end()) list.push_back(ids);
    }

    // Index byte offsets only. CMUdict contains out-of-order words and numbered
    // alternatives, so retain file order and compare the complete headword.
    static unsigned bucket(const char* word) {
        unsigned hash=0;
        while(*word && *word!='(' && *word!=' ' && *word!='\t' && *word!='\n' && *word!='\r')
            hash=hash*HASH_FACTOR+static_cast<unsigned char>(*word++);
        return hash%CMU_BUCKETS;
    }
    void indexCmu() {
        offsets.resize(CMU_BUCKETS);
        indexed=true;
        ifstream file((packDir()+FILE_CMU_DICTIONARY).c_str(),ios::binary);
        if(!file) return;
        ostringstream bytes;
        bytes<<file.rdbuf();
        cmu=bytes.str();
        const char* base=cmu.c_str();
        for(const char* row=base;*row;) {
            offsets[bucket(row)].push_back(row-base);
            const char* end=strchr(row,'\n');
            if(!end) break;
            row=end+1;
        }
    }
    void lookup(const string& word) {
        if(checkedWords.count(word)) return;
        if(!indexed) indexCmu();
        const vector<size_t>& entries=offsets[bucket(word.c_str())];
        for(size_t i=0;i<entries.size();++i) {
            const char* row=cmu.c_str()+entries[i];
            if(strncmp(row,word.c_str(),word.size())!=0) continue;
            char next=row[word.size()];
            if(next!=' ' && next!='(' && next!='\t') continue;
            const char* end=strchr(row,'\n');
            add(string(row,end ? end-row : strlen(row)));
        }
        checkedWords.insert(word);
    }
};
Lexicon::Lexicon():data(make_shared<Data>()) {
    ifstream file((modelDir()+FILE_LESSON_WORDS).c_str());
    if(!file) throw runtime_error(MESSAGE_MISSING FILE_LESSON_WORDS);
    for(string line;getline(file,line);) data->add(line);
}
void Lexicon::validate(const string& text) const {
    auto words=tokens(text);
    if(words.empty()) throw runtime_error(MESSAGE_EMPTY_LINE);
    for(size_t i=0;i<words.size();++i) {
        // Scoring needs all alternatives, including those for lesson words.
        data->lookup(words[i]);
        if(data->dict.count(words[i])) continue;
        IDs estimate=estimatedPhones(words[i]);
        if(estimate.empty()) throw AlignmentError();
        data->dict[words[i]].push_back(estimate);
        data->estimates[words[i]]=phonemize(words[i],true);
    }
}
string Lexicon::pronunciation(const string& text,bool useEspeak) const {
    if(useEspeak) {
        string spoken=phonemize(text,true);
        return spoken.empty()?"":"/"+spoken+"/";
    }
    auto words=tokens(text);
    if(words.empty()) return "";
    string result="/";
    for(size_t i=0;i<words.size();++i) {
        // The bundled lesson pronunciation has priority. Opening a standard
        // unit needs only the small lesson lexicon, even on a Debug build.
        if(!data->dict.count(words[i])) data->lookup(words[i]);
        auto found=data->dict.find(words[i]);
        if(i) result+=" ";
        if(data->estimates.count(words[i])) {result+=data->estimates.at(words[i]);continue;}
        if(found==data->dict.end()) {
            string estimate=phonemize(words[i],true);
            if(estimate.empty()) return pronunciation(text,true);
            result+=estimate;
            continue;
        }
        const IDs& phones=found->second.front();
        for(size_t j=0;j<phones.size();++j) result+=ipa[phones[j]];
    }
    return result+"/";
}
int gradeLength(const Unit& unit,int grade) {
    int count=int(unit.lines.size());
    return grade==GradeCount?count:min(count,SENTENCES_PER_GRADE*grade);
}

// Align the uninterrupted reading once. Use boundaries between phones to
// restrict the expensive alternative-pronunciation and GOP passes to one line.
Report Lexicon::passage(const vector<Line>& lines,const Logits& x) const {
    IDs ids;
    vector<size_t> ends;
    for(size_t i=0;i<lines.size();++i) {
        validate(lines[i].text);
        vector<string> words=tokens(lines[i].text);
        for(size_t j=0;j<words.size();++j) {
            const IDs& phones=data->dict.at(words[j]).front();
            ids.insert(ids.end(),phones.begin(),phones.end());
        }
        ends.push_back(ids.size());
    }
    if(ids.empty() || x.size()<ids.size()) retry();
    vector<Phone> times=phoneTimes(x,ids);
    Report total;
    size_t start=0;
    for(size_t i=0;i<lines.size();++i) {
        size_t k=ends[i];
        size_t end=k==ids.size()?x.size():(times[k-1].endMs+times[k].startMs)/(2*PHONE_FRAME_MS);
        Report part;
        try {
            part=evaluate(lines[i].text,Logits(x.begin()+start,x.begin()+end));
        } catch(const AlignmentError&) {
            // An unalignable line receives zero rather than disappearing from the average.
            total.lineScores.push_back(-1);
            start=end;
            continue;
        }
        total.lineScores.push_back(rounded(part.score));
        total.score+=part.score;
        if(!total.heardPhones.empty()) total.heardPhones+="  |  ";
        total.heardPhones+=part.heardPhones;
        for(size_t j=0;j<part.words.size();++j) {
            Word& word=part.words[j];
            for(size_t q=0;q<word.phones.size();++q) {
                word.phones[q].startMs+=int(start)*PHONE_FRAME_MS;
                word.phones[q].endMs+=int(start)*PHONE_FRAME_MS;
            }
            total.words.push_back(word);
        }
        start=end;
    }
    if(total.words.empty()) retry();
    total.pronunciation=total.score=rounded(total.score/lines.size());
    return total;
}

static IDs decodedPhones(const Logits& x) {
    IDs greedy;
    int prev=-1;
    for(size_t i=0;i<x.size();++i) {
        const auto& row=x[i];
        for(size_t j=0;j<row.size();++j) if(!validNumber(row[j])) retry();
        int q=int(max_element(row.begin(),row.end())-row.begin());
        if(q!=prev && q<PHONE_COUNT) greedy.push_back(q);
        prev=q;
    }
    return greedy;
}
static string ipaSequence(const IDs& phones) {
    string text;
    for(size_t i=0;i<phones.size();++i) {
        if(i) text+=' ';
        text+=ipa[phones[i]];
    }
    return text;
}
string Report::detectedPhones(const Logits& frames) {
    return ipaSequence(decodedPhones(frames));
}

Report Lexicon::evaluate(const string& script,const Logits& x) const {
    validate(script);
    auto words=tokens(script);
    vector<IDs> parts;
    for(size_t i=0;i<words.size();++i) parts.push_back(data->dict.at(words[i]).front());
    IDs greedy=decodedPhones(x), target=flatten(parts);
    if(greedy.size()<ALIGN_MIN_PHONES || distanceOf(greedy,target)>ALIGN_MAX_DIFFERENCE*target.size()) retry();
    for(size_t i=0;i<words.size();++i) {
        auto& choices=data->dict.at(words[i]);
        if(choices.size()<2) continue;
        double best=neg;
        IDs chosen=parts[i];
        for(size_t j=0;j<choices.size();++j) {
            const IDs& candidate=choices[j];
            parts[i]=candidate;
            double v=likelihood(x,flatten(parts));
            if(v>best) { best=v; chosen=candidate; }
        }
        parts[i]=chosen;
    }
    auto phones=alignPhones(x,flatten(parts));
    Report result;
    result.heardPhones=ipaSequence(greedy);
    size_t index=0;
    for(size_t i=0;i<parts.size();++i) {
        Word w; w.text=words[i];
        for(size_t j=0;j<parts[i].size();++j) {
            result.score+=exp(phones[index].logGop);
            w.phones.push_back(phones[index++]);
        }
        result.words.push_back(w);
    }
    result.pronunciation=result.score=rounded(SCORE_MAX*result.score/phones.size());
    return result;
}
} // namespace practice
