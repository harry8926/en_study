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
           (grade == GRADE_WITH_OLD_NAMES ? wstring() : L"-grade" + num(grade)) + L"-" + num(selected(UnitBox) + 1) + L"-" + num(index + 1) + L".mp3";
}

void useImported(Line &entry, int index) const {
    if (entry.reference.empty() || !grade)
        return;
    // Recordings are imported in Study. Conversation uses them where it has the same sentence.
    if (!study) {
        size_t unitIndex = size_t(max(0, selected(UnitBox)));
        if (size_t(grade) > lessons.study.size() || unitIndex >= lessons.study[grade - 1].units.size())
            return;
        const vector<Line> &lines = lessons.study[grade - 1].units[unitIndex].lines;
        if (size_t(index) >= lines.size() || lines[index].text != entry.text)
            return;
    }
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
                                 uiText(IDS_REPLACE_MP3_QUESTION),
                                 uiText(IDS_REFERENCE_AUDIO), MB_YESNOCANCEL | MB_DEFBUTTON3 | MB_ICONQUESTION);
        if (answer == IDCANCEL)
            return;
        if (answer == IDNO) {
            status = DeleteFileW(dest.c_str()) ? uiText(IDS_IMPORTED_REFERENCE_REMOVED)
                                               : uiText(IDS_CANNOT_REMOVE_REFERENCE);
            sync();
            return;
        }
    }
    wchar_t path[FILE_PATH_MAX_LETTERS] = {};
    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof dialog;
    dialog.hwndOwner = window;
    dialog.lpstrTitle = uiText(IDS_CHOOSE_REFERENCE);
    const wstring filter = fileFilter(IDS_FILTER_MP3);
    dialog.lpstrFilter = filter.c_str();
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
        status = selected(AudioSource) == Reference::Piper ? uiText(IDS_MP3_SAVED_SELECT_AUTOMATIC)
                                                           : uiText(IDS_MP3_SAVED_HEAR_EXAMPLE);
    } catch (const exception &e) {
        status = wide(e.what());
    }
    sync();
}
