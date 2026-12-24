// Scrolling for small windows. A page that needs more height than the window is laid
// out at its full height and shifted. The sidebar list scrolls by whole rows.
// Member definitions included inside App. Positions are logical pixels.
int viewHeight; // visible height, while height is the height of the page
int pageTop, railTop;
int pageKey, railKey;
int wheelRest;
map<int, RECT> wanted, applied; // logical position, device position including scrolling

enum RailKind { RailNone, RailSettings, RailUnits };

RailKind railKind() const {
    if (picking)
        return RailNone;
    if (editing)
        return compact || onLicense || room.visible ? RailNone : RailSettings;
    return grade != 0 ? RailUnits : RailNone;
}

int railCount() const {
    RailKind kind = railKind();
    return kind == RailUnits ? int(stories().size()) : kind == RailSettings ? 4 : 0;
}

int railRow() const {
    return railKind() == RailSettings ? 77 : bounded((viewHeight - 424) / max(1, railCount()), 41, 46);
}

int railVisible() const {
    int room = viewHeight - (railKind() == RailSettings ? 391 : 424);
    return bounded(room / railRow(), 1, max(1, railCount()));
}

bool railScrolls() const { return railVisible() < railCount(); }

bool railShows(RailKind kind, int row) const {
    return railKind() == kind && row < railCount() && row >= railTop && row < railTop + railVisible();
}

// Settings has no voice model row for Russian and Mandarin.
int voiceLift() const { return english() ? 0 : 46; }

// The smallest height at which the current page keeps all of its content.
int neededHeight() const {
    if (picking && !onLicense)
        return 616;
    if (onLicense || room.visible)
        return 673;
    if (editing)
        return 858 - voiceLift();
    if (catalog)
        return grade ? 150 + 72 * int(stories().size()) : 546;
    return silentReview() || (!study && finished) ? 480 : 673;
}

// The full sidebar leaves too little room for a page below this width.
bool narrow() const { return width < 900; }

// Measure the page. A different page starts at its top.
bool measurePage() {
    RECT rc;
    GetClientRect(window, &rc);
    width = MulDiv(rc.right, 96, dpi);
    bool wasCompact = compact;
    compact = compactChoice || narrow();
    left = compact ? 96 : 278;
    int page = (picking ? 1 : 0) | (onLicense ? 2 : 0) | (room.visible ? 4 : 0) | (editing ? 8 : 0) |
               (study ? 16 : 0) | (catalog ? 32 : 0) | (running ? 64 : 0) | (finished ? 128 : 0) |
               (review ? 256 : 0) | (silent ? 512 : 0) | grade << 10;
    int rail = int(railKind()) | (study ? 4 : 0) | grade << 3 | int(currentLanguage) << 8;
    int view = MulDiv(rc.bottom, 96, dpi), needed = max(view, neededHeight());
    bool changed = view != viewHeight || needed != height || page != pageKey || rail != railKey || compact != wasCompact;
    viewHeight = view;
    height = needed;
    if (page != pageKey)
        pageTop = 0;
    if (rail != railKey)
        railTop = 0;
    pageKey = page;
    railKey = rail;
    pageTop = bounded(pageTop, 0, height - viewHeight);
    railTop = bounded(railTop, 0, max(0, railCount() - railVisible()));
    return changed;
}

static bool sidebarControl(int id) {
    return id >= FirstUnit || id == SidebarToggle || id == Home || id == StudyBack || id == Study || id == Talk ||
           id == TestRoom || id == LicensePage || id == Options || id == StudyProgress || id == StudyDelay ||
           id == StudyGoal || id == AudioSource || id == UnitScroll || id == PageScroll;
}

// Never copy the old picture. It can contain parts of controls that moved before this one.
void applyPlace(int id) {
    const RECT &r = wanted[id];
    int shift = sidebarControl(id) ? 0 : px(pageTop);
    RECT target = bounds(px(r.left), px(r.top) - shift, px(r.right), px(r.bottom));
    map<int, RECT>::const_iterator known = applied.find(id);
    if (known != applied.end() && EqualRect(&known->second, &target))
        return;
    applied[id] = target;
    SetWindowPos(get(id), NULL, target.left, target.top, target.right, target.bottom,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS);
}

void place(int id, int x, int y, int w, int h) {
    wanted[id] = bounds(x, y, w, h); // right and bottom hold the size
    applyPlace(id);
}

int barWidth() const { return MulDiv(GetSystemMetrics(SM_CXVSCROLL), 96, dpi) + 1; }

void setBar(int id, bool visible, int count, int page, int top) {
    if (visible) {
        SCROLLINFO info = {sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS, 0, count - 1, UINT(page), top};
        SetScrollInfo(get(id), SB_VERT, &info, TRUE);
    }
    show(id, visible);
    if (visible)
        updateScrollBar(get(id));
}

void updateBars() {
    place(PageScroll, width - barWidth() - 2, 2, barWidth(), viewHeight - 4);
    setBar(PageScroll, height > viewHeight, height, viewHeight, pageTop);
    int top = railKind() == RailSettings ? 253 : 286;
    place(UnitScroll, (compact ? 75 : 245) - barWidth(), top, barWidth(), max(40, viewHeight - 144 - top));
    setBar(UnitScroll, railCount() && railScrolls(), railCount(), railVisible(), railTop);
}

