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
         sidebar ? (chosen ? blend(navy, primaryFill, 65) : blend(navy, white, 8))
                 : (chosen ? tint : surface));
    RECT r = d.rcItem;
    r.left += px(12);
    r.right -= px(6);
    if (d.CtlID >= VoiceA && d.CtlID <= VoiceC) {
        if (english())
            drawVoice(d.hDC, int(d.itemID), r.left, (r.top + r.bottom - px(28)) / 2, px(28));
        else
            drawSpeaker(d.hDC, d.CtlID - VoiceA, r.left, (r.top + r.bottom - px(28)) / 2, px(28));
        r.left += px(38);
    }
    if (d.CtlID == ThemeBox && d.itemID < _countof(themes)) {
        int y = (r.top + r.bottom) / 2;
        fill(d.hDC, bounds(r.left, y - px(7), r.left + px(14), y + px(7)), themes[d.itemID].primaryFill);
        r.left += px(24);
    }
    auto old = SelectObject(d.hDC, chosen ? bold : normal);
    SetBkMode(d.hDC, TRANSPARENT);
    SetTextColor(d.hDC, sidebar ? (chosen ? white : lavender) : (chosen ? accent : ink));
    auto text = optionText(d.hwndItem, int(d.itemID));
    if (d.CtlID >= VoiceA && d.CtlID <= VoiceC) {
        int id = int(d.itemID);
        if (english())
            text += L"    " + voiceDescription(id) + L" / " + accentLabel(id);
        else if (language() == Language::Mandarin && id > 0)
            text += L"    " + accentLabel(904 + id - 1);
        else
            text += L"    Accent unknown";
    }
    if (d.CtlID >= ModelA && d.CtlID <= ModelC)
        text += d.itemID == 0 ? L"    Various accents" : L"    US English";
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
    fill(dc, r, GetDlgCtrlID(check) == FullScreen ? paper : surface);
    bool enabled = IsWindowEnabled(check), on = enabled && checked(GetDlgCtrlID(check));
    bool focus = GetFocus() == check;
    COLORREF track = !enabled ? blend(surface, muted, 15) : on ? primaryFill : blend(surface, ink, 15);
    COLORREF border = enabled && (focus || hot == check) ? accent : enabled ? track : outline;
    box(dc, 1, 1, 62, 24, 12, border);
    box(dc, 3, 3, 58, 20, 10, track);
    if (enabled) {
        box(dc, on ? 42 : 5, 5, 16, 16, 8, on ? white : ink);
        label(dc, on ? 10 : 26, 0, 33, 26, on ? L"ON" : L"OFF", smallFont, on ? white : ink);
    } else {
        label(dc, 7, 0, 53, 26, L"Disabled", smallFont, muted);
    }
    wchar_t text[96] = {};
    GetWindowTextW(check, text, 96);
    label(dc, 70, 0, MulDiv(r.right, 96, dpi) - 70, 26, text, normal,
          !enabled ? muted
          : focus  ? accent
                   : ink);
}

COLORREF controlBorder(bool enabled) const {
    return enabled ? blend(outline, accent, 32) : outline;
}

void paintCombo(HWND combo, HDC dc) {
    RECT r;
    GetClientRect(combo, &r);
    int w = MulDiv(r.right, 96, dpi), h = MulDiv(r.bottom, 96, dpi), id = GetDlgCtrlID(combo);
    int index = selected(id);
    bool focus = GetFocus() == combo, enabled = IsWindowEnabled(combo);
    bool expanded = SendMessageW(combo, CB_GETDROPPEDSTATE, 0, 0) != 0;
    bool highlighted = enabled && (focus || hot == combo || expanded);
    bool sidebar = sidebarOption(id);
    bool card = id == IpaSource || id == DefaultRole || id == Timer || id == Evaluation || id == RoomList ||
                (id >= VoiceA && id <= VoiceC) || (id >= ModelA && id <= ModelC);
    fill(dc, r, sidebar ? navy : card ? surface : paper);
    int border = focus ? 2 : 1;
    COLORREF edge = highlighted ? accent : controlBorder(enabled), face = !enabled ? blend(surface, muted, 8)
                                                                          : highlighted ? tint
                                                                                        : surface;
    COLORREF foreground = enabled ? ink : muted, arrow = enabled ? accent : muted;
    if (sidebar) {
        edge = highlighted ? lavender : blend(navy, white, enabled ? 26 : 12);
        face = highlighted ? blend(navy, primaryFill, 45) : blend(navy, white, enabled ? 10 : 4);
        foreground = enabled ? white : blend(navy, white, 52);
        arrow = enabled ? lavender : foreground;
    }
    box(dc, 0, 0, w - 1, h - 1, 11, edge);
    box(dc, border, border, w - 1 - 2 * border, h - 1 - 2 * border, 11 - border, face);
    int x = 13;
    if (id >= VoiceA && id <= VoiceC) {
        if (english())
            drawVoice(dc, index, px(8), (r.bottom - px(28)) / 2, px(28));
        else
            drawSpeaker(dc, id - VoiceA, px(8), (r.bottom - px(28)) / 2, px(28));
        x = 43;
    }
    if (id == ThemeBox) {
        box(dc, x, h / 2 - 8, 16, 16, 8, primaryFill);
        x += 24;
    }
    wstring text = id == LineBox
                       ? (index == lineCount() ? wstring(L"All sentences")
                                               : L"Line " + num(index + 1) + L" of " + num(lineCount()))
                       : optionText(combo, index);
    label(dc, x, 0, w - x - 32, h, text, id == Evaluation ? normal : bold, foreground);
    Gdiplus::Graphics g(dc);
    g.ScaleTransform(dpi / 96.f, dpi / 96.f);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    Gdiplus::Pen pen(rgb(arrow), 2.f);
    int y = h / 2, delta = expanded ? -2 : 2;
    g.DrawLine(&pen, w - 24, y - delta, w - 19, y + delta);
    g.DrawLine(&pen, w - 19, y + delta, w - 14, y - delta);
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
