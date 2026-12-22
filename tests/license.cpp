#include "../client/src/licensing/license.h"
#include <cassert>
#include <iostream>
using namespace licensing;
// Pass a test installation ID and the corresponding issued file.
// This test never changes the installation record.
int wmain(int argc,wchar_t** argv) {
    if(argc<3 || argc>4) return 2;
    const ULONGLONG start=100*Day;
    assert(daysLeft(start,start,start)==30);
    assert(daysLeft(start,start,start+Day)==29);
    assert(daysLeft(start,start,start+30*Day-1)==1);
    assert(daysLeft(start,start,start+30*Day)==0);
    assert(daysLeft(start,start+2*Day,start+Day)==0);
    assert(daysLeft(start,start,start-1)==0);
    Bytes license=readFile(argv[2]);
    std::wstring id=argv[1];
    assert(valid(id,license));
    if(argc==4) {
        assert(languageMask(license)==_wtoi(argv[3]));
        if(license.size()%SignatureSize) {
            Bytes altered=license;
            altered.back()=altered.back()==7?1:7;
            assert(!valid(id,altered));
            altered.pop_back();
            assert(!valid(id,altered));
        }
    }
    std::wstring other=id;
    other[0]=other[0]==L'A'?L'B':L'A';
    assert(!valid(other,license));
    license[3]^=1;
    assert(!valid(id,license));
    license.pop_back();
    assert(!valid(id,license));
    std::cout<<"Trial boundaries, rollback, valid license, wrong ID, changed and truncated files passed.\n";
    return 0;
}