void layoutRail() {
    int step = railRow(), narrow = railScrolls() ? (compact ? 12 : 7) : 0;
    RailKind kind = railKind();
    for (int i = 0; i < UnitSlots; ++i) {
        bool visible = railShows(RailUnits, i);
        if (visible)
            place(FirstUnit + i, compact ? 10 : 14, 286 + (i - railTop) * step, (compact ? 56 : 218) - narrow, step - 4);
        if (kind == RailUnits)
            show(FirstUnit + i, visible);
    }
    const int options[] = {StudyProgress, StudyDelay, StudyGoal, AudioSource};
    for (int i = 0; i < int(_countof(options)); ++i) {
        placeDesigned(options[i], 0, kind == RailSettings ? -77 * railTop : 0);
        if (kind == RailSettings)
            show(options[i], railShows(RailSettings, i));
    }
    updateBars();
}

void redrawNow() {
    InvalidateRect(window, NULL, FALSE);
    RedrawWindow(window, NULL, NULL, RDW_UPDATENOW | RDW_ALLCHILDREN);
}

void scrollPage(int top) {
    top = bounded(top, 0, height - viewHeight);
    if (top == pageTop)
        return;
    pageTop = top;
    for (map<int, RECT>::const_iterator it = wanted.begin(); it != wanted.end(); ++it)
        if (!sidebarControl(it->first))
            applyPlace(it->first);
    // This button continues the card behind it, so it depends on the position.
    InvalidateRect(get(CueBack), NULL, FALSE);
    InvalidateRect(get(CueNext), NULL, FALSE);
    updateBars();
    redrawNow();
}

void scrollRail(int top) {
    top = bounded(top, 0, max(0, railCount() - railVisible()));
    if (top == railTop)
        return;
    railTop = top;
    layoutRail();
    for (int i = 0; i < UnitSlots; ++i)
        InvalidateRect(get(FirstUnit + i), NULL, FALSE);
    redrawNow();
}

void revealUnit(int index) {
    if (index < railTop)
        scrollRail(index);
    else if (index >= railTop + railVisible())
        scrollRail(index - railVisible() + 1);
}

// Bring a control into view when the keyboard moves the focus to it.
void revealControl(HWND h) {
    if (height <= viewHeight || !controls.count(GetDlgCtrlID(h)) || GetParent(h) != window ||
        sidebarControl(GetDlgCtrlID(h)) || GetKeyState(VK_LBUTTON) < 0)
        return;
    RECT r;
    GetWindowRect(h, &r);
    MapWindowPoints(NULL, window, reinterpret_cast<POINT *>(&r), 2);
    int top = MulDiv(r.top, 96, dpi) + pageTop, bottom = MulDiv(r.bottom, 96, dpi) + pageTop;
    if (bottom + 12 > pageTop + viewHeight)
        scrollPage(min(top - 12, bottom + 12 - viewHeight));
    else if (top - 12 < pageTop)
        scrollPage(top < 130 ? 0 : top - 12);
}

// Wheel over the sidebar scrolls its list. Elsewhere it scrolls the page.
void scrollWheel(int delta, POINT at) {
    ScreenToClient(window, &at);
    bool rail = !picking && at.x < px(compact ? 76 : 246);
    wheelRest = (wheelRest ^ delta) < 0 ? delta : wheelRest + delta;
    int unit = rail ? WHEEL_DELTA : 2, steps = wheelRest / unit;
    wheelRest -= steps * unit;
    if (rail)
        scrollRail(railTop - steps);
    else
        scrollPage(pageTop - steps);
}

static LRESULT CALLBACK pageScrollProc(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR data) {
    App &app = *reinterpret_cast<App *>(data);
    switch (msg) {
    case WM_NCHITTEST: case WM_NCLBUTTONDOWN: case WM_NCLBUTTONDBLCLK:
        return DefWindowProcW(h, msg, wp, lp); // STATIC would treat its scrollbar as client area.
    case WM_VSCROLL: {
        SCROLLINFO info = {sizeof(info), SIF_ALL};
        GetScrollInfo(h, SB_VERT, &info);
        bool rail = GetDlgCtrlID(h) == UnitScroll;
        int top = info.nPos, line = rail ? 1 : 40;
        switch (LOWORD(wp)) {
        case SB_LINEUP: top -= line; break;
        case SB_LINEDOWN: top += line; break;
        case SB_PAGEUP: top -= max(line, int(info.nPage) - line); break;
        case SB_PAGEDOWN: top += max(line, int(info.nPage) - line); break;
        case SB_TOP: top = 0; break;
        case SB_BOTTOM: top = info.nMax; break;
        case SB_THUMBTRACK: case SB_THUMBPOSITION: top = info.nTrackPos; break;
        }
        if (rail)
            app.scrollRail(top);
        else
            app.scrollPage(top);
        return 0;
    }
    case WM_NCDESTROY:
        RemoveWindowSubclass(h, pageScrollProc, id);
        break;
    }
    return DefSubclassProc(h, msg, wp, lp);
}
