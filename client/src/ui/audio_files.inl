// WAV import and MP3 references.
// Member definitions included inside App.

void importWave(const wstring &path) {
    try {
        auto audio = loadWave(path, studySeconds());
        silent = false;
        review = false;
        clearText();
        take.clear();
        last = Report();
        SendMessageW(get(WordBox), CB_RESETCONTENT, 0, 0);
        begin(Task::Record, std::move(audio));
    } catch (const exception &e) {
        status = wide(e.what());
        sync();
    }
}

wstring importedPath(int index) const {
    return ini.substr(0, ini.find_last_of(L"\\")) + L"\\Reference-" +
           (english()                         ? L"en"
            : language() == Language::Russian ? L"ru"
                                              : L"zh") +
           L"-" + num(selected(UnitBox) + 1) + L"-" + num(index + 1) + L".mp3";
}

void useImported(Line &entry, int index) const {
    // Imported recordings belong to the Study units, which only the last Conversation grade shares.
    if (entry.reference.empty() || &stories() != &units)
        return;
    wstring file = importedPath(index);
    if (GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES)
        entry.reference = classroom::utf8(file);
}

void pickReference() {
    if (!study || catalog || customStudy() || allLines() || editing || running)
        return;
    wstring dest = importedPath(turn);
    if (GetFileAttributesW(dest.c_str()) != INVALID_FILE_ATTRIBUTES) {
        int answer = MessageBoxW(window,
                                 L"Replace this sentence's MP3?\nYes: choose a new recording.\nNo: remove "
                                 L"the imported copy.\nCancel: keep the current recording.",
                                 L"Reference audio", MB_YESNOCANCEL | MB_DEFBUTTON3 | MB_ICONQUESTION);
        if (answer == IDCANCEL)
            return;
        if (answer == IDNO) {
            status = DeleteFileW(dest.c_str()) ? L"Imported reference removed."
                                               : L"Cannot remove the imported reference.";
            sync();
            return;
        }
    }
    wchar_t path[32768] = {};
    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof dialog;
    dialog.hwndOwner = window;
    dialog.lpstrTitle = L"Choose the reference for this sentence";
    dialog.lpstrFilter = L"MP3 recording (*.mp3)\0*.mp3\0";
    dialog.lpstrFile = path;
    dialog.nMaxFile = _countof(path);
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_DONTADDTORECENT;
    if (!GetOpenFileNameW(&dialog))
        return;
    try {
        if (recordedExample(classroom::utf8(path), Reference::Auto).empty())
            throw runtime_error("Cannot open the selected MP3.");
        if (!CopyFileW(path, dest.c_str(), FALSE))
            throw runtime_error("Unable to copy the reference MP3.");
        status = selected(AudioSource) == Reference::Piper ? L"MP3 saved. Select Automatic under Settings."
                                                           : L"MP3 saved. Click Hear example to listen.";
    } catch (const exception &e) {
        status = wide(e.what());
    }
    sync();
}
