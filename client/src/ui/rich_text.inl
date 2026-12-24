// Styled text output for the Study review.
// Member definitions included inside App.

void clearText() {
    detailRun = 0;
    summaryStart = 0;
    runs.clear();
    SetWindowTextW(get(Results), L"");
}

void append(
    wstring text, COLORREF color = CLR_INVALID, int size = UI_RESULT_FONT_POINTS, bool strong = false,
        bool right = false) {
    auto box = get(Results);
    CHARRANGE end = {-1, -1};
    SendMessageW(box, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&end));
    SendMessageW(box, EM_EXGETSEL, 0, reinterpret_cast<LPARAM>(&end));
    PARAFORMAT2 para = {};
    para.cbSize = sizeof para;
    para.dwMask = PFM_ALIGNMENT | PFM_SPACEAFTER;
    para.wAlignment = right ? PFA_RIGHT : PFA_LEFT;
    para.dySpaceAfter = UI_RESULT_PARAGRAPH_SPACING;
    SendMessageW(box, EM_SETPARAFORMAT, 0, reinterpret_cast<LPARAM>(&para));
    CHARFORMAT2W fmt = {};
    fmt.cbSize = sizeof fmt;
    fmt.dwMask = CFM_COLOR | CFM_SIZE | CFM_BOLD | CFM_FACE;
    if (color == CLR_INVALID)
        color = ink;
    TextRun run = {end.cpMin, color == accent  ? &Palette::accent
                              : color == muted ? &Palette::muted
                              : color == amber ? &Palette::amber
                                               : &Palette::ink};
    runs.push_back(run);
    fmt.crTextColor = color;
    fmt.yHeight = size * FONT_UNITS_PER_POINT;
    fmt.dwEffects = strong ? CFE_BOLD : 0;
    lstrcpynW(fmt.szFaceName, !hanFamily.empty() && hasHan(text) ? hanFamily.c_str() : UI_FONT_FAMILY,
              LF_FACESIZE);
    SendMessageW(box, EM_SETCHARFORMAT, SCF_SELECTION, reinterpret_cast<LPARAM>(&fmt));
    text += L"\r";
    SendMessageW(box, EM_REPLACESEL, 0, reinterpret_cast<LPARAM>(text.c_str()));
    SendMessageW(box, EM_SCROLLCARET, 0, 0);
}
