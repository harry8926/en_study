// Owner-drawn buttons, navigation and preparation progress.
// Member definitions included inside App.

// The sidebar entry of the current page or unit.
bool activeEntry(int id) const {
    return id >= FirstUnit ? !catalog && id - FirstUnit == selected(UnitBox)
                           : id == (room.visible ? TestRoom
                                    : onLicense  ? LicensePage
                                    : editing    ? Options
                                    : study      ? Study
                                                 : Talk);
}

// Redraw only the sidebar entries whose highlight has changed.
map<int, bool> shownEntries;

void refreshSidebar() {
    const int pages[] = {Study, Talk, Options, LicensePage, TestRoom};
    for (int i = 0; i < int(_countof(pages)) + UnitSlots; ++i) {
        int id = i < int(_countof(pages)) ? pages[i] : FirstUnit + i - int(_countof(pages));
        bool active = activeEntry(id);
        map<int, bool>::iterator known = shownEntries.find(id);
        if (known != shownEntries.end() && known->second == active)
            continue;
        shownEntries[id] = active;
        InvalidateRect(get(id), NULL, FALSE);
    }
}

#define TEXT_SEPARATOR L"    /    "

#define BUTTON_CAPTION_MAX 128 // letters, including the end mark
#define DRAW_TEXT_CENTERED (DT_CENTER | DT_VCENTER | DT_SINGLELINE)

// State of the button in a DRAWITEMSTRUCT
#define IS_DISABLED(item) (((item).itemState & ODS_DISABLED) != 0)
#define IS_PRESSED(item) (((item).itemState & ODS_SELECTED) != 0)
#define HAS_FOCUS(item) (((item).itemState & ODS_FOCUS) != 0)
#define SHOWS_FOCUS(item) (HAS_FOCUS(item) && !((item).itemState & ODS_NOFOCUSRECT))

// Groups of buttons that share a look. Add a new button to the group it should match.
#define IS_UNIT_ROW(id) ((id) >= FirstUnit)
#define IS_SIDEBAR_BUTTON(id)                                                                          \
    (IS_UNIT_ROW(id) || (id) == SidebarToggle || (id) == Home || (id) == StudyBack ||               \
     (id) == Study || (id) == Talk || (id) == TestRoom || (id) == LicensePage || (id) == Options)
#define IS_SPEAKER_BUTTON(id) ((id) >= Anna && (id) <= Clara)
// Filled with the theme color
#define IS_MAIN_BUTTON(id)                                                                             \
    ((id) == IDOK || (id) == RoomAction || (id) == MainAction || (id) == Activate ||                \
     (id) == ContinuePractice || (id) == Done)
// Placed on a white panel instead of the page background
#define IS_ON_WHITE_PANEL(id)                                                                            \
    ((id) == CopyId || (id) == RoomLibrary || (id) == RoomRefresh || (id) == LanguageBox ||         \
     (id) == ReviewSwitch)
#define IS_LINE_BUTTON(id) ((id) == CueBack || (id) == CueNext)
#define IS_GRADE_OR_UNIT_CARD(id) ((id) >= FirstGrade && (id) < FirstUnit)
#define IS_LANGUAGE_CARD(id) ((id) >= PickEnglish && (id) <= PickChinese)
#define IS_ARROW_BUTTON(id) ((id) == Prev || (id) == Next)

static wstring unitNumber(int index) {
    return (index < 9 ? L"0" : L"") + num(index + 1);
}

void centered(HDC dc, int x, int y, int w, int h, const wstring &s, HFONT face, COLORREF color) {
    RECT r = {px(x), px(y), px(x + w), px(y + h)};
    HGDIOBJ old = SelectObject(dc, textFont(face, s));
    SetTextColor(dc, color);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, s.c_str(), -1, &r, DRAW_TEXT_CENTERED | DT_NOPREFIX);
    SelectObject(dc, old);
}

