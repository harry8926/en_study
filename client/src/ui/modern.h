// Display and input helpers for App. All layout coordinates are in 96-dpi units.
int left;
bool compact;
#include "designer.inl"
HFONT smallFont, brand;
bool editing;
HWND hot;

int span() const {
    return width - left - 32;
}

int panel() const {
    return study ? 352 : 292;
}

bool preparing() const {
    return !study && !running && !finished;
}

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
    DeleteObject(pale);
    DeleteObject(surfaceBrush);
    if (editBrush)
        DeleteObject(editBrush);
    editColor = blend(surface, accent, 7);
    editBrush = CreateSolidBrush(editColor);
    pale = CreateSolidBrush(paper);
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
    RedrawWindow(window, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

#include "selectors.inl"

#include "drawing.inl"
#include "scrollbars.inl"

#include "language_view.inl"

#include "sentence_list.inl"

#include "buttons.inl"

void editFrame(HDC dc, HWND edit, int x, int y, int w, int h, bool invalid = false) {
    bool active = GetFocus() == edit;
    int pad = active ? 2 : 1;
    box(dc, x, y, w, h, 10, invalid ? amber : active ? accent : outline);
    box(dc, x + pad, y + pad, w - pad * 2, h - pad * 2, 10 - pad, editColor);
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
    auto bitmap = CreateCompatibleBitmap(dest, rc.right, rc.bottom);
    auto previous = SelectObject(dc, bitmap);
    FillRect(dc, &rc, pale);
    if (picking && !onLicense)
        paintPicker(dc);
    else {
        fill(dc, bounds(0, 0, px(compact ? 76 : 246), rc.bottom), navy);
        const int iconSize = px(compact ? 38 : 46);
        auto icon = LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_ENGLISH), IMAGE_ICON,
                               iconSize, iconSize, LR_SHARED);
        DrawIconEx(dc, px(compact ? 19 : 20), px(compact ? 8 : 25), static_cast<HICON>(icon),
                   iconSize, iconSize, 0, nullptr, DI_NORMAL);
        if (!compact) {
            wchar_t product[64] = {};
            LoadStringW(GetModuleHandleW(nullptr), IDS_PRODUCT, product, 64);
            label(dc, 72, 23, 130, 26, product, bold, white);
            box(dc, 78, 57, 8, 8, 4, RGB(82, 222, 184));
            label(dc, 94, 50, 146, 22, room.signedIn() ? L"Signed in" : L"Offline", normal, lavender);
            if (editing && !picking && !onLicense && !room.visible) {
                label(dc, 22, 253, 216, 30, L"Sentence progression", bold, white);
                label(dc, 22, 332, 210, 26, L"Delay after scoring", normal, lavender);
                label(dc, 22, 409, 210, 26, L"Minimum total", normal, lavender);
                label(dc, 22, 487, 212, 26, L"Reference audio", normal, lavender);
            } else if (!picking)
                label(dc, 27, 253, 210, 30,
                      customStudy() ? wstring(L"MY SENTENCE")
                      : study ? (grade ? L"GRADE " + num(grade) + L"   /   UNITS" : wstring(L"CHOOSE A GRADE"))
                              : wstring(L"FAMILY ALBUM"),
                      smallFont, lavender);
            fill(dc, bounds(px(22), px(height - 138), px(224), px(height - 137)), blend(navy, white, 15));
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
    BitBlt(dest, 0, 0, rc.right, rc.bottom, dc, 0, 0, SRCCOPY);
    SelectObject(dc, previous);
    DeleteObject(bitmap);
    DeleteDC(dc);
    EndPaint(window, &ps);
}
