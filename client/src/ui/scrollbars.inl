// Draw the themed vertical bar. The native bar keeps its keyboard, wheel,
// accessibility, repeat and thumb tracking behavior. Geometry is in device pixels.
//
// Page controls get a cover: a sibling window above the native bar. Windows clips
// the native drawing to it, so the two bars never alternate on the screen. The cover
// is transparent to the mouse. Dropdown lists are popups and are painted directly.
struct ScrollCover {
    HWND window;
    RECT place;             // relative to the parent
    SCROLLBARINFO info;
    bool pressed;
};
map<HWND, ScrollCover> scrollCovers;

static bool readScrollBar(HWND h, SCROLLBARINFO &info) {
    ZeroMemory(&info, sizeof(info));
    info.cbSize = sizeof(info);
    if (!(GetWindowLongPtrW(h, GWL_STYLE) & WS_VSCROLL) || !IsWindowVisible(h) ||
        !GetScrollBarInfo(h, OBJID_VSCROLL, &info) || (info.rgstate[0] & STATE_SYSTEM_INVISIBLE))
        return false;
    return info.rcScrollBar.right - info.rcScrollBar.left >= UI_SCROLLBAR_MIN_SIZE &&
           info.rcScrollBar.bottom - info.rcScrollBar.top >= UI_SCROLLBAR_MIN_SIZE;
}

