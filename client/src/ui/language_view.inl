// Language selection cards.
// Member definitions included inside App.

int pickerWidth() const {
    return min(736, width - 80);
}

int pickerTop() const {
    return max(14, (height - 588) / 2);
}

void paintPicker(HDC dc) {
    int w = pickerWidth(), x = (width - w) / 2, y = pickerTop();
    box(dc, x, y, w, 145, 22, blend(primaryFill, navy, 27), true);
    label(dc, x + 30, y + 19, w - 60, 24, L"ENGLISH PRACTICE    /    FAMILY ALBUM", smallFont, white);
    label(dc, x + 30, y + 48, w - 60, 40, L"Choose a practice language", title, white);
    label(dc, x + 30, y + 92, w - 60, 30, L"Select a language to open Study and Conversation.", normal,
          white);
    wstring state = !licenseError.empty() ? L"License unavailable" : entitlement.status();
    if (!entitlement.activated() && entitlement.allowed())
        state = L"Trial   /   " + state;
    label(dc, x + 4, y + 471, w - 206, 44, state, bold, ink);
    wstring message = licenseError.empty() ? pickerMessage : licenseError;
    bool warning = !message.empty();
    if (!warning)
        message = entitlement.languages() == licensing::AllLanguages
                      ? L"You can switch languages later in Settings."
                      : L"Select a locked language to see activation options.";
    label(dc, x + 4, y + 539, w - 8, 46, message, normal, warning ? amber : muted, true);
}

void drawLanguage(HDC dc, int index, int w, int h, bool over, bool focus) {
    const wchar_t *codes[] = {L"EN", L"RU", L"ZH"};
    const wchar_t *details[] = {L"LibriTTS   /   Pronunciation and word matching",
                                L"7 voices   /   Word matching", L"175 voices   /   Character matching"};
    bool allowed = entitlement.permits(index);
    COLORREF color = allowed ? accent : amber;
    int edge = focus ? 2 : 1;
    box(dc, 0, 0, w - 1, h - 1, 16, focus || over ? color : outline);
    box(dc, edge, edge, w - 1 - edge * 2, h - 1 - edge * 2, 16 - edge,
        over ? blend(surface, color, 7) : surface);
    box(dc, 21, 17, 54, 54, 15, blend(surface, color, 13));
    label(dc, 36, 17, 40, 54, codes[index], brand, color);
    label(dc, 95, 11, w - 270, 34, licensing::languageNames(BYTE(1 << index)), large, ink);
    label(dc, 95, 46, w - 258, 26, details[index], normal, muted);
    box(dc, w - 144, 25, 121, 38, 12, allowed ? primaryFill : blend(surface, color, 12));
    label(dc, w - 125, 25, 62, 38, allowed ? L"Open" : L"Locked", bold, allowed ? white : color);
    glyph(dc, w - 59, 34, allowed ? Next : LockIcon, allowed ? white : color);
}
