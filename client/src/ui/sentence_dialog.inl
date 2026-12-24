// Custom sentence editor and input validation.
// Member definitions included inside App.

struct SentenceDialog {
    App *app;
    wstring text;
    bool invalid;
};

void initSentence(HWND dialog, const wstring &text) {
    SetWindowTextW(dialog, uiText(IDS_MY_SENTENCE));
    RECT parent;
    GetWindowRect(window, &parent);
    int w = px(UI_SENTENCE_DIALOG_WIDTH), h = px(UI_SENTENCE_DIALOG_HEIGHT);
    SetWindowPos(dialog, NULL, (parent.left + parent.right - w) / 2, (parent.top + parent.bottom - h) / 2, w,
                 h, SWP_NOZORDER | SWP_NOACTIVATE);
    HRGN shape = CreateRoundRectRgn(0, 0, w + 1, h + 1, px(2 * UI_SENTENCE_DIALOG_CORNER),
                                    px(2 * UI_SENTENCE_DIALOG_CORNER));
    if (shape && !SetWindowRgn(dialog, shape, FALSE))
        DeleteObject(shape);
    HWND input = GetDlgItem(dialog, IDC_SENTENCE_TEXT);
    MoveWindow(input, px(UI_SENTENCE_INPUT_LEFT), px(UI_SENTENCE_INPUT_TOP), px(UI_SENTENCE_INPUT_WIDTH),
               px(UI_SENTENCE_INPUT_HEIGHT), FALSE);
    MoveWindow(GetDlgItem(dialog, IDCANCEL), px(UI_SENTENCE_CANCEL_LEFT), px(UI_SENTENCE_BUTTON_TOP),
               px(UI_SENTENCE_CANCEL_WIDTH), px(UI_SENTENCE_BUTTON_HEIGHT), FALSE);
    MoveWindow(GetDlgItem(dialog, IDOK), px(UI_SENTENCE_OK_LEFT), px(UI_SENTENCE_BUTTON_TOP),
               px(UI_SENTENCE_OK_WIDTH), px(UI_SENTENCE_BUTTON_HEIGHT), FALSE);
    HFONT face = language() == Language::Mandarin && hanFonts.count(brand) ? hanFonts.at(brand) : brand;
    SendMessageW(input, WM_SETFONT, reinterpret_cast<WPARAM>(face), FALSE);
    SendMessageW(input, EM_SETLIMITTEXT, SENTENCE_MAX_LETTERS, 0);
    SetWindowTextW(input, text.c_str());
    SetFocus(input);
    SendMessageW(input, EM_SETSEL, text.size(), text.size());
    SendMessageW(input, EM_SCROLLCARET, 0, 0);
}

void paintSentence(HWND dialog, bool invalid) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(dialog, &ps);
    HWND input = GetDlgItem(dialog, IDC_SENTENCE_TEXT);
    box(dc, 0, 0, UI_SENTENCE_DIALOG_WIDTH, UI_SENTENCE_DIALOG_HEIGHT, UI_SENTENCE_DIALOG_CORNER, outline);
    box(dc, 1, 1, UI_SENTENCE_DIALOG_WIDTH - 2, UI_SENTENCE_DIALOG_HEIGHT - 2, UI_SENTENCE_DIALOG_CORNER - 1, paper);
    box(dc, UI_SENTENCE_DIALOG_PADDING, UI_SENTENCE_BADGE_TOP, UI_SENTENCE_BADGE_SIZE,
        UI_SENTENCE_BADGE_SIZE, UI_SENTENCE_BADGE_CORNER, primaryFill);
    glyph(dc, UI_SENTENCE_DIALOG_PADDING + CENTERED(UI_SENTENCE_BADGE_SIZE, UI_ICON_SIZE),
          UI_SENTENCE_BADGE_TOP + CENTERED(UI_SENTENCE_BADGE_SIZE, UI_ICON_SIZE), Study, white);
    label(dc, UI_SENTENCE_HEADING_LEFT, UI_SENTENCE_CAPTION_TOP, UI_SENTENCE_HEADING_WIDTH,
          UI_SENTENCE_CAPTION_HEIGHT, uiText(IDS_STUDY_TITLE)
          + licensing::languageNames(BYTE(1 << language())), smallFont,
          accent);
    label(dc, UI_SENTENCE_HEADING_LEFT, UI_SENTENCE_TITLE_TOP, UI_SENTENCE_HEADING_WIDTH,
          UI_SENTENCE_TITLE_HEIGHT, uiText(IDS_MY_SENTENCE), large, ink);
    label(dc, UI_SENTENCE_DIALOG_PADDING, UI_SENTENCE_HELP_TOP, UI_SENTENCE_FRAME_WIDTH,
          UI_SENTENCE_HELP_HEIGHT, uiText(IDS_TYPE_SENTENCE_HINT), normal, muted);
    editFrame(dc, input, UI_SENTENCE_DIALOG_PADDING, UI_SENTENCE_FRAME_TOP, UI_SENTENCE_FRAME_WIDTH,
              UI_SENTENCE_FRAME_HEIGHT, invalid);
    if (invalid)
        label(dc, UI_SENTENCE_ERROR_LEFT, UI_SENTENCE_COUNTER_TOP, UI_SENTENCE_ERROR_WIDTH,
              UI_SENTENCE_COUNTER_HEIGHT, uiText(IDS_ENTER_A_SENTENCE), normal, amber);
    int count = GetWindowTextLengthW(input);
    label(dc, UI_SENTENCE_COUNTER_LEFT, UI_SENTENCE_COUNTER_TOP, UI_SENTENCE_COUNTER_WIDTH,
          UI_SENTENCE_COUNTER_HEIGHT, num(count) + L" / 500", smallFont, count == SENTENCE_MAX_LETTERS
          ? accent : muted);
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
        if (HIWORD(lp) < app.px(UI_SENTENCE_DRAG_HEIGHT))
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
            RECT counter = {app.px(UI_SENTENCE_COUNTER_LEFT - UI_SENTENCE_REDRAW_LEFT),
                            app.px(UI_SENTENCE_COUNTER_TOP),
                            app.px(UI_SENTENCE_COUNTER_LEFT + UI_SENTENCE_COUNTER_WIDTH
                                   + UI_SENTENCE_REDRAW_RIGHT), app.px(UI_SENTENCE_REDRAW_BOTTOM)};
            InvalidateRect(dialog, &counter, FALSE);
            return TRUE;
        }
        if (HIWORD(wp) == EN_CHANGE)
            data->invalid = false;
        if (HIWORD(wp) == EN_CHANGE || HIWORD(wp) == EN_SETFOCUS || HIWORD(wp) == EN_KILLFOCUS) {
            RECT area = {app.px(UI_SENTENCE_DIALOG_PADDING - 2), app.px(UI_SENTENCE_FRAME_TOP - 2),
                         app.px(UI_SENTENCE_DIALOG_PADDING + UI_SENTENCE_FRAME_WIDTH + 2),
                         app.px(UI_SENTENCE_REDRAW_BOTTOM)};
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
    wchar_t value[SENTENCE_MAX_LETTERS + 1] = {};
    GetDlgItemTextW(dialog, IDC_SENTENCE_TEXT, value, SENTENCE_MAX_LETTERS + 1);
    bool valid = false;
    for (int i = 0; value[i]; ++i)
        if (iswalnum(value[i]) || IS_RUSSIAN_LETTER(value[i]) ||
            IS_CHINESE_CHARACTER(value[i]))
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
