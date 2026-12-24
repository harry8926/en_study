// Shared GDI+ drawing primitives and typography.
// Member definitions included inside App.

static Gdiplus::Color rgb(COLORREF c) {
    return Gdiplus::Color(GetRValue(c), GetGValue(c), GetBValue(c));
}

// Compose a control off screen and copy it once, so that its layers never show.
// Drawing starts at 0, 0 of the area. Draw directly if memory is short.
struct Canvas {
    HDC dest, dc;
    HBITMAP bitmap;
    HGDIOBJ old;
    int x, y, w, h;

    Canvas(HDC target, const RECT &r)
        : dest(target), dc(CreateCompatibleDC(target)), bitmap(NULL), old(NULL), x(r.left), y(r.top),
          w(r.right - r.left), h(r.bottom - r.top) {
        if (dc)
            bitmap = CreateCompatibleBitmap(target, max(1, w), max(1, h));
        if (bitmap) {
            old = SelectObject(dc, bitmap);
            return;
        }
        if (dc)
            DeleteDC(dc);
        dc = target;
    }

    ~Canvas() {
        if (!bitmap)
            return;
        BitBlt(dest, x, y, w, h, dc, 0, 0, SRCCOPY);
        SelectObject(dc, old);
        DeleteObject(bitmap);
        DeleteDC(dc);
    }

private:
    Canvas(const Canvas &);
    Canvas &operator=(const Canvas &);
};

void box(HDC dc, int x, int y, int w, int h, int radius, COLORREF color, bool hero = false) {
    using namespace Gdiplus;
    Graphics g(dc);
    g.ScaleTransform(dpi / 96.f, dpi / 96.f);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    GraphicsPath path;
    int d = radius * 2;
    path.AddArc(x, y, d, d, 180, 90);
    path.AddArc(x + w - d, y, d, d, 270, 90);
    path.AddArc(x + w - d, y + h - d, d, d, 0, 90);
    path.AddArc(x, y + h - d, d, d, 90, 90);
    path.CloseFigure();
    if (hero) {
        LinearGradientBrush brush(Point(x, y), Point(x + w, y + h), rgb(color), rgb(gradient));
        g.FillPath(&brush, &path);
        g.SetClip(&path);
        SolidBrush glow(Color(17, 255, 255, 255));
        g.FillEllipse(&glow, x + w - 183, y - 163, 310, 310);
        g.FillEllipse(&glow, x + w - 128, y + 68, 230, 230);
    } else {
        SolidBrush brush(rgb(color));
        g.FillPath(&brush, &path);
    }
}

static const int SendIcon = -1, LockIcon = -2, SaveIcon = -3, ListIcon = -4;

int actionIcon(int id, const wchar_t *caption) const {
    if (id == MainAction) {
        if (!wcscmp(caption, L"Submit reply")) return SendIcon;
        if (!wcscmp(caption, L"Stop")) return End;
        if (job != Task::None) return 0;
        return study ? CheckMic : WordPlay;
    }
    if (id == RoomAction) {
        if (!wcscmp(caption, L"Record answer")) return CheckMic;
        if (!wcscmp(caption, L"Submit recording") || !wcscmp(caption, L"End, evaluate and submit"))
            return SendIcon;
        if (!wcscmp(caption, L"Hear example")) return Example;
        if (!wcscmp(caption, L"Start test")) return WordPlay;
        return 0;
    }
    switch (id) {
    case Pause: return paused ? WordPlay : Pause;
    case RoomPrevious: return Prev;
    case RoomNext: return Next;
    case Done: return SaveIcon;
    case RoomPassword: return LockIcon;
    case PickLicense: return LicensePage;
    case RoomLibrary: return Study;
    case RoomDetails:
    case ScoreDetails: return ListIcon;
    case ReviewSwitch: return review ? ListIcon : PersonScore;
    case Example: case Replay: case WordPlay: case CheckMic: case End: case Skip:
    case CustomSentence: case RoomRefresh: case CopyId: case PersonScore:
    case Prepare: case OpenWave: case PickMP3: case Devices: case LanguageBox:
        return id;
    default: return 0;
    }
}

