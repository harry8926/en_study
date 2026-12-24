// Initialize the main window and create native controls.
// Member definitions included inside App.

void create(HWND h) {
    window = h;
    HDC dc = GetDC(h);
    dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(h, dc);
    smallFont = font(12, 600);
    brand = font(17, 600);
    normal = font(15, 400);
    bold = font(15, 600);
    large = font(23, 600);
    title = font(27, 600);
    setupHanFonts();
    startup.step(35, L"Reading lessons...");
    units = readUnits(Language::English, projectDir() + "materials");
    conversations = readConversations(Language::English, projectDir() + "materials");
    speech.reset(new Speech);
    wchar_t dir[MAX_PATH] = {};
    if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA | CSIDL_FLAG_CREATE, nullptr, 0, dir)))
        throw runtime_error("Cannot locate Local AppData.");
    ini = wstring(dir) + L"\\VoiceNotes";
    if (!CreateDirectoryW(ini.c_str(), NULL) && GetLastError() != ERROR_ALREADY_EXISTS)
        throw runtime_error("Cannot create preferences folder.");
    loadIncidents(ini);
    ini += L"\\English.ini";
    auto button = [&](int id, const wchar_t *text) { add(id, L"BUTTON", text, BS_OWNERDRAW); };
    compact = compactChoice = pref(L"CompactSidebar", 0) != 0;
    left = compact ? 96 : 278;
    button(SidebarToggle, compact ? L"Expand sidebar" : L"Collapse sidebar");
    startup.step(48, L"Checking license...");
    checkLicense();
    startup.step(62, L"Creating controls...");
    button(PickEnglish, L"English");
    button(PickRussian, L"Russian");
    button(PickChinese, L"Mandarin Chinese");
    button(PickLicense, L"Manage license");
    button(LanguageBox, L"Choose language");
    button(LicensePage, L"License");
    button(CopyId, L"Copy ID");
    button(ModelRequest, L"Export model request");
    button(Activate, L"Open license file");
    button(ContinuePractice, L"Continue practice");
    add(InstallId, L"EDIT", entitlement.id().c_str(), ES_AUTOHSCROLL | ES_READONLY);
    button(RoomDetails, L"Show details");
    button(RoomPrevious, L"Previous");
    button(RoomNext, L"Next");
    add(RoomReport, L"EDIT", L"", ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL);
    button(TestRoom, L"Test room");
    button(RoomAction, L"Sign in");
    button(RoomBack, L"Sign out");
    button(RoomLibrary, L"Study materials");
    button(RoomRefresh, L"Refresh");
    button(RoomPassword, L"Change password");
    button(Devices, L"Check devices");
    add(ServerUrl, L"EDIT", L"", ES_AUTOHSCROLL);
    add(StudentName, L"EDIT", L"", ES_AUTOHSCROLL);
    add(StudentPass, L"EDIT", L"", ES_AUTOHSCROLL | ES_PASSWORD);
    SendMessageW(get(ServerUrl), EM_SETLIMITTEXT, 500, 0);
    SendMessageW(get(StudentName), EM_SETLIMITTEXT, 40, 0);
    add(UserName, L"EDIT", L"", ES_AUTOHSCROLL);
    SendMessageW(get(UserName), EM_SETLIMITTEXT, 40, 0);
    SendMessageW(get(StudentPass), EM_SETLIMITTEXT, 128, 0);
    button(Anna, L"Anna");
    button(Ben, L"Ben");
    button(Clara, L"Clara");
    button(Options, L"Settings");
    button(Done, L"Save settings");
    for (int i = 0; i < UnitSlots; ++i)
        button(FirstUnit + i, L"");
    for (int i = 0; i < GradeCount; ++i)
        button(FirstGrade + i, (L"Grade " + num(i + 1)).c_str());
    for (int i = 0; i < UnitSlots; ++i)
        button(FirstCard + i, L"");
    add(SentenceList, L"LISTBOX", L"",
        WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS);
    button(CustomSentence, L"My sentence");
    add(CustomText, L"EDIT", L"", ES_MULTILINE | ES_READONLY | WS_VSCROLL);
    button(CheckMic, L"Check microphone");
    button(CueBack, L"Previous line");
    button(CueNext, L"Next line");
    button(ReviewSwitch, L"Sentences");
    button(PersonScore, L"Score");
    button(ScoreDetails, L"Show details");
    button(Home, L"Home");
    button(StudyBack, L"Back");
    button(Study, L"Study");
    button(Talk, L"Conversation");
    int hiddenLists[] = {UnitBox, Role};
    for (size_t q = 0; q < _countof(hiddenLists); ++q) {
        int id = hiddenLists[q];
        add(id, L"COMBOBOX", L"", CBS_DROPDOWNLIST);
    }
    int selectors[] = {LineBox,    Evaluation, Timer,       WordBox,     ThemeBox,  RoomList,
                       VoiceA,     VoiceB,     VoiceC,      DefaultRole, IpaSource, StudyProgress,
                       StudyDelay, StudyGoal,  AudioSource, ModelA,      ModelB,    ModelC};
    for (size_t q = 0; q < _countof(selectors); ++q) {
        int id = selectors[q];
        add(id, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | CBS_HASSTRINGS | CBS_OWNERDRAWFIXED);
        auto combo = get(id);
        COMBOBOXINFO popup = {sizeof(popup)};
        if (GetComboBoxInfo(combo, &popup) && popup.hwndList)
            attachScrollBar(popup.hwndList);
        SendMessageW(combo, CB_SETITEMHEIGHT, 0, px(34));
        SendMessageW(combo, CB_SETITEMHEIGHT, WPARAM(-1), px(36));
        if (!SetWindowSubclass(combo, controlProc, 1, reinterpret_cast<DWORD_PTR>(this)))
            throw runtime_error("Unable to theme selection control.");
    }
    SendMessageW(get(LineBox), CB_SETDROPPEDWIDTH, px(510), 0);
    SendMessageW(get(WordBox), CB_SETDROPPEDWIDTH, px(210), 0);
    for (size_t k = 0; k < _countof(themes); ++k)
        item(ThemeBox, themes[k].name);

    for (int i = 0; i < 3; ++i) {
        item(DefaultRole, wide(names[i]));
        item(ModelA + i, L"LibriTTS High");
        SendMessageW(get(ModelA + i), CB_SETDROPPEDWIDTH, px(340), 0);
        item(ModelA + i, L"Lessac Medium");
        item(ModelA + i, L"Ryan Medium");
    }
    item(AudioSource, L"Automatic");
    item(AudioSource, L"Voice only");
    item(StudyProgress, L"Manual");
    item(StudyProgress, L"Automatic");
    item(StudyProgress, L"Pass score");
    for (int i = 1; i <= 30; ++i)
        item(StudyDelay, num(i) + L" s");
    for (int i = 1; i <= 10; ++i)
        item(StudyGoal, num(i) + L" / 10");
    item(IpaSource, L"CMUdict + fallback");
    item(IpaSource, L"eSpeak NG");
    // Populate only the selected language after leaving the picker.
    int numericInputs[] = {Seconds, Speed, Volume};
    for (size_t q = 0; q < _countof(numericInputs); ++q) {
        int id = numericInputs[q];
        add(id, L"EDIT", L"", ES_NUMBER | ES_CENTER | ES_AUTOHSCROLL);
        SendMessageW(get(id), EM_SETLIMITTEXT, 4, 0);
    }
    add(HideBots, L"BUTTON", L"Listen only \u00b7 hide bot script", BS_AUTOCHECKBOX);
    add(HideMine, L"BUTTON", L"Hide my script", BS_AUTOCHECKBOX);
    add(HideStudy, L"BUTTON", L"Hide list pronunciation", BS_AUTOCHECKBOX);
    add(UseMyVoices, L"BUTTON", L"Use my voices", BS_AUTOCHECKBOX);
    add(BotFirst, L"BUTTON", L"Show bot script first", BS_AUTOCHECKBOX);
    add(MineFirst, L"BUTTON", L"Show my script first", BS_AUTOCHECKBOX);
    add(EnablePrepare, L"BUTTON", L"Preparing", BS_AUTOCHECKBOX);
    add(GenerateAhead, L"BUTTON", L"Generate audio ahead", BS_AUTOCHECKBOX);
    button(Prepare, L"Prepare");
    add(FullScreen, L"BUTTON", L"Full screen", BS_AUTOCHECKBOX);
    int toggles[] = {HideBots, HideMine,  HideStudy,     UseMyVoices,
                     BotFirst, MineFirst, EnablePrepare, FullScreen, GenerateAhead};
    for (size_t q = 0; q < _countof(toggles); ++q) {
        int id = toggles[q];
        if (!SetWindowSubclass(get(id), controlProc, 1, reinterpret_cast<DWORD_PTR>(this)))
            throw runtime_error("Unable to theme checkbox.");
    }
    button(Prev, L"Previous sentence");
    button(Next, L"Next sentence");
    button(Example, L"Hear example");
    button(Replay, L"My voice");
    button(WordPlay, L"Play word");
    button(PickMP3, L"Reference MP3...");
    button(OpenWave, L"Open WAV\u2026");
    button(MainAction, L"Record");
    button(Pause, L"Pause");
    button(Skip, L"Skip turn");
    button(End, L"End");
    for (int id = ReviewChat; id <= ReviewScores; ++id) {
        add(id, L"STATIC", L"", SS_NOTIFY | WS_VSCROLL);
        if (!SetWindowSubclass(get(id), reviewProc, 1, reinterpret_cast<DWORD_PTR>(this)))
            throw runtime_error("Unable to create conversation review.");
    }
    for (int id = PageScroll; id <= UnitScroll; ++id) {
        add(id, L"STATIC", L"", SS_NOTIFY | WS_VSCROLL);
        SetWindowLongPtrW(get(id), GWL_STYLE, GetWindowLongPtrW(get(id), GWL_STYLE) & ~LONG_PTR(WS_TABSTOP));
        if (!SetWindowSubclass(get(id), pageScrollProc, 1, reinterpret_cast<DWORD_PTR>(this)))
            throw runtime_error("Unable to create page scrolling.");
    }
    add(Results, L"RICHEDIT50W", L"",
        ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL | ES_NOHIDESEL);
    SendMessageW(get(ThemeBox), CB_SETCURSEL, bounded(pref(L"Theme", 0), 0, int(_countof(themes)) - 1), 0);
    SendMessageW(get(Results), EM_EXLIMITTEXT, 0, 1000000);
    int i = 0;
    for (size_t k = 0; k < units.size(); ++k)
        item(UnitBox, num(++i) + L"   " + wide(units[k].title));
    const wchar_t *roles[] = {L"A   \u00b7   Anna", L"B   \u00b7   Ben", L"C   \u00b7   Clara"};
    for (size_t q = 0; q < _countof(roles); ++q) {
        const wchar_t *s = roles[q];
        item(Role, s);
    }
    const wchar_t *evaluations[] = {L"Word match", L"Basic pronunciation", L"Advanced pronunciation"};
    for (size_t q = 0; q < _countof(evaluations); ++q) {
        const wchar_t *s = evaluations[q];
        item(Evaluation, s);
    }
    const wchar_t *timers[] = {L"Auto", L"Fixed", L"No limit"};
    for (size_t q = 0; q < _countof(timers); ++q) {
        const wchar_t *s = timers[q];
        item(Timer, s);
    }
    startup.step(85, L"Applying preferences...");
    const int scrolling[] = {RoomReport, SentenceList, CustomText, ReviewChat, ReviewScores, Results, PageScroll, UnitScroll};
    for (size_t i = 0; i < _countof(scrolling); ++i)
        attachScrollBar(get(scrolling[i]));
    loadDesigns();
    settings(false);
    applyTheme();
    populateLines();
    reset();
    SetTimer(window, 1, 50, nullptr);
}
