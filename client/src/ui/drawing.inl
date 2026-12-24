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

// A closed outline with four round corners.
static void addRoundedBox(
    Gdiplus::GraphicsPath &path, float x, float y, float w, float h, float radius) {
    const float d = radius * 2, right = x + w - d, bottom = y + h - d;
    path.AddArc(x, y, d, d, ANGLE_LEFT, ANGLE_QUARTER_TURN);
    path.AddArc(right, y, d, d, ANGLE_TOP, ANGLE_QUARTER_TURN);
    path.AddArc(right, bottom, d, d, ANGLE_RIGHT, ANGLE_QUARTER_TURN);
    path.AddArc(x, bottom, d, d, ANGLE_BOTTOM, ANGLE_QUARTER_TURN);
    path.CloseFigure();
}

void box(HDC dc, int x, int y, int w, int h, int radius, COLORREF color, bool hero = false) {
    using namespace Gdiplus;
    Graphics g(dc);
    g.ScaleTransform(UI_SCALE, UI_SCALE);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    GraphicsPath path;
    addRoundedBox(path, float(x), float(y), float(w), float(h), float(radius));
    if (hero) {
        LinearGradientBrush brush(Point(x, y), Point(x + w, y + h), rgb(color), rgb(gradient));
        g.FillPath(&brush, &path);
        g.SetClip(&path);
        SolidBrush glow(Color(UI_CARD_GLOW_COLOR));
        g.FillEllipse(&glow, x + w - UI_TOP_GLOW_RIGHT, y - UI_TOP_GLOW_ABOVE, UI_TOP_GLOW_SIZE, UI_TOP_GLOW_SIZE);
        g.FillEllipse(&glow, x + w - UI_BOTTOM_GLOW_RIGHT, y + UI_BOTTOM_GLOW_TOP, UI_BOTTOM_GLOW_SIZE,
                      UI_BOTTOM_GLOW_SIZE);
    } else {
        SolidBrush brush(rgb(color));
        g.FillPath(&brush, &path);
    }
}

static const int SendIcon = -1, LockIcon = -2, SaveIcon = -3, ListIcon = -4;

