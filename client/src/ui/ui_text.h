#pragma once
// Texts of the interface. They are in the STRINGTABLE of EnglishPractice.rc, with
// their names in resource.h. Edit them there or in the Visual Studio resource editor.
//
//     label(dc, x, y, w, h, uiText(IDS_YOUR_SCORE), brand, ink);
#include <windows.h>
#include <algorithm>
#include <string>
#include <vector>
#include "../../resource.h"

#define TEXT_FIRST_ID 2000 // numbers of the texts in resource.h
#define TEXT_LAST_ID 2999
#define TEXT_MAX_LETTERS 1024

class TextTable {
    std::vector<std::wstring> texts;
public:
    TextTable():texts(TEXT_LAST_ID-TEXT_FIRST_ID+1) {
        wchar_t text[TEXT_MAX_LETTERS];
        for(size_t i=0;i<texts.size();++i) {
            int length=LoadStringW(GetModuleHandleW(NULL),UINT(TEXT_FIRST_ID+i),text,TEXT_MAX_LETTERS);
            if(length>0) texts[i].assign(text,length);
        }
    }
    const wchar_t* find(int id) const {
        return id>=TEXT_FIRST_ID && id<=TEXT_LAST_ID?texts[id-TEXT_FIRST_ID].c_str():L"";
    }
};
// All texts are read once. The result stays valid until the program ends.
inline const wchar_t* uiText(int id) {
    static const TextTable table;
    return table.find(id);
}
// The file types of an Open or Save dialog. The resource separates them with |.
inline std::wstring fileFilter(int id) {
    std::wstring filter=uiText(id);
    std::replace(filter.begin(),filter.end(),L'|',L'\0');
    return filter;
}
