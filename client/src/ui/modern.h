// Display and input helpers for App. All layout coordinates are in 96-dpi units.
int left;
bool compact;       // icons only, chosen or because the window is narrow
bool compactChoice; // the saved choice
#include "designer.inl"
HFONT smallFont, brand;
bool editing;
HWND hot;

int span() const {
    return width - left - UI_PAGE_RIGHT_MARGIN;
}

int panel() const {
    return UI_LESSON_PANEL_TOP(study);
}

bool preparing() const {
    return !study && !catalog && !running && !finished;
}

// Only Study and Conversation have a previous page. Settings, License and Test room do not.
bool hasBack() const {
    return !picking && !editing && !onLicense && !room.visible && (grade != 0 || customStudy());
}

#include "scrollbars.inl"
#include "page_scroll.inl"
#include "tooltips.inl"
#include "layout.inl"

#include "page_visibility.inl"

struct TextRun {
    LONG start;
    COLORREF Palette::*color;
};

vector<TextRun> runs;

void applyTheme() {
    int index = selected(ThemeBox);
    if (index < 0 || index >= int(_countof(themes)))
        return;
    static_cast<Palette &>(*this) = themes[index];
    DeleteObject(surfaceBrush);
    if (editBrush)
        DeleteObject(editBrush);
    editColor = blend(surface, accent, UI_TEXT_BOX_COLOR_PERCENT);
    editBrush = CreateSolidBrush(editColor);
    surfaceBrush = CreateSolidBrush(surface);
    auto output = get(Results);
    SendMessageW(output, EM_SETBKGNDCOLOR, 0, surface);
    // Recolor existing feedback without discarding the recording or chat history.
    CHARRANGE saved = {};
    SendMessageW(output, EM_EXGETSEL, 0, reinterpret_cast<LPARAM>(&saved));
    for (size_t i = 0; i < runs.size(); ++i) {
        CHARRANGE range = {runs[i].start, i + 1 < runs.size() ? runs[i + 1].start : -1L};
        SendMessageW(output, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&range));
        CHARFORMAT2W fmt = {};
        fmt.cbSize = sizeof fmt;
        fmt.dwMask = CFM_COLOR;
        fmt.crTextColor = this->*runs[i].color;
        SendMessageW(output, EM_SETCHARFORMAT, SCF_SELECTION, reinterpret_cast<LPARAM>(&fmt));
    }
    SendMessageW(output, EM_EXSETSEL, 0, reinterpret_cast<LPARAM>(&saved));
    colorTooltip();
    RedrawWindow(window, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

#include "selectors.inl"

#include "drawing.inl"

#include "language_view.inl"

#include "sentence_list.inl"

#include "buttons.inl"

void editFrame(HDC dc, HWND edit, int x, int y, int w, int h, bool invalid = false) {
    bool active = GetFocus() == edit;
    int pad = active ? UI_FOCUS_BORDER_THICKNESS : UI_BORDER_THICKNESS;
    box(dc, x, y, w, h, UI_TEXT_BOX_CORNER, invalid ? amber : active ? accent : outline);
    box(dc, x + pad, y + pad, w - pad * 2, h - pad * 2, UI_TEXT_BOX_CORNER - pad, editColor);
}

void field(HDC dc, int id, int x, int y, int w, int h) {
    editFrame(dc, get(id), x, y, w, h);
}

#include "settings_view.inl"

#include "lesson_view.inl"

void paint() {
    PAINTSTRUCT ps;
    auto dest = BeginPaint(window, &ps);
    RECT rc;
    GetClientRect(window, &rc);
    auto dc = CreateCompatibleDC(dest);
    const RECT view = rc;
    rc.bottom = max(rc.bottom, LONG(px(height)));
    auto bitmap = CreateCompatibleBitmap(dest, rc.right, rc.bottom);
    auto previous = SelectObject(dc, bitmap);
    fill(dc, rc, paper);
    if (picking && !onLicense)
        paintPicker(dc);
    else {
        fill(dc, bounds(0, 0, px(UI_SIDEBAR_WIDTH(compact)), rc.bottom), rail);
        // A light sidebar needs a line between it and the page.
        if (lightRail())
            fill(dc, bounds(px(UI_SIDEBAR_WIDTH(compact)) - 1, 0, px(UI_SIDEBAR_WIDTH(compact)), rc.bottom), outline);
        const int iconSize = px(UI_LOGO_SIZE(compact));
        auto icon = LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_ENGLISH), IMAGE_ICON,
                               iconSize, iconSize, LR_SHARED);
        DrawIconEx(dc, px(UI_LOGO_LEFT(compact)), px(UI_LOGO_TOP(compact)), static_cast<HICON>(icon),
                   iconSize, iconSize, 0, nullptr, DI_NORMAL);
        if (!compact) {
            wchar_t product[PRODUCT_NAME_BUFFER_LETTERS] = {};
            LoadStringW(GetModuleHandleW(nullptr), IDS_PRODUCT, product, PRODUCT_NAME_BUFFER_LETTERS);
            label(dc, UI_PRODUCT_NAME_LEFT, UI_PRODUCT_NAME_TOP, UI_PRODUCT_NAME_WIDTH,
                  UI_PRODUCT_NAME_HEIGHT, product, bold, railText);
            box(dc, UI_STATUS_DOT_LEFT, UI_STATUS_DOT_TOP, UI_STATUS_DOT_SIZE, UI_STATUS_DOT_SIZE,
                UI_STATUS_DOT_SIZE / 2, UI_STATUS_DOT_COLOR);
            label(dc, UI_ONLINE_TEXT_LEFT, UI_ONLINE_TEXT_TOP, UI_ONLINE_TEXT_WIDTH, UI_ONLINE_TEXT_HEIGHT,
                  room.signedIn() ? uiText(IDS_SIGNED_IN) : uiText(IDS_OFFLINE), normal, railMuted);
            if (editing && !picking && !onLicense && !room.visible) {
                const wchar_t *captions[] = {uiText(IDS_SENTENCE_PROGRESSION),
                                             uiText(IDS_DELAY_AFTER_SCORING), uiText(IDS_MINIMUM_TOTAL),
                                             uiText(IDS_REFERENCE_AUDIO)};
                for (int i = 0; i < int(_countof(captions)); ++i)
                    if (railShows(RailSettings, i))
                        label(dc, UI_SIDEBAR_CONTENT_LEFT, UI_SIDEBAR_OPTION_LABEL_TOP
                              + UI_SIDEBAR_OPTION_ROW_HEIGHT * (i - railTop), UI_SIDEBAR_CONTENT_WIDTH,
                              UI_SIDEBAR_OPTION_LABEL_HEIGHT, captions[i], i ? normal : bold,
                              i ? railMuted : railText);
            } else if (!picking)
                label(dc, UI_UNIT_LIST_TITLE_LEFT, UI_UNIT_LIST_TITLE_TOP, UI_UNIT_LIST_TITLE_WIDTH,
                      UI_UNIT_LIST_TITLE_HEIGHT,
                      customStudy() ? wstring(uiText(IDS_MY_SENTENCE_HEADING))
                      : grade ? capitals(gradeName(grade)) + uiText(IDS_UNITS_HEADING)
                          : wstring(uiText(IDS_CHOOSE_A_GRADE_HEADING)),
                      smallFont, railMuted);
            fill(dc, bounds(px(UI_SIDEBAR_CONTENT_LEFT), px(viewHeight - UI_SIDEBAR_DIVIDER_BOTTOM),
                            px(UI_SIDEBAR_CONTENT_LEFT + UI_SIDEBAR_CONTENT_WIDTH),
                            px(viewHeight - UI_SIDEBAR_DIVIDER_BOTTOM + 1)),
                                blend(rail, railText, UI_SIDEBAR_DIVIDER_PERCENT));
        }
        if (room.visible && !onLicense)
            paintRoom(dc);
        else if (onLicense)
            paintLicense(dc);
        else if (editing)
            paintSettings(dc);
        else
            paintLesson(dc);
    }
    // The sidebar stays in place while the page scrolls.
    int edge = picking && !onLicense ? 0 : px(UI_SIDEBAR_WIDTH(compact));
    BitBlt(dest, 0, 0, edge, view.bottom, dc, 0, 0, SRCCOPY);
    const int header = px(headerHeight()), footer = px(footerHeight()), footerTop = view.bottom - footer;
    BitBlt(dest, edge, header, view.right - edge, footerTop - header, dc, edge, px(pageTop) + header, SRCCOPY);
    if (header) {
        if (pageTop > 0)
            fill(dc, bounds(edge, header - px(1), rc.right, header), outline);
        BitBlt(dest, edge, 0, view.right - edge, header, dc, edge, 0, SRCCOPY);
    }
    if (footer) {
        // The lower end of the page stays in place too, with a line above it while the page scrolls.
        if (height > viewHeight)
            fill(dc, bounds(edge, rc.bottom - footer, rc.right, rc.bottom - footer + px(1)), outline);
        BitBlt(dest, edge, footerTop, view.right - edge, footer, dc, edge, rc.bottom - footer, SRCCOPY);
    }
    SelectObject(dc, previous);
    DeleteObject(bitmap);
    DeleteDC(dc);
    EndPaint(window, &ps);
}
