// Load hidden Resource Editor templates once. Each design unit is two logical
// pixels. Runtime anchors allow the same controls to follow a resized window.
struct DesignBox {
    int x, y, width, height;
};
map<int, DesignBox> designs;

static INT_PTR CALLBACK designProc(HWND, UINT, WPARAM, LPARAM) { return FALSE; }

void readDesign(HWND dialog, int resource, int id, int dropHeight = 0) {
    HWND child = GetDlgItem(dialog, resource);
    if (!child)
        throw runtime_error("A layout control is missing. Check the IDC_LAYOUT IDs in EnglishPractice.rc.");
    RECT rect, scale = {0, 0, DIALOG_MEASURE_WIDTH, DIALOG_MEASURE_HEIGHT};
    GetWindowRect(child, &rect);
    MapWindowPoints(NULL, dialog, reinterpret_cast<POINT *>(&rect), 2);
    MapDialogRect(dialog, &scale);
    DesignBox box = {MulDiv(rect.left, DIALOG_UNIT_SIZE * DIALOG_MEASURE_WIDTH, scale.right),
                     MulDiv(rect.top, DIALOG_UNIT_SIZE * DIALOG_MEASURE_HEIGHT, scale.bottom),
                     MulDiv(rect.right - rect.left, DIALOG_UNIT_SIZE * DIALOG_MEASURE_WIDTH, scale.right),
                     dropHeight ? dropHeight : MulDiv(rect.bottom - rect.top,
                                                      DIALOG_UNIT_SIZE * DIALOG_MEASURE_HEIGHT, scale.bottom)};
    designs[id] = box;
    // Keep dynamic labels (language, license and session state) under application control.
    if (!dropHeight && id != SidebarToggle && id != LanguageBox &&
        (id < PickEnglish || id > PickChinese)) {
        wchar_t text[CAPTION_BUFFER_LETTERS] = {};
        if (GetWindowTextW(child, text, _countof(text)))
            caption(id, text);
    }
}

void placeDesigned(int id, int x = 0, int y = 0, int stretch = 0) {
    if (!designs.count(id)) return; // Windows can resize during control creation.
    const DesignBox &box = designs.at(id);
    place(id, x + box.x, y + box.y, max(1, box.width + stretch), box.height);
}

