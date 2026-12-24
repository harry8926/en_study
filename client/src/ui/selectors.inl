// Dropdowns, settings switches and pointer events.
// Member definitions included inside App.

wstring optionText(HWND combo, int index) {
    LRESULT n = SendMessageW(combo, CB_GETLBTEXTLEN, index, 0);
    if (n == CB_ERR)
        return wstring();
    wstring text(size_t(n) + 1, L' ');
    SendMessageW(combo, CB_GETLBTEXT, index, reinterpret_cast<LPARAM>(&text[0]));
    text.resize(size_t(n));
    return text;
}

bool sidebarOption(int id) const {
    return id == StudyProgress || id == StudyDelay || id == StudyGoal || id == AudioSource;
}

void drawOption(DRAWITEMSTRUCT &d) {
    if (d.itemID == UINT(-1) || (d.itemState & ODS_COMBOBOXEDIT))
        return;
    bool chosen = d.itemState & ODS_SELECTED;
    bool sidebar = sidebarOption(d.CtlID);
    fill(d.hDC, d.rcItem,
         sidebar ? (chosen ? (lightRail() ? railSelected
                                       : blend(rail, primaryFill, UI_SIDEBAR_LIST_SELECTED_PERCENT))
                    : lightRail() ? rail : blend(rail, railText, UI_SIDEBAR_LIST_ROW_PERCENT))
                 : (chosen ? tint : surface));
    RECT r = d.rcItem;
    r.left += px(UI_LIST_ROW_PADDING_LEFT);
    r.right -= px(UI_LIST_ROW_PADDING_RIGHT);
    if (d.CtlID >= VoiceA && d.CtlID <= VoiceC) {
        if (english())
            drawVoice(d.hDC, int(d.itemID), r.left, (r.top + r.bottom - px(UI_AVATAR_SIZE)) / 2, px(UI_AVATAR_SIZE));
        else
            drawSpeaker(d.hDC, d.CtlID - VoiceA, r.left, (r.top + r.bottom - px(UI_AVATAR_SIZE)) / 2,
                        px(UI_AVATAR_SIZE));
        r.left += px(UI_LIST_ROW_AVATAR_SPACE);
    }
    if (d.CtlID == ThemeBox && d.itemID < _countof(themes)) {
        int y = (r.top + r.bottom) / 2;
        fill(d.hDC, bounds(r.left, y - px(UI_LIST_ROW_THEME_DOT_SIZE / 2),
                           r.left + px(UI_LIST_ROW_THEME_DOT_SIZE), y + px(UI_LIST_ROW_THEME_DOT_SIZE / 2)),
                           themes[d.itemID].primaryFill);
        r.left += px(UI_THEME_DOT_TEXT_OFFSET);
    }
    auto old = SelectObject(d.hDC, chosen ? bold : normal);
    SetBkMode(d.hDC, TRANSPARENT);
    SetTextColor(d.hDC, sidebar ? (chosen ? railSelectedText : railMuted) : (chosen ? accent : ink));
    auto text = optionText(d.hwndItem, int(d.itemID));
    if (d.CtlID >= VoiceA && d.CtlID <= VoiceC) {
        int id = int(d.itemID);
        if (english())
            text += L"    " + voiceDescription(id) + L" / " + accentLabel(id);
        else if (language() == Language::Mandarin && id > 0)
            text += L"    " + accentLabel(ENGLISH_VOICE_COUNT + id - 1);
        else
            text += uiText(IDS_VOICE_ACCENT_UNKNOWN);
    }
    if (d.CtlID >= ModelA && d.CtlID <= ModelC)
        text += d.itemID == 0 ? uiText(IDS_VOICE_VARIOUS_ACCENTS) : uiText(IDS_VOICE_US_ENGLISH);
    SelectObject(d.hDC, textFont(chosen ? bold : normal, text));
    DrawTextW(d.hDC, text.c_str(), -1, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(d.hDC, old);
}

static bool settingsSwitch(int id) {
    return id == HideBots || id == HideMine || id == HideStudy || id == UseMyVoices || id == BotFirst ||
           id == MineFirst || id == EnablePrepare || id == FullScreen || id == GenerateAhead;
}

void updateScriptSwitches() {
    enable(BotFirst, !checked(HideBots));
    enable(MineFirst, !checked(HideMine));
}

void paintCheck(HWND check, HDC dc) {
    RECT r;
    GetClientRect(check, &r);
    if (GetDlgCtrlID(check) == FullScreen)
        fill(dc, r, paper);
    else
        fill(dc, r, surface);
    bool enabled = IsWindowEnabled(check), on = enabled && checked(GetDlgCtrlID(check));
    bool focus = GetFocus() == check;
    COLORREF track = !enabled ? blend(surface, muted, UI_SWITCH_OFF_COLOR_PERCENT)
                     : on     ? primaryFill
                              : blend(surface, ink, UI_SWITCH_OFF_COLOR_PERCENT);
    COLORREF border = enabled && (focus || hot == check) ? accent : enabled ? track : outline;
    box(dc, 1, 1, UI_SWITCH_WIDTH, UI_SWITCH_HEIGHT, UI_SWITCH_HEIGHT / 2, border);
    box(dc, 1 + UI_SWITCH_BORDER_THICKNESS, 1 + UI_SWITCH_BORDER_THICKNESS,
        UI_SWITCH_WIDTH - 2 * UI_SWITCH_BORDER_THICKNESS,
        UI_SWITCH_HEIGHT - 2 * UI_SWITCH_BORDER_THICKNESS, UI_SWITCH_HEIGHT / 2 - UI_SWITCH_BORDER_THICKNESS, track);
    if (enabled) {
        box(dc, UI_SWITCH_KNOB_LEFT(on), UI_SWITCH_KNOB_TOP, UI_SWITCH_KNOB_SIZE, UI_SWITCH_KNOB_SIZE,
            UI_SWITCH_KNOB_SIZE / 2, on ? white : ink);
        label(dc, UI_SWITCH_ON_OFF_TEXT_LEFT(on), 0, UI_SWITCH_ON_OFF_TEXT_WIDTH, UI_SWITCH_TEXT_HEIGHT,
              on ? uiText(IDS_ON) : uiText(IDS_OFF), smallFont,
              on ? white : ink);
    } else {
        label(dc, UI_SWITCH_DISABLED_TEXT_LEFT, 0, UI_SWITCH_DISABLED_TEXT_WIDTH, UI_SWITCH_TEXT_HEIGHT,
              uiText(IDS_DISABLED), smallFont, muted);
    }
    wchar_t text[CAPTION_BUFFER_LETTERS] = {};
    GetWindowTextW(check, text, CAPTION_BUFFER_LETTERS);
    label(dc, UI_SWITCH_CAPTION_LEFT, 0, TO_LOGICAL(r.right) - UI_SWITCH_CAPTION_LEFT,
          UI_SWITCH_TEXT_HEIGHT, text, normal,
          !enabled ? muted
          : focus  ? accent
                   : ink);
}

COLORREF controlBorder(bool enabled) const {
    return enabled ? blend(outline, accent, UI_BUTTON_BORDER_PERCENT) : outline;
}

void paintCombo(HWND combo, HDC dc) {
    RECT r;
    GetClientRect(combo, &r);
    int w = TO_LOGICAL(r.right), h = TO_LOGICAL(r.bottom), id = GetDlgCtrlID(combo);
    int index = selected(id);
    bool focus = GetFocus() == combo, enabled = IsWindowEnabled(combo);
    bool expanded = SendMessageW(combo, CB_GETDROPPEDSTATE, 0, 0) != 0;
    bool highlighted = enabled && (focus || hot == combo || expanded);
    bool sidebar = sidebarOption(id);
    bool card = id == IpaSource || id == DefaultRole || id == Timer || id == Evaluation || id == RoomList ||
                (id >= VoiceA && id <= VoiceC) || (id >= ModelA && id <= ModelC);
    if (sidebar || card)
        fill(dc, r, sidebar ? rail : surface);
    else
        fill(dc, r, paper);
    int border = focus ? UI_FOCUS_BORDER_THICKNESS : UI_BORDER_THICKNESS;
    COLORREF edge = highlighted ? accent : controlBorder(enabled), face = !enabled ? blend(surface, muted,
                                                  UI_DROPDOWN_DISABLED_PERCENT)
                                                                          : highlighted ? tint
                                                                                        : surface;
    COLORREF foreground = enabled ? ink : muted, arrow = enabled ? accent : muted;
    if (sidebar) {
        edge = highlighted ? railMuted : blend(rail, railText, UI_SIDEBAR_DROPDOWN_BORDER_PERCENT(enabled));
        face = highlighted ? railSelected
               : lightRail() ? rail
                             : blend(rail, railText, UI_SIDEBAR_DROPDOWN_FILL_PERCENT(enabled));
        foreground = enabled ? railText : blend(rail, railText, UI_SIDEBAR_DROPDOWN_DISABLED_TEXT_PERCENT);
        arrow = enabled ? railMuted : foreground;
    }
    box(dc, 0, 0, w - 1, h - 1, UI_BUTTON_CORNER, edge);
    box(dc, border, border, w - 1 - 2 * border, h - 1 - 2 * border, UI_BUTTON_CORNER - border, face);
    int x = UI_DROPDOWN_TEXT_LEFT;
    if (id >= VoiceA && id <= VoiceC) {
        if (english())
            drawVoice(dc, index, px(UI_DROPDOWN_AVATAR_LEFT), (r.bottom - px(UI_AVATAR_SIZE)) / 2, px(UI_AVATAR_SIZE));
        else
            drawSpeaker(dc, id - VoiceA, px(UI_DROPDOWN_AVATAR_LEFT), (r.bottom - px(UI_AVATAR_SIZE)) / 2,
                        px(UI_AVATAR_SIZE));
        x = UI_DROPDOWN_TEXT_LEFT_AFTER_AVATAR;
    }
    if (id == ThemeBox) {
        box(dc, x, h / 2 - UI_THEME_DOT_SIZE / 2, UI_THEME_DOT_SIZE, UI_THEME_DOT_SIZE, UI_THEME_DOT_SIZE / 2,
            primaryFill);
        x += UI_THEME_DOT_TEXT_OFFSET;
    }
    wstring text = id == LineBox
                       ? (index == lineCount() ? wstring(uiText(IDS_ALL_SENTENCES))
                                               : uiText(IDS_LINE_NUMBER) + num(index + 1)
                                                   + uiText(IDS_NUMBER_OF_TOTAL) + num(lineCount()))
                       : optionText(combo, index);
    label(dc, x, 0, w - x - UI_DROPDOWN_ARROW_SPACE, h, text, id == Evaluation ? normal : bold, foreground);
    Gdiplus::Graphics g(dc);
    g.ScaleTransform(UI_SCALE, UI_SCALE);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::Pen pen(rgb(arrow), 2.f);
    int y = h / 2, delta = expanded ? -2 : 2;
    const int tip = w - UI_DROPDOWN_ARROW_RIGHT;
    g.DrawLine(&pen, tip - UI_DROPDOWN_ARROW_HALF_WIDTH, y - delta, tip, y + delta);
    g.DrawLine(&pen, tip, y + delta, tip + UI_DROPDOWN_ARROW_HALF_WIDTH, y - delta);
}

// Keep the system list popup, keyboard, focus and selection behavior.
static LRESULT CALLBACK controlProc(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    auto app = reinterpret_cast<App *>(data);
    if (msg == WM_ERASEBKGND)
        return 1;
    // Scrolling a page must not change a closed selector under the pointer.
    if (msg == WM_MOUSEWHEEL && (app->height > app->viewHeight || app->railScrolls()) &&
        !SendMessageW(h, CB_GETDROPPEDSTATE, 0, 0))
        return SendMessageW(GetParent(h), msg, wp, lp);
    if (msg == WM_PAINT || msg == WM_PRINTCLIENT) {
        PAINTSTRUCT ps = {};
        HDC dc = msg == WM_PAINT ? BeginPaint(h, &ps) : reinterpret_cast<HDC>(wp);
        {
            RECT area;
            GetClientRect(h, &area);
            Canvas canvas(dc, area);
            if (settingsSwitch(GetDlgCtrlID(h)))
                app->paintCheck(h, canvas.dc);
            else
                app->paintCombo(h, canvas.dc);
        }
        if (msg == WM_PAINT)
            EndPaint(h, &ps);
        return 0;
    }
    if (msg == WM_NCDESTROY)
        RemoveWindowSubclass(h, controlProc, id);
    auto result = DefSubclassProc(h, msg, wp, lp);
    if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS || msg == CB_SETCURSEL || msg == WM_ENABLE ||
        msg == BM_SETCHECK || msg == WM_KEYDOWN ||
        (msg == WM_LBUTTONUP && !settingsSwitch(GetDlgCtrlID(h))) || msg == CB_SHOWDROPDOWN)
        InvalidateRect(h, nullptr, FALSE);
    return result;
}

// Keep pointer tracking local to themed controls. Never invalidate edit or list windows.
static LRESULT CALLBACK hoverProc(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    App &app = *reinterpret_cast<App *>(data);
    if (msg == WM_SETFOCUS)
        app.revealControl(h);
    if (msg == WM_ERASEBKGND)
        return 1; // Buttons and selectors paint their whole area.
    if (msg == WM_MOUSEMOVE && h != app.hot) {
        TRACKMOUSEEVENT tracking = {sizeof(tracking), TME_LEAVE, h, 0};
        if (TrackMouseEvent(&tracking)) {
            if (app.hot)
                InvalidateRect(app.hot, NULL, FALSE);
            app.hot = h;
            InvalidateRect(h, NULL, FALSE);
        }
    }
    if ((msg == WM_MOUSELEAVE || msg == WM_NCDESTROY || (msg == WM_SHOWWINDOW && !wp)) && h == app.hot) {
        app.hot = NULL;
        if (msg == WM_MOUSELEAVE)
            InvalidateRect(h, NULL, FALSE);
    }
    if (msg == WM_NCDESTROY)
        RemoveWindowSubclass(h, hoverProc, id);
    return DefSubclassProc(h, msg, wp, lp);
}
