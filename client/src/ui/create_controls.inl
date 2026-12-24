// Initialize the main window and create native controls.
// Member definitions included inside App.

void create(HWND h) {
    window = h;
    HDC dc = GetDC(h);
    dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(h, dc);
    smallFont = font(UI_FONT_SMALL_SIZE, UI_FONT_SMALL_WEIGHT);
    brand = font(UI_FONT_HEADING_SIZE, UI_FONT_HEADING_WEIGHT);
    normal = font(UI_FONT_NORMAL_SIZE, UI_FONT_NORMAL_WEIGHT);
    bold = font(UI_FONT_BOLD_SIZE, UI_FONT_BOLD_WEIGHT);
    large = font(UI_FONT_LARGE_SIZE, UI_FONT_LARGE_WEIGHT);
    title = font(UI_FONT_TITLE_SIZE, UI_FONT_TITLE_WEIGHT);
    setupHanFonts();
    startup.step(STARTUP_PERCENT_LESSONS, uiText(IDS_READING_LESSONS));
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
    compact = compactChoice = pref(SETTING_SMALL_SIDEBAR, 0) != 0;
    left = UI_PAGE_LEFT(compact);
    button(SidebarToggle, compact ? uiText(IDS_EXPAND_SIDEBAR) : uiText(IDS_COLLAPSE_SIDEBAR));
    startup.step(STARTUP_PERCENT_LICENSE, uiText(IDS_CHECKING_LICENSE));
    checkLicense();
    startup.step(STARTUP_PERCENT_CONTROLS, uiText(IDS_CREATING_CONTROLS));
    button(PickEnglish, uiText(IDS_ENGLISH));
    button(PickRussian, uiText(IDS_RUSSIAN));
    button(PickChinese, uiText(IDS_MANDARIN_CHINESE));
    button(PickLicense, uiText(IDS_MANAGE_LICENSE));
    button(LanguageBox, uiText(IDS_CHOOSE_LANGUAGE));
    button(LicensePage, uiText(IDS_LICENSE));
    button(CopyId, uiText(IDS_COPY_ID));
    button(ModelRequest, uiText(IDS_EXPORT_MODEL_REQUEST));
    button(Activate, uiText(IDS_OPEN_LICENSE_FILE));
    button(ContinuePractice, uiText(IDS_CONTINUE_PRACTICE));
    add(InstallId, L"EDIT", entitlement.id().c_str(), ES_AUTOHSCROLL | ES_READONLY);
    button(RoomDetails, uiText(IDS_SHOW_DETAILS));
    button(RoomPrevious, uiText(IDS_PREVIOUS));
    button(RoomNext, uiText(IDS_NEXT));
    add(RoomReport, L"EDIT", L"", ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL);
    button(TestRoom, uiText(IDS_TEST_ROOM));
    button(RoomAction, uiText(IDS_SIGN_IN));
    button(RoomBack, uiText(IDS_SIGN_OUT));
    button(RoomLibrary, uiText(IDS_STUDY_MATERIALS));
    button(RoomRefresh, uiText(IDS_REFRESH));
    button(RoomPassword, uiText(IDS_CHANGE_PASSWORD));
    button(Devices, uiText(IDS_CHECK_DEVICES));
    add(ServerUrl, L"EDIT", L"", ES_AUTOHSCROLL);
    add(StudentName, L"EDIT", L"", ES_AUTOHSCROLL);
    add(StudentPass, L"EDIT", L"", ES_AUTOHSCROLL | ES_PASSWORD);
    SendMessageW(get(ServerUrl), EM_SETLIMITTEXT, SERVER_URL_MAX_LETTERS, 0);
    SendMessageW(get(StudentName), EM_SETLIMITTEXT, USERNAME_MAX_LETTERS, 0);
    add(UserName, L"EDIT", L"", ES_AUTOHSCROLL);
    SendMessageW(get(UserName), EM_SETLIMITTEXT, LEARNER_NAME_MAX_LETTERS, 0);
    SendMessageW(get(StudentPass), EM_SETLIMITTEXT, PASSWORD_MAX_LETTERS, 0);
    button(Anna, uiText(IDS_ANNA));
    button(Ben, uiText(IDS_BEN));
    button(Clara, uiText(IDS_CLARA));
    button(Options, uiText(IDS_SETTINGS));
    button(Done, uiText(IDS_SAVE_SETTINGS));
    for (int i = 0; i < UnitSlots; ++i)
        button(FirstUnit + i, L"");
    for (int i = 0; i < GradeCount; ++i)
        button(FirstGrade + i, (uiText(IDS_GRADE_NUMBER) + num(i + 1)).c_str());
    for (int i = 0; i < UnitSlots; ++i)
        button(FirstCard + i, L"");
    add(SentenceList, L"LISTBOX", L"",
        WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS);
    button(CustomSentence, uiText(IDS_MY_SENTENCE));
    add(CustomText, L"EDIT", L"", ES_MULTILINE | ES_READONLY | WS_VSCROLL);
    button(CheckMic, uiText(IDS_CHECK_MICROPHONE));
    button(CueBack, uiText(IDS_PREVIOUS_LINE));
    button(CueNext, uiText(IDS_NEXT_LINE));
    button(ReviewSwitch, uiText(IDS_SENTENCES));
    button(PersonScore, uiText(IDS_SCORE));
    button(ScoreDetails, uiText(IDS_SHOW_DETAILS));
    button(Home, uiText(IDS_HOME));
    button(StudyBack, uiText(IDS_BACK));
    button(Study, uiText(IDS_STUDY));
    button(Talk, uiText(IDS_CONVERSATION));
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
        SendMessageW(combo, CB_SETITEMHEIGHT, 0, px(UI_DROPDOWN_LIST_ROW_HEIGHT));
        SendMessageW(combo, CB_SETITEMHEIGHT, WPARAM(-1), px(UI_DROPDOWN_CLOSED_ROW_HEIGHT));
        if (!SetWindowSubclass(combo, controlProc, HOOK_BEHAVIOR, reinterpret_cast<DWORD_PTR>(this)))
            throw runtime_error("Unable to theme selection control.");
    }
    SendMessageW(get(LineBox), CB_SETDROPPEDWIDTH, px(UI_LINE_LIST_WIDTH), 0);
    SendMessageW(get(WordBox), CB_SETDROPPEDWIDTH, px(UI_WORD_LIST_WIDTH), 0);
    for (size_t k = 0; k < _countof(themes); ++k)
        item(ThemeBox, themes[k].name);

    for (int i = 0; i < SPEAKER_COUNT; ++i) {
        item(DefaultRole, wide(names[i]));
        item(ModelA + i, uiText(IDS_LIBRITTS_HIGH));
        SendMessageW(get(ModelA + i), CB_SETDROPPEDWIDTH, px(UI_VOICE_MODEL_LIST_WIDTH), 0);
        item(ModelA + i, uiText(IDS_LESSAC_MEDIUM));
        item(ModelA + i, uiText(IDS_RYAN_MEDIUM));
    }
    item(AudioSource, uiText(IDS_AUTOMATIC));
    item(AudioSource, uiText(IDS_VOICE_ONLY));
    item(StudyProgress, uiText(IDS_MANUAL));
    item(StudyProgress, uiText(IDS_AUTOMATIC));
    item(StudyProgress, uiText(IDS_PASS_SCORE));
    for (int i = 1; i <= STUDY_DELAY_MAX_SECONDS; ++i)
        item(StudyDelay, num(i) + L" s");
    for (int i = 1; i <= STUDY_GOAL_MAX_POINTS; ++i)
        item(StudyGoal, num(i) + L" / 10");
    item(IpaSource, uiText(IDS_CMUDICT_FALLBACK));
    item(IpaSource, uiText(IDS_ESPEAK_NG));
    // Populate only the selected language after leaving the picker.
    int numericInputs[] = {Seconds, Speed, Volume};
    for (size_t q = 0; q < _countof(numericInputs); ++q) {
        int id = numericInputs[q];
        add(id, L"EDIT", L"", ES_NUMBER | ES_CENTER | ES_AUTOHSCROLL);
        SendMessageW(get(id), EM_SETLIMITTEXT, NUMBER_FIELD_MAX_DIGITS, 0);
    }
    add(HideBots, L"BUTTON", uiText(IDS_LISTEN_ONLY_HIDE_BOT_SCRIPT), BS_AUTOCHECKBOX);
    add(HideMine, L"BUTTON", uiText(IDS_HIDE_MY_SCRIPT), BS_AUTOCHECKBOX);
    add(HideStudy, L"BUTTON", uiText(IDS_HIDE_LIST_PRONUNCIATION), BS_AUTOCHECKBOX);
    add(UseMyVoices, L"BUTTON", uiText(IDS_USE_MY_VOICES), BS_AUTOCHECKBOX);
    add(BotFirst, L"BUTTON", uiText(IDS_SHOW_BOT_SCRIPT_FIRST), BS_AUTOCHECKBOX);
    add(MineFirst, L"BUTTON", uiText(IDS_SHOW_MY_SCRIPT_FIRST), BS_AUTOCHECKBOX);
    add(EnablePrepare, L"BUTTON", uiText(IDS_PREPARING), BS_AUTOCHECKBOX);
    add(GenerateAhead, L"BUTTON", uiText(IDS_GENERATE_AUDIO_AHEAD), BS_AUTOCHECKBOX);
    button(Prepare, uiText(IDS_PREPARE));
    add(FullScreen, L"BUTTON", uiText(IDS_FULL_SCREEN), BS_AUTOCHECKBOX);
    int toggles[] = {HideBots, HideMine,  HideStudy,     UseMyVoices,
                     BotFirst, MineFirst, EnablePrepare, FullScreen, GenerateAhead};
    for (size_t q = 0; q < _countof(toggles); ++q) {
        int id = toggles[q];
        if (!SetWindowSubclass(get(id), controlProc, HOOK_BEHAVIOR, reinterpret_cast<DWORD_PTR>(this)))
            throw runtime_error("Unable to theme checkbox.");
    }
    button(Prev, uiText(IDS_PREVIOUS_SENTENCE));
    button(Next, uiText(IDS_NEXT_SENTENCE));
    button(Example, uiText(IDS_HEAR_EXAMPLE));
    button(Replay, uiText(IDS_MY_VOICE));
    button(WordPlay, uiText(IDS_PLAY_WORD));
    button(PickMP3, uiText(IDS_REFERENCE_MP3));
    button(OpenWave, uiText(IDS_OPEN_WAV));
    button(MainAction, uiText(IDS_RECORD));
    button(Pause, uiText(IDS_PAUSE));
    button(Skip, uiText(IDS_SKIP_TURN));
    button(End, uiText(IDS_END));
    for (int id = ReviewChat; id <= ReviewScores; ++id) {
        add(id, L"STATIC", L"", SS_NOTIFY | WS_VSCROLL);
        if (!SetWindowSubclass(get(id), reviewProc, HOOK_BEHAVIOR, reinterpret_cast<DWORD_PTR>(this)))
            throw runtime_error("Unable to create conversation review.");
    }
    for (int id = PageScroll; id <= UnitScroll; ++id) {
        add(id, L"STATIC", L"", SS_NOTIFY | WS_VSCROLL);
        SetWindowLongPtrW(get(id), GWL_STYLE, GetWindowLongPtrW(get(id), GWL_STYLE) & ~LONG_PTR(WS_TABSTOP));
        if (!SetWindowSubclass(get(id), pageScrollProc, HOOK_BEHAVIOR, reinterpret_cast<DWORD_PTR>(this)))
            throw runtime_error("Unable to create page scrolling.");
    }
    add(Results, L"RICHEDIT50W", L"",
        ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL | ES_NOHIDESEL);
    SendMessageW(get(ThemeBox), CB_SETCURSEL, bounded(pref(SETTING_THEME, 0), 0, int(_countof(themes)) - 1), 0);
    SendMessageW(get(Results), EM_EXLIMITTEXT, 0, RESULT_TEXT_MAX_LETTERS);
    int i = 0;
    for (size_t k = 0; k < units.size(); ++k)
        item(UnitBox, num(++i) + L"   " + wide(units[k].title));
    const wchar_t *roles[] = {uiText(IDS_ROLE_ANNA), uiText(IDS_ROLE_BEN), uiText(IDS_ROLE_CLARA)};
    for (size_t q = 0; q < _countof(roles); ++q) {
        const wchar_t *s = roles[q];
        item(Role, s);
    }
    const wchar_t *evaluations[] = {uiText(IDS_WORD_MATCH), uiText(IDS_BASIC_PRONUNCIATION),
                                    uiText(IDS_ADVANCED_PRONUNCIATION)};
    for (size_t q = 0; q < _countof(evaluations); ++q) {
        const wchar_t *s = evaluations[q];
        item(Evaluation, s);
    }
    const wchar_t *timers[] = {uiText(IDS_AUTO), uiText(IDS_FIXED), uiText(IDS_NO_LIMIT)};
    for (size_t q = 0; q < _countof(timers); ++q) {
        const wchar_t *s = timers[q];
        item(Timer, s);
    }
    startup.step(STARTUP_PERCENT_PREFERENCES, uiText(IDS_APPLYING_PREFERENCES));
    const int scrolling[] = {RoomReport, SentenceList, CustomText, ReviewChat, ReviewScores, Results, PageScroll, UnitScroll};
    for (size_t i = 0; i < _countof(scrolling); ++i)
        attachScrollBar(get(scrolling[i]));
    loadDesigns();
    settings(false);
    createTooltip();
    applyTheme();
    populateLines();
    reset();
    SetTimer(window, 1, SCREEN_TIMER_MS, nullptr);
}
