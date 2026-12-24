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
int main(int argc,char** argv) {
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
    assert(parseUnitLine("Hello|Anna|66|greeting.mp3").reference=="greeting.mp3");
    assert(parseUnitLine("Hello|||greeting.mp3").voice==-1);
    for(const char* bad:{"Hi|||../bad.mp3","Hi|||voice.wav","Hi|||a/b.mp3","Hi|||x.mp3|b.mp3"}) {
        try {parseUnitLine(bad);assert(false);} catch(const runtime_error&) {}
    }
    const string mp3=projectDir()+"tests/bride.mp3";
    const Audio decoded=recordedExample(mp3,Reference::Auto);
    assert(decoded.size()>16000 && basicSimilarity(decoded,decoded)==100);
    assert(recordedExample(mp3,Reference::Piper).empty());
    assert(recordedExample(mp3+".missing",Reference::Auto).empty());
    assert(Reference::saved(2)==Reference::Auto && Reference::saved(1)==Reference::Piper);
    assert(recordedExample(mp3+".missing",2).empty());
    for(const string& bad:{projectDir()+"README.md"}) {
        try {recordedExample(bad,Reference::Auto);assert(false);} catch(const runtime_error&) {}
    }
    for(int k=0;k<3;++k) {
        const auto lang=Language::Value(k);
        const char* dir=k==0?"en":k==1?"ru":"zh";
        auto lesson=readUnits(lang,"dummy");
        assert(lesson[0].lines[0].reference==string("dummy/")+dir+"/1/001.mp3");
        auto line=lesson[0].lines[0];
        if(argc>1) {
            Speech fallback;
            assert(!fallback.example(line,0,1,lang,Reference::saved(2)).empty());
        }
        line.reference=mp3;
        Speech engine;
        assert(engine.example(line,0,1,lang,Reference::Auto)==decoded);
    }
    cout<<"MP3 reference lookup, playback and matching passed"<<endl;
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
    assert(named.speakerVoice(Language::Mandarin,66,true)==66);
    assert(parseUnitLine("Hello|C|").speakerVoice(Language::English,42)==42);
    assert(parseUnitLine("Hello|903").speakerVoice(Language::English,4)==903);
    assert(parseUnitLine("Hello|66").speakerVoice(Language::Russian,7)==0);
    assert(parseUnitLine("Hello|66").speakerVoice(Language::Russian,2)==2);
    assert(named.speakerVoice(Language::Mandarin,174)==174);
    assert(named.speakerVoice(Language::Mandarin,175)==0);
    for(const char* bad:{"|Ben","Hello|904","Hello|-1","Hello|Ben|Clara","Hello|Unknown","Hi|C|904","Hi|D|12"}) {
        try {parseUnitLine(bad);assert(false);} catch(const runtime_error&) {}
    }
    auto units=readUnits();
    if(const char* root=getenv("UNIT_TEST_MATERIALS")) {
        auto customUnits=readUnits(Language::English,root);
        assert(customUnits.size()==units.size() && customUnits[0].lines.size()==6);
        assert(customUnits[1].lines.size()==units[1].lines.size());
        const auto& plain=customUnits[2].lines;
        assert(plain.size()==5 && customUnits[2].title==units[2].title);
        for(int i=0;i<4;i++) {
            assert(plain[i].text=="Good morning!" && plain[i].role==(i<3?0:-1));
            assert(plain[i].voice==(i<2?66:-1));
            assert(plain[i].reference==string(root)+"/en/3/00"+char('1'+i)+".mp3");
        }
        assert(plain[4].text=="A good day.");
        const auto& lines=customUnits[0].lines;
        assert(lines[0].role==0 && lines[1].role==1 && lines[2].role==2);
        assert(lines[2].speakerVoice(Language::English,4)==66 && lines[2].speakerVoice(Language::English,4,true)==4);
        assert(lines[3].speakerRole(1)==1 && lines[3].speakerRole(2)==2);
        assert(lines[4].speakerVoice(Language::English,4)==66 && lines[5].role==1);
        for(size_t i=0;i<lines.size();++i) assert(lines[i].text==units[0].lines[i].text);
    }
    assert(silentTake(Audio()) && silentTake(Audio(16000,0.f)));
    assert(silentTake(Audio(16000,.001f)));
    assert(!silentTake(loadWave(projectDir()+"tests/bride.wav")));
    Report diff;
    diff.compare("Look at that bright red bicycle!", "");
    assert(diff.match==0 && diff.pronunciation<0 && diff.differences.size()==6);
    assert(diff.differences.front().expected=="look" && diff.differences.back().expected=="bicycle");
    diff.compare("你好世界", "");
    assert(diff.differences.size()==4 && diff.match==0);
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
        assert(units.size()==6);
        for(auto& unit:units) {
            assert(unit.lines.size()==12);
            for(auto& line:unit.lines) {
                assert(wordMatch(line.text,line.text)==100);
                if(k==2) assert(!line.pinyin.empty());
            }
        }
    }
    // Open each Study unit before initializing the larger scoring dictionary.
    Lexicon dict;
    // Conversations for grades 1 to 5: same shape in every language, all roles take turns.
    for(int k=0;k<3;++k) {
        auto lang=Language::Value(k);
        auto grades=readConversations(lang,"materials");
        assert(grades.size()==GradeCount-1);
        size_t previous=0;
        for(size_t g=0;g<grades.size();++g) {
            assert(grades[g].size()==5);
            const size_t length=grades[g].front().lines.size();
            assert(length>=previous && length<=12);
            previous=length;
            for(auto& unit:grades[g]) {
                assert(unit.lines.size()==length);
                int counts[3]{};
                for(auto& line:unit.lines) {
                    assert(line.role>=0);
                    counts[line.role]++;
                    assert(wordMatch(line.text,line.text)==100 && autoSeconds(line.text)<=30);
                    if(lang==Language::Mandarin) assert(!line.pinyin.empty());
                    if(lang==Language::English) {
                        dict.validate(line.text);
                        assert(!dict.pronunciation(line.text).empty());
                    }
                }
                for(int n:counts) assert(n>=1);
            }
        }
        assert(grades[1][2].lines[3].reference==string("materials/")+(k==0?"en":k==1?"ru":"zh")+"/conversation/2/3/004.mp3");
    }
    for(const auto& u:units) for(const auto& l:u.lines)
        assert(!dict.pronunciation(l.text).empty());
    // Distinguish shared prefixes, alternate pronunciations and unsorted CMU entries.
    assert(dict.pronunciation("Read") == "/\xc9\xb9\xc9\x9b" "d/");
    assert(dict.pronunciation("Reader") == "/\xc9\xb9id\xc9\x9d/");
    assert(dict.pronunciation("Stilted") == "/st\xc9\xaa" "lt\xc9\xaa" "d/");
    dict.validate("Read reader stilted");
    assert(dict.pronunciation("Read") == "/\xc9\xb9\xc9\x9b" "d/");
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
    cout<<"204 scripts and English GOP fixtures passed"<<endl;
    if(argc>1 && string(argv[1])=="prepare") {
        Speech speech;
        for(int k: {0,1,2,0}) {
            auto lang=Language::Value(k);
            const string phrase=readUnits(lang).front().lines.front().text;
            speech.prepareRecognizer(lang);
            speech.prepareVoice(0,lang);
            if(lang==Language::English) speech.preparePronunciation();
            Line example;
            example.text=phrase;
            Audio clip=speech.cachedExample(example,0,1.f,lang,Reference::Auto);
            assert(speech.cachedExample(example,0,1.f,lang,Reference::Piper)==clip);
            example.reference=mp3;
            assert(speech.cachedExample(example,0,1.f,lang,Reference::Auto)==decoded);
            assert(speech.cachedExample(example,0,1.f,lang,Reference::Piper)==clip);
            speech.clearExamples();
            assert(!clip.empty() && !speech.transcribe(clip,lang).empty());
            if(lang==Language::English) assert(speech.assessPhones(phrase,clip).pronunciation>=0);
            cout<<"Prepared speech and recognition passed for language "<<k<<endl;
        }
        return 0;
    }
    if(argc>1 && string(argv[1])=="test-review") {
        Speech speech;
        Report answer=speech.assessPhones(text,loadWave(projectDir()+"tests/bride.wav"));
        answer.compare(text,"Look at that bride red bicycle!");
        assert(rounded(answer.match)==83 && answer.differences.size()==1);
        assert(answer.differences.front().expected=="bright");
        assert(answer.pronunciation>=0 && answer.words.size()==6);
        const Phone& ending=answer.words[3].phones.back();
        assert(ending.score()<60 && ending.ipa=="t" && ending.rival=="d");
        cout<<"Test review: word match "<<rounded(answer.match)<<", GOP "<<answer.pronunciation
            <<", /t/ vs /d/ "<<ending.score()<<endl;
        return 0;
    }
    if(argc>1 && string(argv[1])=="russian-voices") {
        Speech speech;
        Line row=parseUnitLine("Доброе утро! Сегодня прекрасная погода.|Anna|66");
        row.reference=mp3+".missing";
        Audio previous;
        for(int id:{0,1,2,3,4,5,6,0}) {
            int speaker=row.speakerVoice(Language::Russian,id);
            assert(speaker==id);
            Audio clip=speech.example(row,speaker,1.f,Language::Russian,Reference::Auto);
            double energy=0;
            for(float v:clip) energy+=v*v;
            assert(isfinite(energy) && energy>.01 && clip.size()>1600 && clip!=previous);
            if(const char* dir=getenv("PREVIEW_DIR")) {
                ofstream out(string(dir)+"/"+to_string(id)+".f32",ios::binary);
                out.write(reinterpret_cast<const char*>(clip.data()),clip.size()*sizeof(float));
            }
            string heard=speech.transcribe(clip,Language::Russian);
            cout<<"Russian option "<<id<<" -> "<<heard<<endl;
            assert(!heard.empty());
            previous.swap(clip);
        }
        return 0;
    }
    if(argc>1) {
        Speech speech;
        Line example=parseUnitLine("Good morning! It is a beautiful day.|Anna|66");
        example.reference=mp3+".missing";
        Audio previous;
        for(int model:{1,2,0,1}) {
            int configured=EnglishVoice::choice(model,4);
            int speaker=example.speakerVoice(Language::English,configured);
            assert(speaker==(model==1?EnglishVoice::Lessac:model==2?EnglishVoice::Ryan:66));
            Audio clip=speech.example(example,speaker,1.f,Language::English,Reference::Auto);
            double energy=0;
            for(float v:clip) energy+=v*v;
            assert(isfinite(energy) && energy>.01 && clip.size()>1600 && clip!=previous);
            if(model) assert(example.speakerVoice(Language::English,configured,true)==speaker);
            cout<<"English model "<<model<<" generated "<<clip.size()<<" samples"<<endl;
            if(const char* dir=getenv("PREVIEW_DIR")) {
                ofstream out(string(dir)+"/"+to_string(model)+".f32",ios::binary);
                out.write(reinterpret_cast<const char*>(clip.data()),clip.size()*sizeof(float));
            }
            previous.swap(clip);
        }
        if(string(argv[1])=="english-voices") return 0;
        for(int k=1;k<=2;++k) {
            auto lang=Language::Value(k);
            string phrase=readUnits(lang)[0].lines[0].text;
            for(int choice:{0,1,k==1?2:174,0}) {
                auto audio=speech.speak(phrase,choice,1.f,lang);
                assert(audio.size()>1600);
                cout<<"Language "<<k<<" voice option "<<choice<<" samples "<<audio.size()<<endl;
            }
        }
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
                auto clip=speech.speak(text,0,1.f,lang);
                auto direct=speech.evaluate(text,clip,Mode::Words,true,lang,&clip);
                assert(direct.similarity==100 && direct.source=="MP3" && direct.score==direct.match);
                auto result=speech.evaluate(text,clip,Mode::Words,true,lang);
                cout<<text<<" -> "<<result.heard<<" ("<<result.match<<"%)"<<endl;
                assert(!result.heard.empty() && result.words.empty() && result.similarity>0 && result.source=="Piper");
            }
        }
        auto recorded=speech.evaluate(text,loadWave(projectDir()+"tests/bride.wav"),Mode::Advanced,true,Language::English,&decoded);
        cout<<"WAV vs MP3 similarity "<<recorded.similarity<<endl;
        assert(recorded.similarity>60 && recorded.source=="MP3" && recorded.score==recorded.pronunciation);
        const auto& finalT=recorded.words[3].phones.back();
        cout<<"WAV: "<<recorded.score<<", /t/ "<<finalT.score()<<", alternate /"<<finalT.rival<<"/"<<endl;
        assert(finalT.score()<20 && finalT.rival=="d");
        Audio voice=speech.speak(text,4,.96f);
        Audio reading; vector<Line> script=units[0].lines;
        for(auto& l:script) { auto part=speech.speak(l.text,4,.96f); reading.insert(reading.end(),part.begin(),part.end()); reading.insert(reading.end(),3200,0.f); }
        auto whole=speech.passage(script,reading,Language::English);
        // A short take must publish transcript feedback before reference comparison.
        auto shortScript=script;
        for(auto& line:shortScript) line.reference=projectDir()+"tests/bride.mp3";
        bool shown=false;
        auto partial=speech.passage(shortScript,loadWave(projectDir()+"tests/bride.wav"),Language::English,
            Reference::Auto,1.f,[&](const Report& r) {
                assert(r.similarity<0 && r.pronunciation<0 && !r.heard.empty());
                assert(r.score==r.match && !r.differences.empty());
                shown=true;
            });
        assert(shown && partial.similarity>=0);
        assert(whole.source=="Piper" && whole.similarity>=0);
        cout<<"Full reading: "<<reading.size()/16000.<<" seconds, "<<whole.score<<" / 100"<<endl;
        assert(reading.size()>240000 && !whole.heard.empty() && whole.lineScores.size()==12 && whole.score>50);
        assert(basicSimilarity(voice,voice)==100);
        auto result=speech.evaluate(text,voice,Mode::Advanced,false);
        cout<<"Piper -> HuBERT: "<<result.score<<" / 100, Whisper: "<<result.heard<<endl;
        assert(result.score>50 && !result.heard.empty());
        auto r=speech.evaluate(text,voice,Mode::Advanced,true);
        assert(r.source=="Piper" && r.similarity>=0);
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
