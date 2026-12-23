#pragma once
#include "server.h"

namespace ep {
// Match backend/services/grading.js. The test scripts use BMP characters.
inline Parts readingTokens(const string& value, string* language = NULL) {
    Parts out;
    string word;
    if (language) language->clear();
    for (size_t i = 0; i < value.size();) {
        size_t start = i;
        unsigned cp = (unsigned char)value[i++];
        if (cp >= 128) {
            unsigned count = cp < 192 ? 0 : cp < 224 ? 1 : cp < 240 ? 2 : 3;
            cp &= count == 1 ? 31 : count == 2 ? 15 : 7;
            for (unsigned j = 0; j < count && i < value.size(); ++j)
                cp = (cp << 6) | (value[i++] & 63);
        }
        if (cp == 39 || cp == 0x2019 || cp == 0x301) continue;
        if ((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z')) {
            if (language && language->empty()) *language = "en";
            word += char(tolower(cp));
        } else if (cp >= '0' && cp <= '9') {
            word += char(cp);
        } else if ((cp >= 0x410 && cp <= 0x44f) || cp == 0x401 || cp == 0x451) {
            if (language && *language != "zh") *language = "ru";
            if (cp == 0x401 || cp == 0x451) cp = 0x435;
            if (cp <= 0x42f) cp += 32;
            word += char(192 | (cp >> 6));
            word += char(128 | (cp & 63));
        } else {
            if (!word.empty()) { out.push_back(word); word.clear(); }
            if (cp >= 0x3400 && cp <= 0x9fff) {
                if (language) *language = "zh";
                out.push_back(value.substr(start, i - start));
            }
        }
    }
    if (!word.empty()) out.push_back(word);
    return out;
}
inline string readingLanguage(const string& text) {
    string code;
    readingTokens(text, &code);
    return code;
}
}