// Compose off screen and copy once. The target rectangle has the size of the bar.
void drawScrollBar(HDC dest, int left, int top, const SCROLLBARINFO &info, bool sidebar, bool pressed) {
    RECT bar = {0, 0, info.rcScrollBar.right - info.rcScrollBar.left,
                info.rcScrollBar.bottom - info.rcScrollBar.top};
    int w = bar.right;
    HDC dc = CreateCompatibleDC(dest);
    HBITMAP buffer = CreateCompatibleBitmap(dest, bar.right, bar.bottom);
    if (!dc || !buffer) {
        if (buffer) DeleteObject(buffer);
        if (dc) DeleteDC(dc);
        return;
    }
    HGDIOBJ old = SelectObject(dc, buffer);
    COLORREF track = sidebar ? blend(rail, railText, UI_SIDEBAR_SCROLLBAR_TRACK_PERCENT)
        : blend(surface, accent, UI_SCROLLBAR_TRACK_PERCENT);
    COLORREF thumb = sidebar ? railMuted : blend(accent, muted, UI_SCROLLBAR_THUMB_PERCENT);
    COLORREF arrow = sidebar ? railMuted : accent;
    fill(dc, bar, track);
    {
        Gdiplus::Graphics g(dc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        int mid = w / 2;
        int radius = max(2, w / UI_SCROLLBAR_ARROW_DIVISOR);
        for (int i = 0; i < 2; ++i) {
            int dir = i ? 1 : -1;
            int y = i ? bar.bottom - info.dxyLineButton / 2 : info.dxyLineButton / 2;
            bool disabled = (info.rgstate[i ? SCROLLBAR_PART_DOWN_ARROW
                                          : SCROLLBAR_PART_UP_ARROW] & STATE_SYSTEM_UNAVAILABLE) != 0;
            Gdiplus::Pen pen(rgb(disabled ? blend(track, arrow, UI_SCROLLBAR_DISABLED_ARROW_PERCENT)
                                 : arrow), max(1.f, dpi / float(UI_SCROLLBAR_ARROW_THICKNESS_DIVISOR)));
            g.DrawLine(&pen, mid - radius, y - dir, mid, y + dir * 2);
            g.DrawLine(&pen, mid, y + dir * 2, mid + radius, y - dir);
        }
        int length = info.xyThumbBottom - info.xyThumbTop;
        if (length > 2 && !(info.rgstate[SCROLLBAR_PART_THUMB] & STATE_SYSTEM_INVISIBLE)) {
            int size = min(length - 2, max(UI_SCROLLBAR_THUMB_MIN_WIDTH, w * UI_SCROLLBAR_THUMB_WIDTH_PERCENT / 100));
            int x = mid - size / 2, y = info.xyThumbTop + 1;
            int bottom = y + length - 2;
            Gdiplus::SolidBrush brush(rgb(pressed ? arrow : thumb));
            g.FillEllipse(&brush, x, y, size, size);
            g.FillRectangle(&brush, x, y + size / 2, size, bottom - y - size);
            g.FillEllipse(&brush, x, bottom - size, size, size);
        }
    }
    BitBlt(dest, left, top, bar.right, bar.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, old);
    DeleteObject(buffer);
    DeleteDC(dc);
}

// Follow the native bar. Redraw only when something visible has changed.
void updateScrollBar(HWND h) {
    SCROLLBARINFO info;
    bool visible = readScrollBar(h, info);
    map<HWND, ScrollCover>::iterator found = scrollCovers.find(h);
    if (found == scrollCovers.end()) {
        if (!visible) return;
        bool sidebar = false;
        for (int id = StudyProgress; id <= AudioSource; ++id) {
            if (!controls.count(id)) continue;
            COMBOBOXINFO combo = {sizeof(combo)};
            if (GetComboBoxInfo(get(id), &combo) && combo.hwndList == h) sidebar = true;
        }
        RECT outer;
        GetWindowRect(h, &outer);
        HDC dc = GetWindowDC(h);
        if (!dc) return;
        drawScrollBar(dc, info.rcScrollBar.left - outer.left, info.rcScrollBar.top - outer.top, info, sidebar,
                      GetCapture() == h);
        ReleaseDC(h, dc);
        return;
    }
    ScrollCover &cover = found->second;
    bool shown = (GetWindowLongPtrW(cover.window, GWL_STYLE) & WS_VISIBLE) != 0;
    if (!visible) {
        if (shown) ShowWindow(cover.window, SW_HIDE);
        return;
    }
    RECT place = info.rcScrollBar;
    MapWindowPoints(NULL, GetParent(h), reinterpret_cast<POINT *>(&place), 2);
    bool pressed = GetCapture() == h;
    bool moved = !shown || !EqualRect(&place, &cover.place);
    bool changed = moved || pressed != cover.pressed || info.xyThumbTop != cover.info.xyThumbTop ||
                   info.xyThumbBottom != cover.info.xyThumbBottom ||
                   info.dxyLineButton != cover.info.dxyLineButton ||
                   ((info.rgstate[1] ^ cover.info.rgstate[1]) & STATE_SYSTEM_UNAVAILABLE) ||
                   ((info.rgstate[SCROLLBAR_PART_DOWN_ARROW] ^ cover.info.rgstate[SCROLLBAR_PART_DOWN_ARROW]) & STATE_SYSTEM_UNAVAILABLE) ||
                   ((info.rgstate[SCROLLBAR_PART_THUMB] ^ cover.info.rgstate[SCROLLBAR_PART_THUMB]) & STATE_SYSTEM_INVISIBLE);
    if (!changed) return;
    cover.place = place;
    cover.info = info;
    cover.pressed = pressed;
    if (moved)
        SetWindowPos(cover.window, HWND_TOP, place.left, place.top, place.right - place.left,
                     place.bottom - place.top, SWP_NOACTIVATE | SWP_NOCOPYBITS | SWP_SHOWWINDOW);
    InvalidateRect(cover.window, NULL, FALSE);
    UpdateWindow(cover.window);
}

static LRESULT CALLBACK coverProc(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    App *app = reinterpret_cast<App *>(data);
    switch (msg) {
    case WM_NCHITTEST:
        return HTTRANSPARENT; // The native bar below receives the mouse.
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        map<HWND, ScrollCover>::const_iterator it = app->scrollCovers.begin();
        for (; it != app->scrollCovers.end(); ++it)
            if (it->second.window == h)
                app->drawScrollBar(dc, 0, 0, it->second.info, GetDlgCtrlID(it->first) == UnitScroll,
                                   it->second.pressed);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_NCDESTROY:
        RemoveWindowSubclass(h, coverProc, id);
        break;
    }
    return DefSubclassProc(h, msg, wp, lp);
}

static LRESULT CALLBACK scrollProc(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    App *app = reinterpret_cast<App *>(data);
    if (msg == WM_NCDESTROY) {
        app->scrollCovers.erase(h);
        RemoveWindowSubclass(h, scrollProc, id);
        return DefSubclassProc(h, msg, wp, lp);
    }
    if (msg == WM_ERASEBKGND) {
        wchar_t type[CLASS_NAME_BUFFER_LETTERS] = {};
        GetClassNameW(h, type, _countof(type));
        if (!lstrcmpiW(type, L"ListBox") || !lstrcmpiW(type, L"ComboLBox")) {
            // The rows paint themselves. Clear only the space below the last one.
            RECT area, last;
            GetClientRect(h, &area);
            LRESULT count = SendMessageW(h, LB_GETCOUNT, 0, 0);
            if (count > 0 && SendMessageW(h, LB_GETITEMRECT, count - 1, reinterpret_cast<LPARAM>(&last)) != LB_ERR)
                area.top = max(area.top, last.bottom);
            if (area.top < area.bottom)
                fill(reinterpret_cast<HDC>(wp), area, app->surface);
            return 1;
        }
    }
    if (msg == WM_SETFOCUS)
        app->revealControl(h);
    LRESULT result = DefSubclassProc(h, msg, wp, lp);
    switch (msg) {
    case WM_PAINT: case WM_NCPAINT: case WM_VSCROLL: case WM_SIZE: case WM_WINDOWPOSCHANGED:
    case WM_MOUSEWHEEL: case WM_KEYDOWN: case WM_LBUTTONUP: case WM_CAPTURECHANGED:
    case WM_NCLBUTTONDOWN: case WM_NCLBUTTONUP: case WM_NCMOUSELEAVE:
    case WM_SETTEXT: case LB_SETTOPINDEX: case LB_SETCURSEL: case EM_SCROLLCARET:
        app->updateScrollBar(h);
        break;
    case WM_NCMOUSEMOVE:
        if (wp == HTVSCROLL) app->updateScrollBar(h);
        break;
    case WM_MOUSEMOVE:
        if (GetCapture() == h) app->updateScrollBar(h);
        break;
    }
    return result;
}

void attachScrollBar(HWND h) {
    LONG_PTR style = GetWindowLongPtrW(h, GWL_STYLE);
    if ((style & WS_CHILD) && GetParent(h) == window) {
        ScrollCover cover = {};
        cover.window = CreateWindowExW(WS_EX_NOPARENTNOTIFY, L"STATIC", L"", WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 0, 0,
                                       window, NULL, GetModuleHandleW(NULL), NULL);
        if (!cover.window || !SetWindowSubclass(cover.window, coverProc, HOOK_BEHAVIOR,
                                                reinterpret_cast<DWORD_PTR>(this)))
            throw runtime_error("Unable to create the themed scrollbar.");
        // Keep the native bar from drawing through its cover.
        SetWindowLongPtrW(h, GWL_STYLE, style | WS_CLIPSIBLINGS);
        scrollCovers[h] = cover;
    }
    if (!SetWindowSubclass(h, scrollProc, HOOK_SCROLLBARS, reinterpret_cast<DWORD_PTR>(this)))
        throw runtime_error("Unable to initialize the themed scrollbar.");
}
