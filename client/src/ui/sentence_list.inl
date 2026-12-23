// Study sentence rows, speakers and pronunciation guides.
// Member definitions included inside App.

void drawSentence(DRAWITEMSTRUCT &d) {
    if (d.itemID == UINT(-1))
        return;
    int row = int(d.itemID);
    if (row > lineCount())
        return;
    bool playing = allLines() && row == turn + 1;
    bool chosen = (d.itemState & ODS_SELECTED) != 0 || playing;
    fill(d.hDC, d.rcItem, chosen ? tint : surface);
    RECT r = d.rcItem;
    r.left += px(12);
    r.right -= px(8);
    if (row) {
        int side = min(px(32), int(r.bottom - r.top) - px(3));
        drawLineSpeaker(d.hDC, unit().lines[row - 1], r.left, r.top + (r.bottom - r.top - side) / 2, side);
        r.left += side + px(8);
    }
    auto old = SelectObject(d.hDC, chosen ? bold : normal);
    SetBkMode(d.hDC, TRANSPARENT);
    SetTextColor(d.hDC, chosen ? accent : ink);
    wstring text = row ? num(row) + L"    " + wide(names[roleOf(unit().lines[row - 1])])
                       : L"All sentences     /     " + num(lineCount()) + L" lines in one recording";
    if (row)
        text += L"    " + wide(unit().lines[row - 1].text);
    SelectObject(d.hDC, textFont(chosen ? bold : normal, text));
    if (row && !checked(HideStudy) && row <= int(passageGuides.size())) {
        RECT sub = r;
        sub.top = r.bottom = r.top + px(25);
        DrawTextW(d.hDC, text.c_str(), -1, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
        text = passageGuides[row - 1];
        SetTextColor(d.hDC, chosen ? accent : muted);
        SelectObject(d.hDC, textFont(normal, text));
        r = sub;
    }
    DrawTextW(d.hDC, text.c_str(), -1, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(d.hDC, old);
    if (d.itemState & ODS_FOCUS)
        DrawFocusRect(d.hDC, &d.rcItem);
}
