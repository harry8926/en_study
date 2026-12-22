#include "../client/src/speech/lesson.h"
#include <iostream>
#include <cstdlib>
#include <fstream>
#include <cassert>
#include <cstring>
#include <cmath>
#include <cstdint>
using namespace practice;
using namespace std;
static Logits fixture(string name) {
    ifstream f("app/tests/fixtures/"+name+".logits",ios::binary);
    auto next=[&] {
        unsigned char bytes[4]{};
        if(!f.read(reinterpret_cast<char*>(bytes),4)) throw runtime_error("Missing or short fixture");
        return uint32_t(bytes[0])<<24 | uint32_t(bytes[1])<<16 | uint32_t(bytes[2])<<8 | uint32_t(bytes[3]);
    };
    Logits x(next());
    for(auto& row:x) for(auto& v:row) { auto bits=next(); memcpy(&v,&bits,4); }
    return x;
}
int main(int argc,char**) {
    {
        vector<Unit> cards(2);
        cards[0].lines.push_back(parseUnitLine("B Good morning."));
        assert(promptRole(cards,"Good morning.",0)==1);
        assert(promptRole(cards,"Unlisted",2)==2);
        cards[1].lines.push_back(parseUnitLine("A Good morning."));
        assert(promptRole(cards,"Good morning.",2)==2);
    }
    assert(!Progression::advance(0,100,80,0,2,false));
    assert(Progression::advance(1,0,80,0,2,false));
    assert(!Progression::advance(2,79,80,0,2,false));
    assert(Progression::advance(2,80,80,0,2,false));
    assert(!Progression::advance(1,-1,80,0,2,false));
    assert(!Progression::advance(1,90,80,1,2,false));
    assert(!Progression::advance(1,90,80,2,2,false));
    assert(!Progression::advance(1,90,80,0,2,true));
    assert(localGuide(Language::Mandarin,"银行音乐",false)=="yín háng yīn yuè");
    assert(localGuide(Language::Mandarin,"你好",false,"test")=="test");
    assert(localGuide(Language::Russian,"Молоко",false).find("Молоко́")==0);
    Line plain=parseUnitLine("Look at that bright red bicycle!");
    assert(plain.speakerRole(2)==2 && plain.speakerVoice(Language::English,66)==66);
    Line legacy=parseUnitLine("B Your aunt learned to ride on that bike.");
    assert(legacy.role==1 && legacy.text=="Your aunt learned to ride on that bike.");
    Line paired=parseUnitLine("  A photo | Clara  ");
    assert(paired.text=="A photo" && paired.speakerRole(0)==2 && paired.voice<0);
    assert(parseUnitLine("Hello|B").role==1);
    assert(parseUnitLine("A photo|").text=="A photo");
    Line custom=parseUnitLine("Hello|0");
    assert(custom.speakerRole(1)==1 && custom.speakerVoice(Language::English,66)==0);
    assert(custom.speakerVoice(Language::English,66,true)==66);
    Line named=parseUnitLine("Hello | Ben | 903");
    assert(named.text=="Hello" && named.speakerRole(2)==1);
    assert(named.speakerVoice(Language::English,0)==903);
    assert(named.speakerVoice(Language::English,0,true)==0);
    assert(named.speakerVoice(Language::Mandarin,66,true)==0);
    assert(parseUnitLine("Hello|C|").speakerVoice(Language::English,42)==42);
    assert(parseUnitLine("Hello|903").speakerVoice(Language::English,4)==903);
    assert(parseUnitLine("Hello|66").speakerVoice(Language::Russian,4)==0);
    for(const char* bad:{"|Ben","Hello|904","Hello|-1","Hello|Ben|Clara","Hello|Unknown","Hi|C|904","Hi|D|12"}) {
        try {parseUnitLine(bad);assert(false);} catch(const runtime_error&) {}
    }
    auto units=readUnits();
    if(const char* root=getenv("UNIT_TEST_MATERIALS")) {
        auto customUnits=readUnits(Language::English,root);
        assert(customUnits.size()==units.size() && customUnits[0].lines.size()==6);
        assert(customUnits[1].lines.size()==units[1].lines.size());
        const auto& lines=customUnits[0].lines;
        assert(lines[0].role==0 && lines[1].role==1 && lines[2].role==2);
        assert(lines[2].speakerVoice(Language::English,4)==66 && lines[2].speakerVoice(Language::English,4,true)==4);
        assert(lines[3].speakerRole(1)==1 && lines[3].speakerRole(2)==2);
        assert(lines[4].speakerVoice(Language::English,4)==66 && lines[5].role==1);
        for(size_t i=0;i<lines.size();++i) assert(lines[i].text==units[0].lines[i].text);
    }
    Report diff;
    diff.compare("Look at that bright red bicycle!", "Look at that bride red bicycle.");
    assert(diff.differences.size()==1 && diff.differences[0].position==4);
    assert(diff.differences[0].expected=="bright" && diff.differences[0].heard=="bride");
    assert(rounded(diff.match)==83);
    diff.compare("a b c d", "b c d e");
    assert(diff.differences.size()==2 && diff.differences[0].heard.empty() && diff.differences[1].expected.empty());
    diff.compare("紅色自行車", "红色自行车");
    assert(diff.match==100 && diff.differences.empty());
    diff.compare("你好", "你们");
    assert(diff.differences.size()==1 && diff.differences[0].expected=="好" && diff.differences[0].heard=="们");
    diff.compare("Hello!", "");
    assert(diff.match==0 && diff.differences.size()==1);
    assert(wordMatch("Жёлтый шлем!", "желтый шлем")==100);
    assert(wordMatch("你好，世界！", "你 好世界")==100);
    assert(wordMatch("紅色自行車", "红色自行车")==100);
    assert(wordMatch("你好", "你们")==50);
    for(int k=1;k<=2;++k) {
        auto units=readUnits(Language::Value(k));
        assert(units.size()==5);
        for(auto& unit:units) {
            assert(unit.lines.size()==12);
            for(auto& line:unit.lines) {
                assert(wordMatch(line.text,line.text)==100);
                if(k==2) assert(!line.pinyin.empty());
            }
        }
    }
    Lexicon dict;
    dict.validate("I would like to improve my English.");
    assert(!dict.pronunciation("The software engineer built a telescope.").empty());
    if(getenv("TEST_ESPEAK")) {
        string ipa=dict.pronunciation("Hello, Zorbax!",true);
        assert(ipa.find("\xcb\x88")!=string::npos && ipa.find("z")!=string::npos);
        dict.validate("Zorbax");
        assert(!dict.pronunciation("Zorbax").empty());
    }
    assert(dict.pronunciation("Look!") == "/l\xca\x8ak/");
    assert(units.size()==5);
    for(auto& u:units) {
        assert(u.lines.size()==12);
        int counts[3]{};
        for(auto& line:u.lines) { counts[line.role]++; dict.validate(line.text); assert(!dict.pronunciation(line.text).empty()); }
        for(int n:counts) assert(n==4);
    }
    assert(autoSeconds("Hi!")==5 && autoSeconds("Let's make pancakes today!")==7);
    assert(wordMatch("Here you go, Dad.","HERE YOU GO DAD")==100);
    assert(wordMatch("This is a test.","This was a test")==75);
    string text=units[0].lines[0].text;
    auto good=dict.evaluate(text,fixture("bright"));
    auto other=dict.evaluate(text,fixture("bride"));
    Logits twice=fixture("bright"); auto extra=twice; twice.insert(twice.end(),extra.begin(),extra.end());
    auto both=dict.passage(vector<Line>(2,units[0].lines[0]),twice);
    assert(both.lineScores.size()==2 && both.score>90 && both.words.size()==good.words.size()*2);
    assert(both.words.back().phones.back().endMs>good.words.back().phones.back().endMs);
    for(int grade=1;grade<=GradeCount;grade++) assert(gradeLength(units[0],grade)==2*grade);
    assert(!good.heardPhones.empty() && good.heardPhones!=other.heardPhones);
    assert(Report::detectedPhones(fixture("bride"))==other.heardPhones);
    assert(Report().pronunciation<0 && good.pronunciation==good.score && both.pronunciation==both.score);
    assert(good.score==99 && other.score==94);
    auto phone=other.words[3].phones.back();
    assert(phone.ipa=="t" && phone.rival=="d" && phone.score()==1);
    int end=0;
    for(auto& word:good.words) for(auto& p:word.phones) {
        assert(p.startMs>=end && p.endMs>p.startMs);
        end=p.endMs;
    }
    bool rejected=false;
    try { dict.evaluate("Was she scared?",fixture("bright")); }
    catch(const runtime_error&) { rejected=true; }
    assert(rejected);
    cout<<"180 scripts and English GOP fixtures passed"<<endl;
    if(argc>1) {
        Speech speech;
        if(getenv("TEST_ESPEAK")) {
            string custom="Hello Zorbax, please open the window.";
            Audio sample=speech.speak(custom,4,1.f);
            Report result=speech.evaluate(custom,sample,Mode::Advanced,true);
            cout<<"Custom sentence: "<<result.score<<" / 100, "<<result.heard<<endl;
            assert(!result.words.empty() && result.pronunciation>=0);
        }
        for(int k=1;k<=2;++k) {
            auto lang=Language::Value(k);
            for(auto& unit:readUnits(lang)) {
                auto text=unit.lines.front().text;
                auto clip=speech.speak(text,66,1.f,lang);
                auto result=speech.evaluate(text,clip,Mode::Words,true,lang);
                cout<<text<<" -> "<<result.heard<<" ("<<result.match<<"%)"<<endl;
                assert(!result.heard.empty() && result.words.empty() && result.similarity>0);
            }
        }
        auto recorded=speech.evaluate(text,loadWave("english/tests/bride.wav"),Mode::Advanced,true);
        const auto& finalT=recorded.words[3].phones.back();
        cout<<"WAV: "<<recorded.score<<", /t/ "<<finalT.score()<<", alternate /"<<finalT.rival<<"/"<<endl;
        assert(finalT.score()<20 && finalT.rival=="d");
        Audio voice=speech.speak(text,4,.96f);
        Audio reading; vector<Line> script=units[0].lines;
        for(auto& l:script) { auto part=speech.speak(l.text,4,.96f); reading.insert(reading.end(),part.begin(),part.end()); reading.insert(reading.end(),3200,0.f); }
        auto whole=speech.passage(script,reading,Language::English);
        cout<<"Full reading: "<<reading.size()/16000.<<" seconds, "<<whole.score<<" / 100"<<endl;
        assert(reading.size()>240000 && !whole.heard.empty() && whole.lineScores.size()==12 && whole.score>50);
        assert(basicSimilarity(voice,voice)==100);
        auto result=speech.evaluate(text,voice,Mode::Advanced,false);
        cout<<"Piper -> HuBERT: "<<result.score<<" / 100, Whisper: "<<result.heard<<endl;
        assert(result.score>50 && !result.heard.empty());
        auto r=speech.evaluate(text,voice,Mode::Advanced,true);
        assert(r.score==result.score && !r.heard.empty() && r.match==wordMatch(text,r.heard));
        auto basic=speech.evaluate(text,voice,Mode::Basic,false);
        cout<<"Basic similarity "<<basic.similarity<<" / 100, word match "<<basic.match<<endl;
        assert(!basic.heardPhones.empty() && !basic.words.empty());
        auto words=speech.evaluate(text,voice,Mode::Words,false);
        assert(words.pronunciation==result.score);
        assert(words.score==words.match && !words.heardPhones.empty() && !words.words.empty());
        assert(basic.similarity>30 && abs(basic.score-.7*basic.similarity-.3*basic.match)<1e-5);
    }
}