// A window with a side panel: filled while the sidebar is open, outlined while it is
// collapsed. The chevron points to where the panel will move.
static void panelIcon(Gdiplus::Graphics &g, Gdiplus::Color line, Gdiplus::Color fill, bool closed) {
    using namespace Gdiplus;
    Pen pen(line, 1.6f);
    pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    pen.SetLineJoin(LineJoinRound);
    if (!closed) {
        GraphicsPath panel;
        panel.AddArc(3.5f, 4.5f, 4.f, 4.f, 180, 90);
        panel.AddLine(5.5f, 4.5f, 8.f, 4.5f);
        panel.AddLine(8.f, 15.5f, 5.5f, 15.5f);
        panel.AddArc(3.5f, 11.5f, 4.f, 4.f, 90, 90);
        panel.CloseFigure();
        LinearGradientBrush shade(PointF(3.f, 4.f), PointF(8.f, 16.f), line, fill);
        g.FillPath(&shade, &panel);
    }
    GraphicsPath frame;
    frame.AddArc(1.f, 2.f, 8.f, 8.f, 180, 90);
    frame.AddArc(11.f, 2.f, 8.f, 8.f, 270, 90);
    frame.AddArc(11.f, 10.f, 8.f, 8.f, 0, 90);
    frame.AddArc(1.f, 10.f, 8.f, 8.f, 90, 90);
    frame.CloseFigure();
    g.DrawPath(&pen, &frame);
    if (closed)
        g.DrawLine(&pen, 6.5f, 6.5f, 6.5f, 13.5f);
    float tip = closed ? 14.5f : 11.5f, back = closed ? 11.8f : 14.2f;
    PointF chevron[] = {PointF(back, 7.3f), PointF(tip, 10.f), PointF(back, 12.7f)};
    g.DrawLines(&pen, chevron, 3);
}

