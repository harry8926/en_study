// Language selection, authorization and lesson pack checks.
// Member definitions included inside App.

void openPicker() {
    editing = false;
    room.visible = false;
    onLicense = false;
    picking = true;
    sync();
    int preferred = bounded(pref(L"Language", 0), 0, 2);
    if (!entitlement.permits(preferred))
        for (int i = 0; i < 3; i++)
            if (entitlement.permits(i)) {
                preferred = i;
                break;
            }
    SetFocus(get(PickEnglish + preferred));
}

bool refreshLicense() {
    nextCheck = GetTickCount64() + 60000;
    try {
        entitlement.refresh();
        licenseError.clear();
        if (controls.count(InstallId))
            caption(InstallId, entitlement.id().c_str());
        return true;
    } catch (const exception &e) {
        licenseError = wide(e.what());
        return false;
    }
}

void chooseLanguage(int index) {
    if (index < 0 || index > 2)
        return;
    const wstring name = licensing::languageNames(BYTE(1 << index));
    pickerMessage.clear();
    if (!refreshLicense() || !entitlement.permits(index)) {
        licenseMessage = !licenseError.empty() ? licenseError
                         : entitlement.allowed()
                             ? name + L" is not included. Open a license that includes " + name + L"."
                             : L"Activate a license that includes " + name + L" to continue.";
        onLicense = true;
        sync();
        SetFocus(get(Activate));
        return;
    }
    try {
        Language::Value target = Language::Value(index);
        if (target == Language::English && entitlement.protectedModels()) {
            try {
                licensing::KeyBundle keys;
                entitlement.modelKeys(keys);
            } catch (const exception &e) {
                licenseMessage = wide(e.what());
                onLicense = true;
                sync();
                SetFocus(get(ModelRequest));
                return;
            }
        }
        vector<Unit> next = readUnits(target, projectDir() + "materials");
        if (next.size() != (target == Language::English ? 5u : 6u))
            throw runtime_error("Incomplete lesson pack.");
        vector<vector<Unit> > nextConversations = readConversations(target, projectDir() + "materials");
        checkPack(target);
        units.swap(next);
        conversations.swap(nextConversations);
        if (currentLanguage != target)
            personalUnit.lines.clear();
        currentLanguage = target;
        loadVoices();
        SendMessageW(get(IpaSource), CB_RESETCONTENT, 0, 0);
        item(IpaSource, english()                     ? L"CMUdict + fallback"
                        : target == Language::Russian ? L"Stress + IPA"
                                                      : L"Pinyin + fallback");
        item(IpaSource, L"eSpeak NG IPA");
        SendMessageW(get(IpaSource), CB_SETCURSEL, bounded(pref(guideKey(), 0), 0, 1), 0);
    } catch (const exception &e) {
        pickerMessage = name + L" could not open. " + wide(e.what());
        sync();
        return;
    }
    int previous = selected(UnitBox);
    SendMessageW(get(UnitBox), CB_RESETCONTENT, 0, 0);
    for (size_t i = 0; i < units.size(); ++i) {
        item(UnitBox, num(int(i) + 1) + L"   " + wide(units[i].title));
    }
    SendMessageW(get(UnitBox), CB_SETCURSEL, previous >= 0 && previous < int(units.size()) ? previous : 0, 0);
    caption(LanguageBox, name.c_str());
    save(L"Language", index);
    picking = false;
    onLicense = false;
    study = true;
    catalog = pendingWave.empty();
    grade = catalog ? 0 : GradeCount;
    populateLines();
    reset();
    SetFocus(get(catalog ? FirstGrade : MainAction));
    if (!pendingWave.empty()) {
        wstring path;
        path.swap(pendingWave);
        importWave(path);
    }
}

void checkPack(Language::Value lang) const {
    const char *en[] = {"voice/en_US-libritts-high.onnx",
                        "voice/tokens.txt",
                        "study/hubert.onnx",
                        "whisper/tiny.en-encoder.int8.onnx",
                        "whisper/tiny.en-decoder.int8.onnx",
                        "whisper/tiny.en-tokens.txt",
                        NULL};
    const char *ru[] = {"ru_RU-irina-medium.onnx",
                        "tokens.txt",
                        "asr/encoder.int8.onnx",
                        "asr/decoder.onnx",
                        "asr/joiner.int8.onnx",
                        "asr/tokens.txt",
                        NULL};
    const char *zh[] = {"zh_CN-huayan-medium.onnx", "tokens.txt", "asr/model.int8.onnx", "asr/tokens.txt",
                        NULL};
    const char **files = lang == Language::English ? en : lang == Language::Russian ? ru : zh;
    for (int i = 0; files[i]; i++) {
        string path = languageDir(lang) + files[i];
        if (lang == Language::English && entitlement.protectedModels() &&
            path.substr(path.size() - 5) == ".onnx")
            path += ".enc";
        WIN32_FILE_ATTRIBUTE_DATA data;
        if (!GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &data) ||
            (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || (!data.nFileSizeHigh && !data.nFileSizeLow))
            throw runtime_error("Missing or empty file: " + path);
    }
}
