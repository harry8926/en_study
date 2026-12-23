// Custom sentence editor and input validation.
// Member definitions included inside App.

struct SentenceDialog {
    App *app;
    wstring text;
    bool invalid;
};

void initSentence(HWND dialog, const wstring &text) {
    SetWindowTextW(dialog, L"My sentence");
    RECT parent;
    GetWindowRect(window, &parent);
    int w = px(536), h = px(348);
    SetWindowPos(dialog, NULL, (parent.left + parent.right - w) / 2, (parent.top + parent.bottom - h) / 2, w,
                 h, SWP_NOZORDER | SWP_NOACTIVATE);
    HRGN shape = CreateRoundRectRgn(0, 0, w + 1, h + 1, px(32), px(32));
    if (shape && !SetWindowRgn(dialog, shape, FALSE))
        DeleteObject(shape);
    HWND input = GetDlgItem(dialog, IDC_SENTENCE_TEXT);
    MoveWindow(input, px(42), px(129), px(452), px(98), FALSE);
    MoveWindow(GetDlgItem(dialog, IDCANCEL), px(234), px(280), px(118), px(44), FALSE);
    MoveWindow(GetDlgItem(dialog, IDOK), px(364), px(280), px(144), px(44), FALSE);
    HFONT face = language() == Language::Mandarin && hanFonts.count(brand) ? hanFonts.at(brand) : brand;
    SendMessageW(input, WM_SETFONT, reinterpret_cast<WPARAM>(face), FALSE);
    SendMessageW(input, EM_SETLIMITTEXT, 500, 0);
    SetWindowTextW(input, text.c_str());
    SetFocus(input);
    SendMessageW(input, EM_SETSEL, text.size(), text.size());
    SendMessageW(input, EM_SCROLLCARET, 0, 0);
}

void paintSentence(HWND dialog, bool invalid) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(dialog, &ps);
    HWND input = GetDlgItem(dialog, IDC_SENTENCE_TEXT);
    box(dc, 0, 0, 536, 348, 16, outline);
    box(dc, 1, 1, 534, 346, 15, paper);
    box(dc, 28, 24, 46, 46, 13, primaryFill);
    glyph(dc, 41, 37, Study, white);
    label(dc, 88, 20, 400, 20, L"STUDY    /    " + licensing::languageNames(BYTE(1 << language())), smallFont,
          accent);
    label(dc, 88, 39, 400, 34, L"My sentence", large, ink);
    label(dc, 28, 78, 480, 26, L"Type or paste one sentence you can say in 15 seconds.", normal, muted);
    editFrame(dc, input, 28, 116, 480, 124, invalid);
    if (invalid)
        label(dc, 30, 244, 360, 24, L"Enter a sentence in the selected language.", normal, amber);
    int count = GetWindowTextLengthW(input);
    label(dc, 435, 244, 76, 24, num(count) + L" / 500", smallFont, count == 500 ? accent : muted);
    EndPaint(dialog, &ps);
}

static INT_PTR CALLBACK sentenceProc(HWND dialog, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_INITDIALOG) {
        SetWindowLongPtrW(dialog, DWLP_USER, lp);
        SentenceDialog *data = reinterpret_cast<SentenceDialog *>(lp);
        data->app->initSentence(dialog, data->text);
        return FALSE; // The editor already has focus and a caret.
    }
    SentenceDialog *data = reinterpret_cast<SentenceDialog *>(GetWindowLongPtrW(dialog, DWLP_USER));
    if (!data)
        return FALSE;
    App &app = *data->app;
    switch (msg) {
    case WM_ERASEBKGND:
        return TRUE;
    case WM_PAINT:
        app.paintSentence(dialog, data->invalid);
        return TRUE;
    case WM_DRAWITEM:
        app.drawButton(*reinterpret_cast<DRAWITEMSTRUCT *>(lp));
        return TRUE;
    case WM_CTLCOLOREDIT:
        SetTextColor(reinterpret_cast<HDC>(wp), app.ink);
        SetBkColor(reinterpret_cast<HDC>(wp), app.editColor);
        return reinterpret_cast<INT_PTR>(app.editBrush);
    case WM_LBUTTONDOWN:
        if (HIWORD(lp) < app.px(76))
            SendMessageW(dialog, WM_NCLBUTTONDOWN, HTCAPTION, GetMessagePos());
        return TRUE;
    case WM_CLOSE:
        EndDialog(dialog, IDCANCEL);
        return TRUE;
    case WM_COMMAND:
        break;
    default:
        return FALSE;
    }
    if (LOWORD(wp) == IDC_SENTENCE_TEXT) {
        if (HIWORD(wp) == EN_CHANGE && !data->invalid) {
            RECT counter = {app.px(430), app.px(244), app.px(514), app.px(270)};
            InvalidateRect(dialog, &counter, FALSE);
            return TRUE;
        }
        if (HIWORD(wp) == EN_CHANGE)
            data->invalid = false;
        if (HIWORD(wp) == EN_CHANGE || HIWORD(wp) == EN_SETFOCUS || HIWORD(wp) == EN_KILLFOCUS) {
            RECT area = {app.px(26), app.px(114), app.px(510), app.px(270)};
            InvalidateRect(dialog, &area, FALSE);
        }
        return TRUE;
    }
    if (LOWORD(wp) == IDCANCEL) {
        EndDialog(dialog, IDCANCEL);
        return TRUE;
    }
    if (LOWORD(wp) != IDOK)
        return FALSE;
    wchar_t value[501] = {};
    GetDlgItemTextW(dialog, IDC_SENTENCE_TEXT, value, 501);
    bool valid = false;
    for (int i = 0; value[i]; ++i)
        if (iswalnum(value[i]) || (value[i] >= 0x400 && value[i] <= 0x4ff) ||
            (value[i] >= 0x3400 && value[i] <= 0x9fff))
            valid = true;
    if (!valid) {
        data->invalid = true;
        SetFocus(GetDlgItem(dialog, IDC_SENTENCE_TEXT));
        InvalidateRect(dialog, NULL, FALSE);
        return TRUE;
    }
    data->text = value;
    EndDialog(dialog, IDOK);
    return TRUE;
}

void practiceText(const wstring &text) {
    Line entry;
    entry.text = classroom::utf8(text);
    personalUnit.title = "My sentence";
    personalUnit.lines.assign(1, entry);
    grade = 0;
    catalog = false;
    populateLines();
    reset();
    SetFocus(get(Example));
}