int actionIcon(int id, const wchar_t *caption) const {
    if (id == MainAction) {
        if (!wcscmp(caption, uiText(IDS_SUBMIT_REPLY))) return SendIcon;
        if (!wcscmp(caption, uiText(IDS_STOP))) return End;
        if (job != Task::None) return 0;
        return study ? CheckMic : WordPlay;
    }
    if (id == RoomAction) {
        if (!wcscmp(caption, uiText(IDS_RECORD_ANSWER))) return CheckMic;
        if (!wcscmp(caption, uiText(IDS_SUBMIT_RECORDING)) || !wcscmp(caption, uiText(IDS_END_EVALUATE_AND_SUBMIT)))
            return SendIcon;
        if (!wcscmp(caption, uiText(IDS_HEAR_EXAMPLE))) return Example;
        if (!wcscmp(caption, uiText(IDS_START_TEST))) return WordPlay;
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
    Pen pen(line, ICON_PANEL_LINE_WIDTH);
    pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    pen.SetLineJoin(LineJoinRound);
    if (!closed) {
        // Only the left corners are round.
        const float left = ICON_PANEL_FILL_LEFT, top = ICON_PANEL_FILL_TOP, right = ICON_PANEL_FILL_RIGHT,
                    bottom = ICON_PANEL_FILL_BOTTOM, radius = ICON_PANEL_FILL_RADIUS, d = radius * 2;
        GraphicsPath panel;
        panel.AddArc(left, top, d, d, ANGLE_LEFT, ANGLE_QUARTER_TURN);
        panel.AddLine(left + radius, top, right, top);
        panel.AddLine(right, bottom, left + radius, bottom);
        panel.AddArc(left, bottom - d, d, d, ANGLE_BOTTOM, ANGLE_QUARTER_TURN);
        panel.CloseFigure();
        LinearGradientBrush shade(PointF(ICON_PANEL_SHADE_FROM), PointF(ICON_PANEL_SHADE_TO), line, fill);
        g.FillPath(&shade, &panel);
    }
    GraphicsPath frame;
    addRoundedBox(frame, ICON_PANEL_FRAME);
    g.DrawPath(&pen, &frame);
    if (closed)
        g.DrawLine(&pen, ICON_PANEL_CLOSED_LINE);
    const PointF closeArrow[] = {ICON_PANEL_CLOSE_ARROW}, openArrow[] = {ICON_PANEL_OPEN_ARROW};
    g.DrawLines(&pen, closed ? openArrow : closeArrow, _countof(openArrow));
}

// Draw the shapes of icon_shapes.h with the pen or brush of glyph().
#define FOR_EACH_SHAPE(values, draw, ...)                                                          \
    do {                                                                                           \
        static const int list[][values] = {__VA_ARGS__};                                           \
        for (int i = 0; i < int(_countof(list)); ++i) {                                            \
            const int *s = list[i];                                                                \
            draw;                                                                                  \
        }                                                                                          \
    } while (0)
#define DRAW_LINES(shapes) FOR_EACH_SHAPE(4, g.DrawLine(&pen, s[0], s[1], s[2], s[3]), shapes)
#define DRAW_BOXES(shapes) FOR_EACH_SHAPE(4, g.DrawRectangle(&pen, s[0], s[1], s[2], s[3]), shapes)
#define FILL_BOXES(shapes) FOR_EACH_SHAPE(4, g.FillRectangle(&brush, s[0], s[1], s[2], s[3]), shapes)
#define DRAW_CIRCLES(shapes) FOR_EACH_SHAPE(4, g.DrawEllipse(&pen, s[0], s[1], s[2], s[3]), shapes)
#define FILL_CIRCLES(shapes) FOR_EACH_SHAPE(4, g.FillEllipse(&brush, s[0], s[1], s[2], s[3]), shapes)
#define DRAW_ARCS(shapes)                                                                          \
    FOR_EACH_SHAPE(6, g.DrawArc(&pen, s[0], s[1], s[2], s[3], float(s[4]), float(s[5])), shapes)
#define FILL_SHAPE(corners)                                                                        \
    do {                                                                                           \
        const Point list[] = {corners};                                                            \
        g.FillPolygon(&brush, list, _countof(list));                                               \
    } while (0)

void glyph(HDC dc, int x, int y, int id, COLORREF color) {
    using namespace Gdiplus;
    Graphics g(dc);
    g.ScaleTransform(UI_SCALE, UI_SCALE);
    g.TranslateTransform(float(x), float(y));
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    Pen pen(rgb(color), ICON_LINE_WIDTH);
    pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    SolidBrush brush(rgb(color));
    switch (id) {
    case SidebarToggle:
        panelIcon(g, rgb(color), rgb(primaryFill), compact);
        break;
    case Prev:
        DRAW_LINES(ICON_PREVIOUS_LINES);
        break;
    case Next:
        DRAW_LINES(ICON_NEXT_LINES);
        break;
    case StudyBack:
        DRAW_LINES(ICON_BACK_LINES);
        DRAW_ARCS(ICON_BACK_ARCS);
        break;
    case Home:
        DRAW_LINES(ICON_HOME_LINES);
        break;
    case Study:
        DRAW_BOXES(ICON_BOOK_BOXES);
        DRAW_LINES(ICON_BOOK_LINES);
        break;
    case Talk:
        DRAW_LINES(ICON_TALK_LINES);
        break;
    case TestRoom:
        DRAW_BOXES(ICON_TEST_BOXES);
        DRAW_LINES(ICON_LIST_LINES);
        break;
    case Options:
        DRAW_LINES(ICON_SETTINGS_LINES);
        DRAW_CIRCLES(ICON_SETTINGS_CIRCLES);
        break;
    case WordPlay:
        FILL_SHAPE(ICON_PLAY_POINTS);
        break;
    case Skip:
        FILL_SHAPE(ICON_SKIP_POINTS);
        DRAW_LINES(ICON_SKIP_LINES);
        break;
    case Pause:
        FILL_BOXES(ICON_PAUSE_BOXES);
        break;
    case End:
        FILL_BOXES(ICON_STOP_BOXES);
        break;
    case CheckMic:
        DRAW_ARCS(ICON_MICROPHONE_ARCS);
        DRAW_LINES(ICON_MICROPHONE_LINES);
        break;
    case Example: case Devices:
        DRAW_ARCS(ICON_HEADPHONES_ARCS);
        DRAW_BOXES(ICON_HEADPHONES_BOXES);
        break;
    case Replay:
        DRAW_LINES(ICON_SOUND_LINES);
        break;
    case PickMP3: case OpenWave:
        DRAW_LINES(ICON_MUSIC_LINES);
        FILL_CIRCLES(ICON_MUSIC_CIRCLES);
        break;
    case SendIcon:
        DRAW_LINES(ICON_SEND_LINES);
        break;
    case SaveIcon:
        DRAW_BOXES(ICON_SAVE_BOXES);
        break;
    case LockIcon:
        DRAW_BOXES(ICON_LOCK_BOXES);
        DRAW_ARCS(ICON_LOCK_ARCS);
        DRAW_LINES(ICON_LOCK_LINES);
        break;
    case RoomRefresh:
        DRAW_ARCS(ICON_REFRESH_ARCS);
        DRAW_LINES(ICON_REFRESH_LINES);
        break;
    case CopyId:
        DRAW_BOXES(ICON_COPY_BOXES);
        DRAW_LINES(ICON_COPY_LINES);
        break;
    case CustomSentence:
        DRAW_LINES(ICON_PENCIL_LINES);
        break;
    case ListIcon:
        DRAW_LINES(ICON_LIST_LINES);
        break;
    case PersonScore:
        DRAW_LINES(ICON_SCORE_LINES);
        break;
    case Prepare:
        DRAW_LINES(ICON_PREPARE_LINES);
        break;
    case LanguageBox:
        DRAW_CIRCLES(ICON_GLOBE_CIRCLES);
        DRAW_LINES(ICON_GLOBE_LINES);
        break;
    default:
        DRAW_CIRCLES(ICON_CHECK_CIRCLES);
        DRAW_LINES(ICON_CHECK_LINES);
        break;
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
