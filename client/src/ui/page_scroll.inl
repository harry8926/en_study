// Scrolling for small windows. A page that needs more height than the window is laid
// out at its full height and shifted. The sidebar list scrolls by whole rows.
// Member definitions included inside App. Positions are logical pixels.
int viewHeight; // visible height, while height is the height of the page
int pageTop, railTop;
int pageKey, railKey;
int wheelRest;
map<int, RECT> wanted, applied; // logical position, device position including scrolling
map<int, RECT> clipped;         // visible part of controls behind the header or the footer

#define CONTROL_MAX_SIZE 32767 // larger than any control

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
    return kind == RailUnits ? int(stories().size()) : kind == RailSettings ? UI_SIDEBAR_OPTION_COUNT : 0;
}

int railRow() const {
    return railKind() == RailSettings ? UI_SIDEBAR_OPTION_ROW_HEIGHT
                                      : bounded((viewHeight - UI_SIDEBAR_HEIGHT_WITHOUT_UNITS) / max(1, railCount()),
                                                UI_UNIT_ROW_MIN_HEIGHT, UI_UNIT_ROW_MAX_HEIGHT);
}

int railVisible() const {
    int room = viewHeight - (railKind() == RailSettings ? UI_SIDEBAR_HEIGHT_WITHOUT_OPTIONS
            : UI_SIDEBAR_HEIGHT_WITHOUT_UNITS);
    return bounded(room / railRow(), 1, max(1, railCount()));
}

bool railScrolls() const { return railVisible() < railCount(); }

bool railShows(RailKind kind, int row) const {
    return railKind() == kind && row < railCount() && row >= railTop && row < railTop + railVisible();
}

// Settings has no voice model row for Russian and Mandarin.
int voiceLift() const { return english() ? 0 : UI_VOICE_DROPDOWN_SPACING; }

// The smallest height at which the current page keeps all of its content.
int neededHeight() const {
    if (picking && !onLicense)
        return UI_LANGUAGE_PAGE_MIN_HEIGHT;
    if (onLicense || room.visible)
        return UI_LESSON_PAGE_MIN_HEIGHT;
    if (editing)
        return UI_SETTINGS_PAGE_MIN_HEIGHT - voiceLift();
    if (catalog)
        return grade ? UI_UNIT_PAGE_HEIGHT_WITHOUT_CARDS + UI_UNIT_CARD_ROW_MIN_HEIGHT * int(stories().size())
                     : UI_GRADE_PAGE_HEIGHT_WITHOUT_CARDS + UI_GRADE_CARD_ROW_MIN_HEIGHT * gradeRows();
    return silentReview() || (!study && finished) ? UI_REVIEW_PAGE_MIN_HEIGHT : UI_LESSON_PAGE_MIN_HEIGHT;
}

// The full sidebar leaves too little room for a page below this width.
bool narrow() const { return width < UI_ICONS_ONLY_BELOW_WIDTH; }

