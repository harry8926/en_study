// Background picture of the theme, behind the cards and buttons of each page.
// Member definitions included inside App.

// A picture in memory that can be copied quickly.
struct MemoryPicture {
    HDC dc;
    HBITMAP bitmap;
    HGDIOBJ old;
    int width, height;

    MemoryPicture() : dc(NULL), bitmap(NULL), old(NULL), width(0), height(0) {}

    ~MemoryPicture() { clear(); }

    // Takes over the bitmap.
    void set(HBITMAP picture, int w, int h) {
        clear();
        if (!picture)
            return;
        dc = CreateCompatibleDC(NULL);
        bitmap = picture;
        old = SelectObject(dc, bitmap);
        width = w;
        height = h;
    }

    void clear() {
        if (bitmap) {
            SelectObject(dc, old);
            DeleteObject(bitmap);
            DeleteDC(dc);
        }
        dc = NULL;
        bitmap = NULL;
        width = height = 0;
    }

private:
    MemoryPicture(const MemoryPicture &);
    MemoryPicture &operator=(const MemoryPicture &);
};

MemoryPicture themePicture; // the PNG file of the theme in its own size
MemoryPicture background;   // the same picture in the size of the page
int shownPicture;           // the theme of both, 0 at the start

static bool showsBackground(int id) {
    // Text boxes and lists have their own color. The sidebar has no picture.
    return !sidebarControl(id) && id != Results && id != SentenceList && id != RoomReport && id != PageScroll;
}

void updateBackground() {
    RECT client;
    GetClientRect(window, &client);
    const int w = max(1, int(client.right)), h = max(max(1, int(client.bottom)), px(height));
    if (background.bitmap && shownPicture == picture && background.width == w && background.height == h)
        return;
    if (shownPicture != picture) {
        PngImage file(picture);
        HBITMAP bitmap = NULL;
        if (file.bitmap && file.bitmap->GetHBITMAP(rgb(paper), &bitmap) == Gdiplus::Ok)
            themePicture.set(bitmap, file.bitmap->GetWidth(), file.bitmap->GetHeight());
        else
            themePicture.clear();
        shownPicture = picture;
    }
    HDC screen = GetDC(window);
    background.set(CreateCompatibleBitmap(screen, w, h), w, h);
    ReleaseDC(window, screen);
    if (!background.bitmap)
        return;
    fill(background.dc, bounds(0, 0, w, h), paper);
    if (themePicture.bitmap) {
        // Cover the page without changing the shape of the picture. Its lower right corner stays visible.
        const double scale = max(double(w) / themePicture.width, double(h) / themePicture.height);
        const int partWidth = min(themePicture.width, rounded(w / scale));
        const int partHeight = min(themePicture.height, rounded(h / scale));
        SetStretchBltMode(background.dc, HALFTONE);
        SetBrushOrgEx(background.dc, 0, 0, NULL);
        StretchBlt(background.dc, 0, 0, w, h, themePicture.dc, themePicture.width - partWidth,
                   themePicture.height - partHeight, partWidth, partHeight, SRCCOPY);
    }
    // The corners of these controls show a part of the picture.
    for (map<int, HWND>::const_iterator it = controls.begin(); it != controls.end(); ++it)
        if (showsBackground(it->first))
            InvalidateRect(it->second, NULL, FALSE);
    InvalidateRect(window, NULL, FALSE);
}

// Paint the part of the picture behind a control, or the whole page without one.
void paintBackground(HDC dc, const RECT &area, HWND control = NULL) {
    POINT from = {area.left, area.top};
    if (control) {
        MapWindowPoints(control, window, &from, 1);
        from.y += px(pageTop); // the picture scrolls with the page
    }
    if (!background.bitmap || !BitBlt(dc, area.left, area.top, area.right - area.left, area.bottom - area.top,
                                      background.dc, from.x, from.y, SRCCOPY))
        fill(dc, area, paper);
}