void glyph(HDC dc, int x, int y, int id, COLORREF color) {
    using namespace Gdiplus;
    Graphics g(dc);
    g.ScaleTransform(dpi / 96.f, dpi / 96.f);
    g.TranslateTransform(float(x), float(y));
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    Pen pen(rgb(color), 1.8f);
    pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    auto stroke = [&](int a, int b, int c, int d) { g.DrawLine(&pen, a, b, c, d); };
    SolidBrush brush(rgb(color));
    if (id == SidebarToggle) {
        panelIcon(g, rgb(color), rgb(primaryFill), compact);
    } else if (id == Prev || id == Next) {
        int tip = id == Prev ? 6 : 14;
        stroke(20 - tip, 3, tip, 10);
        stroke(tip, 10, 20 - tip, 17);
    } else if (id == CheckMic) {
        g.DrawArc(&pen, 7, 1, 6, 6, 180, 180);
        g.DrawArc(&pen, 7, 6, 6, 6, 0, 180);
        stroke(7, 4, 7, 9);
        stroke(13, 4, 13, 9);
        g.DrawArc(&pen, 4, 3, 12, 12, 0, 180);
        stroke(10, 15, 10, 19);
        stroke(7, 19, 13, 19);
    } else if (id == SendIcon) {
        stroke(1, 8, 19, 1);
        stroke(19, 1, 12, 19);
        stroke(12, 19, 8, 12);
        stroke(8, 12, 1, 8);
        stroke(8, 12, 18, 2);
    } else if (id == WordPlay || id == Skip) {
        int x = id == Skip ? 2 : 5;
        Point triangle[] = {Point(x, 3), Point(x + 12, 10), Point(x, 17)};
        g.FillPolygon(&brush, triangle, 3);
        if (id == Skip) stroke(17, 3, 17, 17);
    } else if (id == Pause) {
        g.FillRectangle(&brush, 4, 3, 4, 14);
        g.FillRectangle(&brush, 12, 3, 4, 14);
    } else if (id == End) {
        g.FillRectangle(&brush, 4, 4, 12, 12);
    } else if (id == SaveIcon) {
        g.DrawRectangle(&pen, 2, 2, 16, 16);
        g.DrawRectangle(&pen, 6, 2, 8, 5);
        g.DrawRectangle(&pen, 6, 12, 8, 6);
    } else if (id == LockIcon) {
        g.DrawRectangle(&pen, 3, 8, 14, 10);
        g.DrawArc(&pen, 6, 1, 8, 12, 180, 180);
        stroke(10, 12, 10, 14);
    } else if (id == RoomRefresh) {
        g.DrawArc(&pen, 3, 3, 14, 14, 0, 320);
        stroke(16, 1, 16, 6);
        stroke(16, 6, 11, 6);
    } else if (id == CopyId) {
        g.DrawRectangle(&pen, 7, 7, 11, 11);
        stroke(13, 4, 13, 2);
        stroke(13, 2, 2, 2);
        stroke(2, 2, 2, 13);
        stroke(2, 13, 4, 13);
    } else if (id == CustomSentence) {
        stroke(2, 18, 3, 13);
        stroke(3, 13, 15, 1);
        stroke(15, 1, 19, 5);
        stroke(19, 5, 7, 17);
        stroke(7, 17, 2, 18);
        stroke(12, 4, 16, 8);
    } else if (id == TestRoom || id == ListIcon) {
        if (id == TestRoom) g.DrawRectangle(&pen, 2, 1, 16, 18);
        for (int i = 5; i <= 15; i += 5) {
            stroke(5, i, 6, i);
            stroke(10, i, 15, i);
        }
    } else if (id == PersonScore) {
        stroke(2, 18, 18, 18);
        stroke(5, 14, 5, 10);
        stroke(10, 14, 10, 3);
        stroke(15, 14, 15, 7);
    } else if (id == Prepare) {
        stroke(12, 1, 3, 11);
        stroke(3, 11, 9, 11);
        stroke(9, 11, 8, 19);
        stroke(8, 19, 17, 9);
        stroke(17, 9, 11, 9);
        stroke(11, 9, 12, 1);
    } else if (id == PickMP3 || id == OpenWave) {
        stroke(7, 15, 7, 5);
        stroke(7, 5, 17, 2);
        stroke(17, 2, 17, 12);
        g.FillEllipse(&brush, 1, 13, 7, 6);
        g.FillEllipse(&brush, 11, 10, 7, 6);
    } else if (id == LanguageBox) {
        g.DrawEllipse(&pen, 1, 1, 18, 18);
        g.DrawEllipse(&pen, 6, 1, 8, 18);
        stroke(1, 10, 19, 10);
    } else if (id == Home) {
        stroke(1, 9, 10, 1);
        stroke(10, 1, 19, 9);
        stroke(4, 7, 4, 18);
        stroke(4, 18, 16, 18);
        stroke(16, 18, 16, 7);
        stroke(8, 18, 8, 12);
        stroke(8, 12, 12, 12);
        stroke(12, 12, 12, 18);
    } else if (id == StudyBack) {
        stroke(8, 2, 2, 8);
        stroke(2, 8, 8, 14);
        stroke(2, 8, 10, 8);
        g.DrawArc(&pen, 2, 8, 16, 16, 270, 90);
        stroke(18, 16, 18, 18);
    } else if (id == Study) {
        for (int i = 1; i <= 10; i += 9)
            g.DrawRectangle(&pen, i, 3, 9, 14);
        stroke(10, 17, 10, 19);
    } else if (id == Talk) {
        stroke(2, 3, 18, 3);
        stroke(18, 3, 18, 15);
        stroke(18, 15, 9, 15);
        stroke(9, 15, 4, 19);
        stroke(4, 19, 4, 15);
        stroke(4, 15, 2, 15);
        stroke(2, 15, 2, 3);
        stroke(6, 9, 14, 9);
    } else if (id == Options) {
        for (int i = 5; i <= 14; i += 9) {
            int k = 19 - i;
            stroke(2, i, k - 3, i);
            stroke(k + 3, i, 18, i);
            g.DrawEllipse(&pen, k - 2, i - 2, 4, 4);
        }
    } else if (id == Example || id == Devices) {
        g.DrawArc(&pen, 2, 2, 16, 16, 180, 180);
        for (int i = 2; i <= 14; i += 12)
            g.DrawRectangle(&pen, i, 10, 4, 7);
    } else if (id == Replay) {
        for (int i = -2; i <= 2; i++) {
            int a = 3 + ((i + 2) * 3) % 7;
            stroke(10 + 4 * i, 10 - a, 10 + 4 * i, 10 + a);
        }
    } else {
        g.DrawEllipse(&pen, 1, 1, 18, 18);
        stroke(5, 10, 9, 14);
        stroke(9, 14, 15, 7);
    }
}

void label(
    HDC dc, int x, int y, int w, int h, const wstring &s, HFONT face, COLORREF color, bool wrap = false) {
    RECT r = {px(x), px(y), px(x + w), px(y + h)};
    auto old = SelectObject(dc, textFont(face, s));
    SetTextColor(dc, color);
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, s.c_str(), -1, &r,
              DT_NOPREFIX | DT_END_ELLIPSIS | (wrap ? DT_WORDBREAK : DT_SINGLELINE | DT_VCENTER));
    SelectObject(dc, old);
}
