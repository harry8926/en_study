// Owner-drawn buttons, navigation and preparation progress.
// Member definitions included inside App.

void drawButton(DRAWITEMSTRUCT &d) {
    int id = int(d.CtlID), w = MulDiv(d.rcItem.right, 96, dpi), h = MulDiv(d.rcItem.bottom, 96, dpi);
    bool unitButton = id >= FirstUnit, nav = id == SidebarToggle || unitButton || id == Home || id == StudyBack || id == Study ||
                                             id == Talk || id == Options || id == LicensePage ||
                                             id == TestRoom;
    bool role = id >= Anna && id <= Clara;
    bool active = role         ? id - Anna == selected(Role)
                  : unitButton ? !catalog && id - FirstUnit == selected(UnitBox)
                               : id == (room.visible ? TestRoom
                                        : onLicense  ? LicensePage
                                        : editing    ? Options
                                        : study      ? Study
                                                     : Talk);
    bool primary = id == IDOK || id == RoomAction || id == MainAction || id == Activate ||
                   id == ContinuePractice || id == Done || (!unitButton && active);
    bool disabled = d.itemState & ODS_DISABLED,
         over = !disabled && (hot == d.hwndItem || d.itemState & ODS_SELECTED);
    COLORREF bg = nav    ? (active ? blend(navy, primaryFill, 45)
                            : over ? blend(navy, white, 10)
                                   : navy)
                  : over ? tint
                         : surface;
    if (primary)
        bg = disabled ? blend(primaryFill, navy, 35) : over ? blend(primaryFill, navy, 21) : primaryFill;
    COLORREF fg = primary || active ? white : nav ? lavender : disabled ? muted : accent;
    if (role && !active && !over)
        bg = paper;
    bool card = role || id == CopyId || id == RoomLibrary || id == RoomRefresh || id == LanguageBox ||
                id == ReviewSwitch || (id == ScoreDetails && study && !silentReview());
    auto dc = d.hDC;
    fill(dc, d.rcItem, nav ? navy : card ? surface : paper);
    if (id == Prepare && job == Task::PrepareModels) {
        int value = preparePercent.load();
        box(dc, 0, 0, w - 1, h - 1, 11, controlBorder(true));
        box(dc, 1, 1, w - 3, h - 3, 10, surface);
        label(dc, 13, 3, w - 20, 25, L"Preparing  " + num(value) + L"%", bold, accent);
        box(dc, 13, 32, w - 26, 6, 3, outline);
        box(dc, 13, 32, max(6, (w - 26) * value / 100), 6, 3, primaryFill);
        return;
    }
    bool focus = (d.itemState & ODS_FOCUS) && !(d.itemState & ODS_NOFOCUSRECT);
    if (id == CueBack || id == CueNext) {
        // Continue the Study card gradient through the rounded corners.
        POINT origin = {px(left), px(100)};
        MapWindowPoints(window, d.hwndItem, &origin, 1);
        box(dc, MulDiv(origin.x, 96, dpi), MulDiv(origin.y, 96, dpi), span(), 168, 20,
            blend(primaryFill, navy, 23), true);
        bool back = id == CueBack;
        int border = focus ? 2 : 1;
        COLORREF face = disabled                       ? blend(surface, paper, 55)
                        : (d.itemState & ODS_SELECTED) ? blend(surface, accent, 25)
                        : over                         ? tint
                                                       : surface;
        COLORREF text = disabled ? muted : accent;
        box(dc, 0, 0, w - 1, h - 1, 15, focus ? white : over ? lavender : outline);
        box(dc, border, border, w - 1 - 2 * border, h - 1 - 2 * border, 15 - border, face);
        wchar_t caption[32] = {};
        GetWindowTextW(d.hwndItem, caption, 32);
        label(dc, back ? 32 : 17, 0, w - 36, h - 1, caption, bold, text);
        glyph(dc, back ? 10 : w - 30, (h - 20) / 2, back ? Prev : Next, text);
        return;
    }
    if (id >= FirstGrade && id < FirstUnit) {
        bool level = id < FirstCard;
        int i = id - (level ? FirstGrade : FirstCard);
        box(dc, 0, 0, w - 1, h - 1, 15, focus || over ? accent : outline);
        box(dc, 2, 2, w - 5, h - 5, 13, over ? tint : surface);
        if (level) {
            label(dc, 22, 14, w - 44, 25, L"FAMILY ALBUM", smallFont, accent);
            label(dc, 22, 40, w - 64, 37, L"Grade " + num(i + 1), title, ink);
            int low = gradeLength(units.front(), i + 1), high = low;
            for (size_t j = 1; j < units.size(); ++j) {
                int count = gradeLength(units[j], i + 1);
                low = min(low, count);
                high = max(high, count);
            }
            wstring range = low == high ? num(low) : num(low) + L"\u2013" + num(high);
            label(dc, 22, 83, w - 44, 25, num(int(units.size())) + L" units    /    " + range + L" sentences",
                  normal, muted);
        } else {
            box(dc, 18, (h - 42) / 2, 42, 42, 12, primaryFill);
            label(dc, 29, (h - 42) / 2, 32, 42, L"0" + num(i + 1), bold, white);
            label(dc, 78, (h - 56) / 2, w - 142, 29, wide(units[i].title), brand, ink);
            label(dc, 78, (h - 56) / 2 + 30, w - 142, 24, wide(units[i].summary), normal, muted);
        }
        glyph(dc, w - 42, (h - 20) / 2, Next, accent);
        return;
    }
    if (id >= PickEnglish && id <= PickChinese) {
        drawLanguage(dc, id - PickEnglish, w, h, over, (d.itemState & ODS_FOCUS) != 0);
        return;
    }
    int edge = focus ? 2 : (!nav ? 1 : 0);
    if (edge)
        box(dc, 0, 0, w - 1, h - 1, 11,
            focus     ? (nav ? lavender : accent)
            : primary ? blend(bg, navy, 20)
            : over    ? accent
                      : controlBorder(!disabled));
    box(dc, edge, edge, w - 1 - edge * 2, h - 1 - edge * 2, 11 - edge, bg);
    wchar_t text[128] = {};
    GetWindowTextW(d.hwndItem, text, 128);
    if (nav) {
        if (id == SidebarToggle) {
            glyph(dc, (w - 20) / 2, (h - 20) / 2, compact ? Next : Prev, fg);
            return;
        }
        if (compact) {
            if (unitButton) {
                RECT r = d.rcItem;
                HGDIOBJ old = SelectObject(dc, bold);
                SetTextColor(dc, fg);
                SetBkMode(dc, TRANSPARENT);
                DrawTextW(dc, num(id - FirstUnit + 1).c_str(), -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                SelectObject(dc, old);
            } else {
                glyph(dc, (w - 20) / 2, (h - 20) / 2, id, fg);
            }
            return;
        }
        if (unitButton) {
            box(dc, 10, 8, 29, 28, 8, active ? primaryFill : blend(navy, white, 10));
            label(dc, 16, 8, 25, 28, L"0" + num(id - FirstUnit + 1), smallFont, fg);
        } else
            glyph(dc, 14, (h - 20) / 2, id, fg);
        label(dc, 49, 0, w - 53, h, text, unitButton ? normal : bold, fg);
    } else {
        if (id == Prev || id == Next) {
            glyph(dc, (w - 20) / 2, (h - 20) / 2, id, fg);
            return;
        }
        RECT r = d.rcItem;
        auto old = SelectObject(dc, primary ? brand : bold);
        int icon = actionIcon(id, text);
        if (icon) {
            SIZE extent = {};
            GetTextExtentPoint32W(dc, text, lstrlenW(text), &extent);
            // Keep the caption readable when a button is narrow or the font is enlarged.
            if (extent.cx + px(30) <= r.right) {
                int start = (w - MulDiv(extent.cx, 96, dpi) - 26) / 2;
                glyph(dc, start, (h - 20) / 2, icon, fg);
                r.left += px(26);
            }
        }
        SetTextColor(dc, fg);
        SetBkMode(dc, TRANSPARENT);
        DrawTextW(dc, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        SelectObject(dc, old);
    }
}