void drawButton(DRAWITEMSTRUCT &d) {
    int id = int(d.CtlID), w = TO_LOGICAL(d.rcItem.right), h = TO_LOGICAL(d.rcItem.bottom);
    bool unitButton = IS_UNIT_ROW(id), nav = IS_SIDEBAR_BUTTON(id), role = IS_SPEAKER_BUTTON(id);
    bool active = role ? id - Anna == selected(Role) : activeEntry(id);
    bool primary = IS_MAIN_BUTTON(id) || (!unitButton && active);
    bool disabled = IS_DISABLED(d), over = !disabled && (hot == d.hwndItem || IS_PRESSED(d));
    COLORREF bg = nav    ? (active ? railSelected
                            : over ? (lightRail() ? tint : blend(rail, railText, UI_SIDEBAR_HOVER_PERCENT))
                                   : rail)
                  : over ? tint
                         : surface;
    if (primary)
        bg = disabled ? blend(primaryFill, navy, UI_MAIN_BUTTON_DISABLED_PERCENT)
             : over   ? blend(primaryFill, navy, UI_MAIN_BUTTON_HOVER_PERCENT)
                      : primaryFill;
    COLORREF fg = primary ? white
                  : active   ? (nav ? railSelectedText : white)
                  : nav && id == StudyBack && disabled ? blend(rail, railMuted, UI_BACK_DISABLED_TEXT_PERCENT)
                  : nav      ? railMuted
                  : disabled ? muted
                             : accent;
    if (role && !active && !over)
        bg = paper;
    bool card = role || IS_ON_WHITE_PANEL(id) || (id == ScoreDetails && study && !silentReview());
    Canvas canvas(d.hDC, d.rcItem);
    HDC dc = canvas.dc;
    fill(dc, d.rcItem, nav ? rail : card ? surface : paper);
    if (id == Prepare && job == Task::PrepareModels) {
        int value = preparePercent.load();
        box(dc, 0, 0, w - 1, h - 1, UI_BUTTON_CORNER, controlBorder(true));
        box(dc, UI_BORDER_THICKNESS, UI_BORDER_THICKNESS, w - 1 - 2 * UI_BORDER_THICKNESS,
            h - 1 - 2 * UI_BORDER_THICKNESS, UI_BUTTON_CORNER - UI_BORDER_THICKNESS, surface);
        label(dc, UI_PREPARE_PADDING, UI_PREPARE_TEXT_TOP, w - UI_PREPARE_PADDING - UI_PREPARE_TEXT_RIGHT,
              UI_PREPARE_TEXT_HEIGHT, uiText(IDS_PREPARING_PERCENT) + num(value) + L"%", bold, accent);
        const int barWidth = w - 2 * UI_PREPARE_PADDING;
        box(dc, UI_PREPARE_PADDING, UI_PREPARE_BAR_TOP, barWidth, UI_PREPARE_BAR_HEIGHT,
            UI_PREPARE_BAR_HEIGHT / 2, outline);
        box(dc, UI_PREPARE_PADDING, UI_PREPARE_BAR_TOP, max(UI_PREPARE_BAR_HEIGHT, barWidth * value / 100),
            UI_PREPARE_BAR_HEIGHT, UI_PREPARE_BAR_HEIGHT / 2, primaryFill);
        return;
    }
    bool focus = SHOWS_FOCUS(d);
    if (IS_LINE_BUTTON(id)) {
        // Continue the Study card gradient through the rounded corners.
        POINT origin = {px(left), px(UI_PANEL_TOP) - px(pageTop)};
        MapWindowPoints(window, d.hwndItem, &origin, 1);
        box(dc, TO_LOGICAL(origin.x), TO_LOGICAL(origin.y), span(), UI_SENTENCE_CARD_HEIGHT,
            UI_SENTENCE_CARD_CORNER, blend(primaryFill, navy, UI_SENTENCE_CARD_DARKEN_PERCENT), true);
        bool back = id == CueBack;
        int border = focus ? UI_FOCUS_BORDER_THICKNESS : UI_BORDER_THICKNESS;
        COLORREF face = disabled                       ? blend(surface, paper, UI_LINE_BUTTON_DISABLED_PERCENT)
                        : IS_PRESSED(d) ? blend(surface, accent, UI_LINE_BUTTON_PRESSED_PERCENT)
                        : over                         ? tint
                                                       : surface;
        COLORREF text = disabled ? muted : accent;
        box(dc, 0, 0, w - 1, h - 1, UI_LINE_BUTTON_CORNER, focus ? white : over ? lavender : outline);
        box(dc, border, border, w - 1 - 2 * border, h - 1 - 2 * border, UI_LINE_BUTTON_CORNER - border, face);
        wchar_t caption[BUTTON_CAPTION_MAX] = {};
        GetWindowTextW(d.hwndItem, caption, BUTTON_CAPTION_MAX);
        label(dc, UI_LINE_BUTTON_TEXT_LEFT(back), 0, w - UI_LINE_BUTTON_ICON_SPACE, h - 1, caption, bold, text);
        glyph(dc, back ? UI_LINE_BUTTON_ICON_LEFT : w - UI_LINE_BUTTON_ICON_LEFT - UI_ICON_SIZE,
              CENTERED(h, UI_ICON_SIZE), back ? Prev : Next, text);
        return;
    }
    if (IS_GRADE_OR_UNIT_CARD(id)) {
        bool level = id < FirstCard;
        int i = id - (level ? FirstGrade : FirstCard);
        box(dc, 0, 0, w - 1, h - 1, UI_CARD_CORNER, focus || over ? accent : outline);
        box(dc, UI_CARD_BORDER_THICKNESS, UI_CARD_BORDER_THICKNESS, w - 1 - 2 * UI_CARD_BORDER_THICKNESS,
            h - 1 - 2 * UI_CARD_BORDER_THICKNESS, UI_CARD_CORNER - UI_CARD_BORDER_THICKNESS,
            over ? tint : surface);
        if (level) {
            label(dc, UI_GRADE_CARD_TEXT_LEFT, UI_GRADE_CARD_CAPTION_TOP, w - 2 * UI_GRADE_CARD_TEXT_LEFT,
                  UI_GRADE_CARD_SMALL_TEXT_HEIGHT,
                  study ? uiText(IDS_STUDY_HEADING) : uiText(IDS_CONVERSATIONS),
                      smallFont, accent);
            label(dc, UI_GRADE_CARD_TEXT_LEFT, UI_GRADE_CARD_TITLE_TOP,
                  w - UI_GRADE_CARD_TEXT_LEFT - UI_CARD_ARROW_RIGHT, UI_GRADE_CARD_TITLE_HEIGHT,
                  gradeName(i + 1), title, ink);
            const vector<Unit> &list = gradeUnits(i + 1);
            int low = int(list.front().lines.size()), high = low;
            for (size_t j = 1; j < list.size(); ++j) {
                int count = int(list[j].lines.size());
                low = min(low, count);
                high = max(high, count);
            }
            wstring range = low == high ? num(low) : num(low) + L"\u2013" + num(high);
            label(dc, UI_GRADE_CARD_TEXT_LEFT, UI_GRADE_CARD_DETAILS_TOP, w - 2 * UI_GRADE_CARD_TEXT_LEFT,
                  UI_GRADE_CARD_SMALL_TEXT_HEIGHT,
                  num(int(list.size())) + uiText(list.size() == 1 ? IDS_ONE_UNIT_SUFFIX : IDS_UNITS_SUFFIX) + TEXT_SEPARATOR + range
                      + uiText(high == 1 ? IDS_ONE_SENTENCE_SUFFIX : IDS_SENTENCES_SUFFIX), normal, muted);
        } else {
            int numberY = CENTERED(h, UI_UNIT_CARD_NUMBER_SIZE), textY = CENTERED(h, UI_UNIT_CARD_TEXT_HEIGHT);
            const int textWidth = w - UI_UNIT_CARD_TEXT_LEFT - UI_UNIT_CARD_TEXT_RIGHT;
            box(dc, UI_UNIT_CARD_NUMBER_LEFT, numberY, UI_UNIT_CARD_NUMBER_SIZE, UI_UNIT_CARD_NUMBER_SIZE,
                UI_UNIT_CARD_NUMBER_CORNER, primaryFill);
            centered(dc, UI_UNIT_CARD_NUMBER_LEFT, numberY, UI_UNIT_CARD_NUMBER_SIZE, UI_UNIT_CARD_NUMBER_SIZE,
                     unitNumber(i), bold, white);
            label(dc, UI_UNIT_CARD_TEXT_LEFT, textY, textWidth, UI_UNIT_CARD_TITLE_HEIGHT,
                  wide(stories()[i].title), brand, ink);
            label(dc, UI_UNIT_CARD_TEXT_LEFT, textY + UI_UNIT_CARD_SUMMARY_OFFSET, textWidth,
                  UI_UNIT_CARD_SUMMARY_HEIGHT, wide(stories()[i].summary), normal, muted);
        }
        glyph(dc, w - UI_CARD_ARROW_RIGHT, CENTERED(h, UI_ICON_SIZE), Next, accent);
        return;
    }
    if (IS_LANGUAGE_CARD(id)) {
        drawLanguage(dc, id - PickEnglish, w, h, over, HAS_FOCUS(d));
        return;
    }
    int edge = focus ? UI_FOCUS_BORDER_THICKNESS : (!nav ? UI_BORDER_THICKNESS : 0);
    if (edge)
        box(dc, 0, 0, w - 1, h - 1, UI_BUTTON_CORNER,
            focus     ? (nav ? railMuted : accent)
            : primary ? blend(bg, navy, UI_MAIN_BUTTON_BORDER_PERCENT)
            : over    ? accent
                      : controlBorder(!disabled));
    box(dc, edge, edge, w - 1 - edge * 2, h - 1 - edge * 2, UI_BUTTON_CORNER - edge, bg);
    wchar_t text[BUTTON_CAPTION_MAX] = {};
    GetWindowTextW(d.hwndItem, text, BUTTON_CAPTION_MAX);
    if (nav) {
        if (id == SidebarToggle) {
            glyph(dc, CENTERED(w, UI_ICON_SIZE), CENTERED(h, UI_ICON_SIZE), SidebarToggle, fg);
            return;
        }
        if (compact) {
            if (unitButton) {
                RECT r = d.rcItem;
                HGDIOBJ old = SelectObject(dc, bold);
                SetTextColor(dc, fg);
                SetBkMode(dc, TRANSPARENT);
                DrawTextW(dc, num(id - FirstUnit + 1).c_str(), -1, &r, DRAW_TEXT_CENTERED);
                SelectObject(dc, old);
            } else {
                glyph(dc, CENTERED(w, UI_ICON_SIZE), CENTERED(h, UI_ICON_SIZE), id, fg);
            }
            return;
        }
        if (unitButton) {
            int badgeY = CENTERED(h, UI_UNIT_ROW_NUMBER_HEIGHT);
            box(dc, UI_UNIT_ROW_NUMBER_LEFT, badgeY, UI_UNIT_ROW_NUMBER_WIDTH, UI_UNIT_ROW_NUMBER_HEIGHT,
                UI_UNIT_ROW_NUMBER_CORNER,
                active ? primaryFill : blend(rail, railText, UI_UNIT_ROW_NUMBER_PERCENT));
            centered(dc, UI_UNIT_ROW_NUMBER_LEFT, badgeY, UI_UNIT_ROW_NUMBER_WIDTH, UI_UNIT_ROW_NUMBER_HEIGHT,
                     unitNumber(id - FirstUnit), smallFont, active ? white : fg);
        } else
            glyph(dc, UI_SIDEBAR_BUTTON_ICON_LEFT, CENTERED(h, UI_ICON_SIZE), id, fg);
        label(dc, UI_SIDEBAR_BUTTON_TEXT_LEFT, 0,
              w - UI_SIDEBAR_BUTTON_TEXT_LEFT - UI_SIDEBAR_BUTTON_TEXT_RIGHT, h, text,
              unitButton ? normal : bold, fg);
    } else {
        if (IS_ARROW_BUTTON(id)) {
            glyph(dc, CENTERED(w, UI_ICON_SIZE), CENTERED(h, UI_ICON_SIZE), id, fg);
            return;
        }
        RECT r = d.rcItem;
        auto old = SelectObject(dc, textFont(primary ? brand : bold, text));
        const int icon = actionIcon(id, text), iconSpace = UI_ICON_SIZE + UI_ICON_TEXT_GAP;
        if (icon) {
            SIZE extent = {};
            GetTextExtentPoint32W(dc, text, lstrlenW(text), &extent);
            // Keep the caption readable when a button is narrow or the font is enlarged.
            if (extent.cx + px(iconSpace + UI_ICON_TEXT_MIN_MARGIN) <= r.right) {
                int start = CENTERED(w, TO_LOGICAL(extent.cx) + iconSpace);
                glyph(dc, start, CENTERED(h, UI_ICON_SIZE), icon, fg);
                r.left += px(iconSpace);
            }
        }
        SetTextColor(dc, fg);
        SetBkMode(dc, TRANSPARENT);
        DrawTextW(dc, text, -1, &r, DRAW_TEXT_CENTERED | DT_NOPREFIX);
        SelectObject(dc, old);
    }
}