void loadDesigns() {
    HWND dialog;
    dialog = CreateDialogParamW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDD_LAYOUT_SIDEBAR), window, designProc, 0);
    if (!dialog) throw runtime_error("Cannot load SIDEBAR layout.");
    readDesign(dialog, IDC_LAYOUT_SIDEBARTOGGLE, SidebarToggle);
    readDesign(dialog, IDC_LAYOUT_HOME, Home);
    readDesign(dialog, IDC_LAYOUT_STUDYBACK, StudyBack);
    readDesign(dialog, IDC_LAYOUT_STUDY, Study);
    readDesign(dialog, IDC_LAYOUT_TALK, Talk);
    readDesign(dialog, IDC_LAYOUT_TESTROOM, TestRoom);
    readDesign(dialog, IDC_LAYOUT_LICENSEPAGE, LicensePage);
    readDesign(dialog, IDC_LAYOUT_OPTIONS, Options);
    readDesign(dialog, IDC_LAYOUT_AUDIOSOURCE, AudioSource, UI_REFERENCE_AUDIO_OPEN_LIST_HEIGHT);
    readDesign(dialog, IDC_LAYOUT_STUDYPROGRESS, StudyProgress, UI_PROGRESSION_OPEN_LIST_HEIGHT);
    readDesign(dialog, IDC_LAYOUT_STUDYDELAY, StudyDelay, UI_STUDY_DELAY_OPEN_LIST_HEIGHT);
    readDesign(dialog, IDC_LAYOUT_STUDYGOAL, StudyGoal, UI_STUDY_GOAL_OPEN_LIST_HEIGHT);
    DestroyWindow(dialog);
    dialog = CreateDialogParamW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDD_LAYOUT_LANGUAGES), window, designProc, 0);
    if (!dialog) throw runtime_error("Cannot load LANGUAGES layout.");
    readDesign(dialog, IDC_LAYOUT_PICKENGLISH, PickEnglish);
    readDesign(dialog, IDC_LAYOUT_PICKRUSSIAN, PickRussian);
    readDesign(dialog, IDC_LAYOUT_PICKCHINESE, PickChinese);
    readDesign(dialog, IDC_LAYOUT_PICKLICENSE, PickLicense);
    DestroyWindow(dialog);
    dialog = CreateDialogParamW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDD_LAYOUT_SETTINGS), window, designProc, 0);
    if (!dialog) throw runtime_error("Cannot load SETTINGS layout.");
    readDesign(dialog, IDC_LAYOUT_FULLSCREEN, FullScreen);
    readDesign(dialog, IDC_LAYOUT_THEMEBOX, ThemeBox, UI_THEME_OPEN_LIST_HEIGHT);
    readDesign(dialog, IDC_LAYOUT_TIMER, Timer, UI_REPLY_TIMER_OPEN_LIST_HEIGHT);
    readDesign(dialog, IDC_LAYOUT_IPASOURCE, IpaSource, UI_PRONUNCIATION_GUIDE_OPEN_LIST_HEIGHT);
    readDesign(dialog, IDC_LAYOUT_GENERATEAHEAD, GenerateAhead);
    readDesign(dialog, IDC_LAYOUT_ENABLEPREPARE, EnablePrepare);
    readDesign(dialog, IDC_LAYOUT_HIDESTUDY, HideStudy);
    readDesign(dialog, IDC_LAYOUT_HIDEBOTS, HideBots);
    readDesign(dialog, IDC_LAYOUT_HIDEMINE, HideMine);
    readDesign(dialog, IDC_LAYOUT_BOTFIRST, BotFirst);
    readDesign(dialog, IDC_LAYOUT_MINEFIRST, MineFirst);
    readDesign(dialog, IDC_LAYOUT_USEMYVOICES, UseMyVoices);
    readDesign(dialog, IDC_LAYOUT_DEFAULTROLE, DefaultRole, UI_DEFAULT_SPEAKER_OPEN_LIST_HEIGHT);
    readDesign(dialog, IDC_LAYOUT_LANGUAGEBOX, LanguageBox);
    readDesign(dialog, IDC_LAYOUT_DEVICES, Devices);
    readDesign(dialog, IDC_LAYOUT_DONE, Done);
    DestroyWindow(dialog);
    dialog = CreateDialogParamW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDD_LAYOUT_STUDY), window, designProc, 0);
    if (!dialog) throw runtime_error("Cannot load STUDY layout.");
    readDesign(dialog, IDC_LAYOUT_PREPARE, Prepare);
    readDesign(dialog, IDC_LAYOUT_MAINACTION, MainAction);
    readDesign(dialog, IDC_LAYOUT_LINEBOX, LineBox, UI_LINE_OPEN_LIST_HEIGHT);
    readDesign(dialog, IDC_LAYOUT_PREV, Prev);
    readDesign(dialog, IDC_LAYOUT_NEXT, Next);
    readDesign(dialog, IDC_LAYOUT_CUEBACK, CueBack);
    readDesign(dialog, IDC_LAYOUT_CUENEXT, CueNext);
    readDesign(dialog, IDC_LAYOUT_EXAMPLE, Example);
    readDesign(dialog, IDC_LAYOUT_REPLAY, Replay);
    readDesign(dialog, IDC_LAYOUT_OPENWAVE, OpenWave);
    readDesign(dialog, IDC_LAYOUT_PICKMP3, PickMP3);
    DestroyWindow(dialog);
    dialog = CreateDialogParamW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDD_LAYOUT_CONVERSATION), window, designProc, 0);
    if (!dialog) throw runtime_error("Cannot load CONVERSATION layout.");
    readDesign(dialog, IDC_LAYOUT_EVALUATION, Evaluation, UI_EVALUATION_OPEN_LIST_HEIGHT);
    readDesign(dialog, IDC_LAYOUT_PAUSE, Pause);
    readDesign(dialog, IDC_LAYOUT_SKIP, Skip);
    readDesign(dialog, IDC_LAYOUT_END, End);
    readDesign(dialog, IDC_LAYOUT_ANNA, Anna);
    readDesign(dialog, IDC_LAYOUT_BEN, Ben);
    readDesign(dialog, IDC_LAYOUT_CLARA, Clara);
    DestroyWindow(dialog);
    dialog = CreateDialogParamW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDD_LAYOUT_CLASSROOM), window, designProc, 0);
    if (!dialog) throw runtime_error("Cannot load CLASSROOM layout.");
    readDesign(dialog, IDC_LAYOUT_ROOMPREVIOUS, RoomPrevious);
    readDesign(dialog, IDC_LAYOUT_ROOMNEXT, RoomNext);
    readDesign(dialog, IDC_LAYOUT_ROOMDETAILS, RoomDetails);
    readDesign(dialog, IDC_LAYOUT_ROOMACTION, RoomAction);
    readDesign(dialog, IDC_LAYOUT_ROOMBACK, RoomBack);
    readDesign(dialog, IDC_LAYOUT_ROOMLIBRARY, RoomLibrary);
    readDesign(dialog, IDC_LAYOUT_ROOMREFRESH, RoomRefresh);
    readDesign(dialog, IDC_LAYOUT_ROOMPASSWORD, RoomPassword);
    DestroyWindow(dialog);
    dialog = CreateDialogParamW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDD_LAYOUT_LICENSE), window, designProc, 0);
    if (!dialog) throw runtime_error("Cannot load LICENSE layout.");
    readDesign(dialog, IDC_LAYOUT_COPYID, CopyId);
    readDesign(dialog, IDC_LAYOUT_ACTIVATE, Activate);
    readDesign(dialog, IDC_LAYOUT_MODELREQUEST, ModelRequest);
    readDesign(dialog, IDC_LAYOUT_CONTINUEPRACTICE, ContinuePractice);
    DestroyWindow(dialog);
}
