// Font selection and Chinese glyph fallback.
// Member definitions included inside App.

bool hasHan(const wstring &text) const {
    for (size_t i = 0; i < text.size(); ++i)
        if (IS_CHINESE_CHARACTER(text[i]))
            return true;
    return false;
}

HFONT font(int size, int weight, const wchar_t *name = UI_FONT_FAMILY) {
    return CreateFontW(-px(size), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                       name);
}

void setupHanFonts() {
    const wchar_t *choices[] = {UI_FONT_CHINESE_FAMILIES};
    HDC dc = GetDC(window);
    for (size_t i = 0; i < _countof(choices); ++i) {
        HFONT sample = font(UI_FONT_NORMAL_SIZE, UI_FONT_NORMAL_WEIGHT, choices[i]);
        HGDIOBJ old = SelectObject(dc, sample);
        WORD index = 0;
        bool available = GetGlyphIndicesW(dc, L"\u4e2d", 1, &index, GGI_MARK_NONEXISTING_GLYPHS) == 1 &&
                         index != FONT_MISSING_LETTER && index != 0;
        SelectObject(dc, old);
        DeleteObject(sample);
        if (available) {
            hanFamily = choices[i];
            break;
        }
    }
    ReleaseDC(window, dc);
    if (hanFamily.empty())
        return;
    HFONT faces[] = {normal, bold, large, title, smallFont, brand};
    for (size_t i = 0; i < _countof(faces); ++i) {
        LOGFONTW spec = {};
        GetObjectW(faces[i], sizeof spec, &spec);
        lstrcpynW(spec.lfFaceName, hanFamily.c_str(), LF_FACESIZE);
        HFONT replacement = CreateFontIndirectW(&spec);
        if (replacement)
            hanFonts[faces[i]] = replacement;
    }
}

HFONT textFont(HFONT face, const wstring &text) const {
    return hasHan(text) && hanFonts.count(face) ? hanFonts.at(face) : face;
}