// Measure the page. A different page starts at its top.
bool measurePage() {
    RECT rc;
    GetClientRect(window, &rc);
    width = TO_LOGICAL(rc.right);
    bool wasCompact = compact;
    compact = compactChoice || narrow();
    left = UI_PAGE_LEFT(compact);
    int page = (picking ? 1 : 0) | (onLicense ? 2 : 0) | (room.visible ? 4 : 0) | (editing ? 8 : 0) |
               (study ? 16 : 0) | (catalog ? 32 : 0) | (running ? 64 : 0) | (finished ? 128 : 0) |
               (review ? 256 : 0) | (silent ? 512 : 0) | grade << 10;
    int rail = int(railKind()) | (study ? 4 : 0) | grade << 3 | int(currentLanguage) << 8;
    int view = TO_LOGICAL(rc.bottom), needed = max(view, neededHeight());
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

// The title row and the buttons of Settings stay in place while the panels scroll between them.
static bool headerControl(int id) { return id == FullScreen || id == ThemeBox; }
static bool footerControl(int id) { return id == Devices || id == Done; }

bool settingsPage() const { return editing && !picking && !onLicense && !room.visible; }
int headerHeight() const { return settingsPage() ? UI_SETTINGS_HEADER_HEIGHT : 0; }
int footerHeight() const { return settingsPage() ? UI_SETTINGS_FOOTER_HEIGHT : 0; }

// Hide the parts of a control behind the header and the footer.
void clipControl(int id, int top, int bottom) {
    const RECT area = bounds(0, top, CONTROL_MAX_SIZE, bottom);
    const RECT whole = bounds(0, 0, CONTROL_MAX_SIZE, CONTROL_MAX_SIZE);
    const RECT before = clipped.count(id) ? clipped[id] : whole;
    if (EqualRect(&area, &before))
        return;
    clipped[id] = area;
    // Windows owns the region after this call.
    SetWindowRgn(get(id), EqualRect(&area, &whole) ? NULL : CreateRectRgnIndirect(&area), TRUE);
}

// Never copy the old picture. It can contain parts of controls that moved before this one.
void applyPlace(int id) {
    const RECT &r = wanted[id];
    const bool fixed = sidebarControl(id) || headerControl(id) || footerControl(id);
    const int shift = footerControl(id) ? px(height - viewHeight) : fixed ? 0 : px(pageTop);
    RECT target = bounds(px(r.left), px(r.top) - shift, px(r.right), px(r.bottom));
    int top = 0, bottom = CONTROL_MAX_SIZE;
    if (settingsPage() && !fixed) {
        const int footerTop = px(viewHeight - footerHeight());
        top = max(0, px(headerHeight()) - int(target.top));
        if (target.top >= footerTop)
            target.top = max(target.top, LONG(px(viewHeight + 1))); // completely hidden, wait below the window
        else if (target.top + target.bottom > footerTop)
            bottom = footerTop - target.top;
    }
    map<int, RECT>::const_iterator known = applied.find(id);
    if (known == applied.end() || !EqualRect(&known->second, &target)) {
        applied[id] = target;
        SetWindowPos(get(id), NULL, target.left, target.top, target.right, target.bottom,
                     SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOCOPYBITS);
    }
    clipControl(id, top, bottom);
}

void place(int id, int x, int y, int w, int h) {
    wanted[id] = bounds(x, y, w, h); // right and bottom hold the size
    applyPlace(id);
}

int barWidth() const { return TO_LOGICAL(GetSystemMetrics(SM_CXVSCROLL)) + 1; }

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
    const int fixedHeight = headerHeight() + footerHeight();
    place(PageScroll, width - barWidth() - UI_PAGE_SCROLLBAR_MARGIN, headerHeight() + UI_PAGE_SCROLLBAR_MARGIN,
          barWidth(), viewHeight - fixedHeight - 2 * UI_PAGE_SCROLLBAR_MARGIN);
    setBar(PageScroll, height > viewHeight, height - fixedHeight, viewHeight - fixedHeight, pageTop);
    int top = railKind() == RailSettings ? UI_SIDEBAR_OPTIONS_TOP : UI_UNIT_LIST_TOP;
    place(UnitScroll, UI_SIDEBAR_WIDTH(compact) - 1 - barWidth(), top, barWidth(),
          max(UI_SIDEBAR_SCROLLBAR_MIN_HEIGHT, viewHeight - UI_SIDEBAR_SCROLLBAR_BOTTOM - top));
    setBar(UnitScroll, railCount() && railScrolls(), railCount(), railVisible(), railTop);
}

void layoutRail() {
    int step = railRow(), narrow = railScrolls() ? UI_UNIT_ROW_SCROLLBAR_SPACE(compact) : 0;
    RailKind kind = railKind();
    for (int i = 0; i < UnitSlots; ++i) {
        bool visible = railShows(RailUnits, i);
        if (visible)
            place(FirstUnit + i, UI_UNIT_ROW_LEFT(compact), UI_UNIT_LIST_TOP + (i - railTop) * step,
                  UI_UNIT_ROW_WIDTH(compact) - narrow, step - UI_UNIT_ROW_GAP);
        if (kind == RailUnits)
            show(FirstUnit + i, visible);
    }
    const int options[] = {StudyProgress, StudyDelay, StudyGoal, AudioSource};
    for (int i = 0; i < int(_countof(options)); ++i) {
        placeDesigned(options[i], 0, kind == RailSettings ? -UI_SIDEBAR_OPTION_ROW_HEIGHT * railTop : 0);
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
        sidebarControl(GetDlgCtrlID(h)) || headerControl(GetDlgCtrlID(h)) || footerControl(GetDlgCtrlID(h)) ||
        GetKeyState(VK_LBUTTON) < 0)
        return;
    RECT r;
    GetWindowRect(h, &r);
    // Controls hidden by the footer are not at their place in the page.
    const int top = wanted[GetDlgCtrlID(h)].top, bottom = top + TO_LOGICAL(r.bottom - r.top);
    const int view = viewHeight - footerHeight(), above = headerHeight() + UI_SCROLL_INTO_VIEW_MARGIN;
    if (bottom + UI_SCROLL_INTO_VIEW_MARGIN > pageTop + view)
        scrollPage(min(top - above, bottom + UI_SCROLL_INTO_VIEW_MARGIN - view));
    else if (top - above < pageTop)
        scrollPage(top < UI_SCROLL_TO_TOP_BELOW ? 0 : top - above);
}

// Wheel over the sidebar scrolls its list. Elsewhere it scrolls the page.
void scrollWheel(int delta, POINT at) {
    ScreenToClient(window, &at);
    bool rail = !picking && at.x < px(UI_SIDEBAR_WIDTH(compact));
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
        int top = info.nPos, line = rail ? 1 : UI_PAGE_ARROW_STEP;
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
