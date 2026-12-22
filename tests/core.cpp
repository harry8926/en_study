#include "../client/src/speech/lesson.h"
#include <iostream>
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
    auto units=readUnits();
    assert(wordMatch("Жёлтый шлем!", "желтый шлем")==100);
    assert(wordMatch("你好，世界！", "你 好世界")==100);
    assert(wordMatch("紅色自行車", "红色自行车")==100);
    assert(wordMatch("你好", "你们")==50);
    for(int k=1;k<=2;++k) {
        auto units=readUnits(Language::Value(k));
        assert(units.size()==5);
        for(auto& unit:units) {
            assert(unit.lines.size()==12);
            for(auto& line:unit.lines) assert(wordMatch(line.text,line.text)==100);
        }
    }
    Lexicon dict;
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
        for(int k=1;k<=2;++k) {
            auto lang=Language::Value(k);
            for(auto& unit:readUnits(lang)) {
                auto text=unit.lines.front().text;
                auto clip=speech.speak(text,66,1.f,lang);
                auto result=speech.evaluate(text,clip,Mode::Words,true,lang);
                cout<<text<<" -> "<<result.heard<<" ("<<result.match<<"%)"<<endl;
                assert(!result.heard.empty() && result.words.empty());
            }
        }
        auto recorded=speech.evaluate(text,loadWave("english/tests/bride.wav"),Mode::Advanced,true);
        const auto& finalT=recorded.words[3].phones.back();
        cout<<"WAV: "<<recorded.score<<", /t/ "<<finalT.score()<<", alternate /"<<finalT.rival<<"/"<<endl;
        assert(finalT.score()<20 && finalT.rival=="d");
        Audio voice=speech.speak(text,4,.96f);
        assert(basicSimilarity(voice,voice)==100);
        auto result=speech.evaluate(text,voice,Mode::Advanced,false);
        cout<<"Piper -> HuBERT: "<<result.score<<" / 100, Whisper: "<<result.heard<<endl;
        assert(result.score>50 && !result.heard.empty());
        auto r=speech.evaluate(text,voice,Mode::Advanced,true);
        assert(r.score==result.score && r.heard.empty());
        auto basic=speech.evaluate(text,voice,Mode::Basic,false);
        cout<<"Basic similarity "<<basic.similarity<<" / 100, word match "<<basic.match<<endl;
        assert(basic.similarity>30 && abs(basic.score-.7*basic.similarity-.3*basic.match)<1e-5);
    }
}
