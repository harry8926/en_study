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

// The SVG file of a button. Add new icons to res/icons, resource.h and EnglishPractice.rc.
int iconFile(int id) const {
    switch (id) {
    case SidebarToggle: return compact ? IDR_ICON_SIDEBAR_CLOSED : IDR_ICON_SIDEBAR_OPEN;
    case Prev: return IDR_ICON_PREVIOUS;
    case Next: return IDR_ICON_NEXT;
    case StudyBack: return IDR_ICON_BACK;
    case Home: return IDR_ICON_HOME;
    case Study: return IDR_ICON_STUDY;
    case Talk: return IDR_ICON_CONVERSATION;
    case TestRoom: return IDR_ICON_TEST_ROOM;
    case Options: return IDR_ICON_SETTINGS;
    case WordPlay: return IDR_ICON_PLAY;
    case Skip: return IDR_ICON_SKIP;
    case Pause: return IDR_ICON_PAUSE;
    case End: return IDR_ICON_STOP;
    case CheckMic: return IDR_ICON_MICROPHONE;
    case Example: case Devices: return IDR_ICON_HEADPHONES;
    case Replay: return IDR_ICON_SOUND;
    case PickMP3: case OpenWave: return IDR_ICON_MUSIC;
    case SendIcon: return IDR_ICON_SEND;
    case SaveIcon: return IDR_ICON_SAVE;
    case LockIcon: return IDR_ICON_LOCK;
    case RoomRefresh: return IDR_ICON_REFRESH;
    case CopyId: return IDR_ICON_COPY;
    case CustomSentence: return IDR_ICON_PENCIL;
    case ListIcon: return IDR_ICON_LIST;
    case PersonScore: return IDR_ICON_SCORE;
    case Prepare: return IDR_ICON_PREPARE;
    case LanguageBox: return IDR_ICON_LANGUAGE;
    default: return IDR_ICON_CHECK;
    }
}

map<int, shared_ptr<SvgImage> > icons; // read on first use

void glyph(HDC dc, int x, int y, int id, COLORREF color) {
    const int file = iconFile(id);
    if (!icons[file])
        icons[file].reset(new SvgImage(file));
    Gdiplus::Graphics g(dc);
    g.ScaleTransform(UI_SCALE, UI_SCALE);
    icons[file]->draw(g, float(x), float(y), float(UI_ICON_SIZE), rgb(color), rgb(primaryFill));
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
