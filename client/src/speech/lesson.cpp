#include "lesson.h"
#include <algorithm>
#include <cmath>
#include <fstream>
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
const int blank=40;
const double neg=-numeric_limits<double>::infinity();

// Compare Traditional and Simplified forms in the Mandarin lessons.
map<string,string> lessonVariants() {
    ifstream input((languageDir(Language::Mandarin)+"variants.txt").c_str());
    map<string,string> variants;
    for(string from,to;input>>from>>to;) variants[from]=to;
    return variants;
}
// Group Russian letters into words. Compare Han characters individually.
vector<string> tokens(string text) {
    string normalized;
    for(size_t i=0;i<text.size();++i) {
        unsigned char c=text[i];
        if(c<128) {normalized+=text[i];continue;}
        unsigned cp=0;
        if((c&224)==192 && i+1<text.size()) {
            cp=((c&31)<<6)|(text[i+1]&63); ++i;
        } else if((c&240)==224 && i+2<text.size()) {
            cp=((c&15)<<12)|((text[i+1]&63)<<6)|(text[i+2]&63); i+=2;
        }
        if(cp==0x401 || cp==0x451) cp=0x435;
        if(cp>=0x410 && cp<=0x42f) cp+=32;
        if(cp>=0x430 && cp<=0x44f) {
            normalized+=char(192|(cp>>6)); normalized+=char(128|(cp&63));
        } else if(cp>=0x3400 && cp<=0x9fff) {
            static const map<string,string> variants=lessonVariants();
            const string han=text.substr(i-2,3);
            auto it=variants.find(han);
            normalized+=" "+(it==variants.end()?han:it->second)+" ";
        } else normalized+=' ';
    }
    text.swap(normalized);
    for(size_t i=0;i<text.size();++i) {
        char& c=text[i];
        if(c>='A' && c<='Z') c=char(c+32);
        if((unsigned char)c>=128) continue;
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
void retry() { throw runtime_error("Could not align speech. Read the entire line once in a quiet place."); }
vector<Phone> alignPhones(const Logits& x,const IDs& p) {
    int n=int(p.size());
    Path path(x.size(),vector<unsigned char>(2*n+1));
    auto end=trellis(x,p,false,&path).back();
    int s=end.back()>end[2*n-1] ? 2*n : 2*n-1;
    if(!validNumber(end[s])) retry();
    vector<Phone> out(n,Phone());
    for(int t=int(x.size())-1;t>=0;--t) {
        if(s%2) {
            auto& ph=out[s/2];
            ph.startMs=20*t;
            if(!ph.endMs) ph.endMs=20*(t+1);
        }
        s-=path[t][s];
    }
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

int Phone::score() const { return int(rounded(100*exp(logGop))); }
int Word::score() const {
    double sum=0;
    for(size_t i=0;i<phones.size();++i) sum+=exp(phones[i].logGop);
    return phones.empty()?0:int(rounded(100*sum/phones.size()));
}
int autoSeconds(const string& s) { return max(5,3+int(tokens(s).size())); }
double wordMatch(const string& target,const string& heard) {
    auto normalize=[](string s) -> vector<string> {
        s.erase(remove(s.begin(),s.end(),'\''),s.end());
        return tokens(s);
    };
    auto a=normalize(target);
    auto b=normalize(heard);
    return a.empty()?0:max(0.,100.*(1.-double(distanceOf(a,b))/a.size()));
}
string feedback(int s) {
    return s==10?"Excellent!":s>=8?"Congratulations!":s>=6?"Good work!":
        s>=4?"Normal \xc2\xb7 Keep practicing":"Poor match \xc2\xb7 Try again";
}
string languageDir(Language::Value lang) {
    if(lang==Language::English) return assets;
    return lang==Language::Russian?"english/models/ru/":"english/models/zh/";
}
vector<Unit> readUnits(Language::Value lang) {
    string path=languageDir(lang)+"family.txt";
    ifstream input(path.c_str());
    vector<Unit> units;
    for(string s;getline(input,s);) {
        if(!s.empty() && s[s.size()-1]=='\r') s.resize(s.size()-1);
        if(s.empty() || s[0]=='#') continue;
        if(s[0]=='@') {
            auto i=s.find('|');
            if(i==string::npos) throw runtime_error("Invalid unit title.");
            Unit u; u.title=s.substr(1,i-1); u.summary=s.substr(i+1);
            units.push_back(u);
        } else {
            if(units.empty() || s.size()<3 || s[0]<'A' || s[0]>'C' || s[1]!=' ')
                throw runtime_error("Invalid script line.");
            Line line={s[0]-'A',s.substr(2)};
            units.back().lines.push_back(line);
        }
    }
    if(units.empty()) throw runtime_error("Missing "+path);
    for(size_t i=0;i<units.size();++i) {
        const Unit& u=units[i];
        for(int role=0;role<3;++role)
        if(u.lines.size()<11 || !any_of(u.lines.begin(),u.lines.end(),[&](const Line& l){return l.role==role;}))
            throw runtime_error("Each unit needs 11 or more lines and all three roles.");
    }
    return units;
}

struct Lexicon::Data { map<string,Variants> dict; };
Lexicon::Lexicon():data(make_shared<Data>()) {
    ifstream file(string(assets)+"study/lexicon.txt");
    if(!file) throw runtime_error("Missing study/lexicon.txt");
    for(string line;getline(file,line);) {
        string w,ph;
        istringstream input(line);
        if(!(input>>w)) continue;
        IDs ids;
        while(input>>ph) {
            auto i=find(arpa.begin(),arpa.end(),ph);
            if(i==arpa.end()) throw runtime_error("Unknown phoneme: "+ph);
            ids.push_back(int(i-arpa.begin()));
        }
        if(!ids.empty()) data->dict[w].push_back(ids);
    }
}
void Lexicon::validate(const string& text) const {
    auto words=tokens(text);
    if(words.empty()) throw runtime_error("Empty line.");
    for(size_t i=0;i<words.size();++i) if(!data->dict.count(words[i])) throw runtime_error("No pronunciation for "+words[i]);
}
string Lexicon::pronunciation(const string& text) const {
    auto words=tokens(text);
    if(words.empty()) return "";
    string result="/";
    for(size_t i=0;i<words.size();++i) {
        auto found=data->dict.find(words[i]);
        if(found==data->dict.end()) return "";
        if(i) result+=" ";
        const IDs& phones=found->second.front();
        for(size_t j=0;j<phones.size();++j) result+=ipa[phones[j]];
    }
    return result+"/";
}
Report Lexicon::evaluate(const string& script,const Logits& x) const {
    validate(script);
    auto words=tokens(script);
    vector<IDs> parts;
    for(size_t i=0;i<words.size();++i) parts.push_back(data->dict.at(words[i]).front());
    IDs greedy, target=flatten(parts);
    int prev=-1;
    for(size_t i=0;i<x.size();++i) {
        const auto& row=x[i];
        for(size_t j=0;j<row.size();++j) if(!validNumber(row[j])) retry();
        int q=int(max_element(row.begin(),row.end())-row.begin());
        if(q!=prev && q<39) greedy.push_back(q);
        prev=q;
    }
    if(greedy.size()<3 || distanceOf(greedy,target)>0.65*target.size()) retry();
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
    size_t index=0;
    for(size_t i=0;i<parts.size();++i) {
        Word w; w.text=words[i];
        for(size_t j=0;j<parts[i].size();++j) {
            result.score+=exp(phones[index].logGop);
            w.phones.push_back(phones[index++]);
        }
        result.words.push_back(w);
    }
    result.score=rounded(100*result.score/phones.size());
    return result;
}
} // namespace practice
