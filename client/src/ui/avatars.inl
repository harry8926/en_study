// Speaker portraits and the shared voice grid.
// Member definitions included inside App.

struct VoiceGrid {
    IStream *stream;
    Gdiplus::Bitmap *bitmap;

    VoiceGrid() : stream(NULL), bitmap(NULL) {
        HMODULE module = GetModuleHandleW(NULL);
        HRSRC res = FindResourceW(module, MAKEINTRESOURCEW(IDR_SPEAKERS), RT_RCDATA);
        if (!res)
            return;
        HGLOBAL data = LoadResource(module, res);
        DWORD bytes = SizeofResource(module, res);
        if (!data || !bytes || FAILED(CreateStreamOnHGlobal(NULL, TRUE, &stream)))
            return;
        LARGE_INTEGER zero = {};
        ULONG count = 0;
        if (FAILED(stream->Write(LockResource(data), bytes, &count)) || count != bytes ||
            FAILED(stream->Seek(zero, STREAM_SEEK_SET, NULL)))
            return;
        bitmap = Gdiplus::Bitmap::FromStream(stream);
    }

    ~VoiceGrid() {
        delete bitmap;
        if (stream)
            stream->Release();
    }
} voiceGrid;

void drawVoice(HDC dc, int id, int x, int y, int size) {
    if (id == EnglishVoice::Lessac || id == EnglishVoice::Ryan) {
        drawSpeaker(dc, id == EnglishVoice::Lessac ? 0 : 1, x, y, size);
        return;
    }
    if (id < 0 || id >= ENGLISH_VOICE_COUNT || !voiceGrid.bitmap)
        return;
    Gdiplus::Graphics g(dc);
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBilinear);
    g.DrawImage(voiceGrid.bitmap, Gdiplus::Rect(x, y, size, size),
                id % VOICE_PICTURE_COLUMNS * VOICE_PICTURE_SIZE,
                id / VOICE_PICTURE_COLUMNS * VOICE_PICTURE_SIZE, VOICE_PICTURE_SIZE, VOICE_PICTURE_SIZE,
                Gdiplus::UnitPixel);
}

void drawLineSpeaker(HDC dc, const Line &entry, int x, int y, int size) {
    if (english())
        drawVoice(dc, speakerId(entry), x, y, size);
    else
        drawSpeaker(dc, roleOf(entry), x, y, size);
}

int classroomVoice(int role) const {
    return EnglishVoice::choice(selected(ModelA + role), max(0, selected(VoiceA + role)));
}

// Shared resource icons live for the lifetime of the executable.
void drawSpeaker(HDC dc, int role, int x, int y, int size) {
    static const int ids[] = {IDI_ANNA, IDI_BEN, IDI_CLARA};
    if (role < 0 || role >= SPEAKER_COUNT)
        return;
    static HICON portraits[SPEAKER_COUNT] = {NULL, NULL, NULL};
    if (!portraits[role])
        portraits[role] = static_cast<HICON>(
            LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(ids[role]), IMAGE_ICON,
                       SPEAKER_PICTURE_SIZE, SPEAKER_PICTURE_SIZE, LR_SHARED));
    if (portraits[role])
        DrawIconEx(dc, x, y, portraits[role], size, size, 0, NULL, DI_NORMAL);
}
