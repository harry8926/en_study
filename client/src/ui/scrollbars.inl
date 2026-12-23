// Paint over the native vertical bar without replacing its keyboard, wheel,
// accessibility, repeat or thumb tracking behavior. Geometry is in device pixels.
void paintScrollBar(HWND h) {
    if (!(GetWindowLongPtrW(h, GWL_STYLE) & WS_VSCROLL) || !IsWindowVisible(h))
        return;
    SCROLLBARINFO info = {sizeof(info)};
    if (!GetScrollBarInfo(h, OBJID_VSCROLL, &info) ||
        (info.rgstate[0] & (STATE_SYSTEM_INVISIBLE | STATE_SYSTEM_OFFSCREEN)))
        return;
    RECT windowRect;
    GetWindowRect(h, &windowRect);
    RECT bar = info.rcScrollBar;
    OffsetRect(&bar, -windowRect.left, -windowRect.top);
    int w = bar.right - bar.left, height = bar.bottom - bar.top;
    if (w < 4 || height < 4) return;

    HDC dc = GetWindowDC(h);
    if (!dc) return;
    int saved = SaveDC(dc);
    IntersectClipRect(dc, bar.left, bar.top, bar.right, bar.bottom);
    bool rail = false;
    for (int id = StudyProgress; id <= AudioSource; ++id) {
        if (!controls.count(id)) continue;
        COMBOBOXINFO combo = {sizeof(combo)};
        if (GetComboBoxInfo(get(id), &combo) && combo.hwndList == h) rail = true;
    }
    COLORREF track = rail ? blend(navy, white, 8) : blend(surface, accent, 7);
    COLORREF thumb = rail ? lavender : blend(accent, muted, 30);
    COLORREF arrow = rail ? lavender : accent;
    fill(dc, bar, track);
    {
        Gdiplus::Graphics g(dc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        int mid = bar.left + w / 2;
        int radius = max(2, w / 5);
        for (int i = 0; i < 2; ++i) {
            int dir = i ? 1 : -1;
            int y = i ? bar.bottom - info.dxyLineButton / 2 : bar.top + info.dxyLineButton / 2;
            bool disabled = (info.rgstate[i ? 5 : 1] & STATE_SYSTEM_UNAVAILABLE) != 0;
            Gdiplus::Pen pen(rgb(disabled ? blend(track, arrow, 35) : arrow), max(1.f, dpi / 60.f));
            g.DrawLine(&pen, mid - radius, y - dir, mid, y + dir * 2);
            g.DrawLine(&pen, mid, y + dir * 2, mid + radius, y - dir);
        }
        int length = info.xyThumbBottom - info.xyThumbTop;
        if (length > 2 && !(info.rgstate[3] & STATE_SYSTEM_INVISIBLE)) {
            int size = min(length - 2, max(3, w * 3 / 5));
            int x = mid - size / 2, y = bar.top + info.xyThumbTop + 1;
            int bottom = y + length - 2;
            Gdiplus::SolidBrush brush(rgb(GetCapture() == h ? arrow : thumb));
            g.FillEllipse(&brush, x, y, size, size);
            g.FillRectangle(&brush, x, y + size / 2, size, bottom - y - size);
            g.FillEllipse(&brush, x, bottom - size, size, size);
        }
    }
    RestoreDC(dc, saved);
    ReleaseDC(h, dc);
}

static LRESULT CALLBACK scrollProc(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    App *app = reinterpret_cast<App *>(data);
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(h, scrollProc, id);
        return DefSubclassProc(h, msg, wp, lp);
    }
    LRESULT result = DefSubclassProc(h, msg, wp, lp);
    switch (msg) {
    case WM_PAINT: case WM_NCPAINT: case WM_VSCROLL: case WM_SIZE:
    case WM_MOUSEWHEEL: case WM_KEYDOWN: case WM_LBUTTONUP: case WM_CAPTURECHANGED:
    case WM_NCLBUTTONDOWN: case WM_NCLBUTTONUP: case WM_NCMOUSELEAVE:
    case WM_SETTEXT: case LB_SETTOPINDEX: case LB_SETCURSEL: case EM_SCROLLCARET:
        app->paintScrollBar(h);
        break;
    case WM_NCMOUSEMOVE:
        if (wp == HTVSCROLL) app->paintScrollBar(h);
        break;
    case WM_MOUSEMOVE:
        if (GetCapture() == h) app->paintScrollBar(h);
        break;
    }
    return result;
}

void attachScrollBar(HWND h) {
    if (!SetWindowSubclass(h, scrollProc, 3, reinterpret_cast<DWORD_PTR>(this)))
        throw runtime_error("Unable to initialize the themed scrollbar.");
}
