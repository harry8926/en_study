// Short explanations that appear when the mouse rests on a button or an icon.
// The texts are the IDS_TIP_ entries of EnglishPractice.rc.
// Member definitions included inside App.

HWND tooltip;
wstring tooltipText; // the text on screen, Windows only keeps a pointer to it

// The explanation of a button in its present state. A button without one shows its caption.
wstring buttonHint(int id) const {
    if (id >= FirstUnit && id < FirstUnit + int(stories().size()))
        return wide(stories()[id - FirstUnit].title);
    if (id >= FirstCard && id < FirstCard + int(stories().size()))
        return wide(stories()[id - FirstCard].summary);
    if (id >= FirstGrade && id < FirstGrade + gradeCount())
        return uiText(IDS_TIP_GRADE) + gradeName(id - FirstGrade + 1);
    if (id >= Anna && id <= Clara)
        return uiText(IDS_TIP_ROLE) + wide(names[id - Anna]);
    wchar_t text[CAPTION_BUFFER_LETTERS] = {};
    GetWindowTextW(get(id), text, CAPTION_BUFFER_LETTERS);
    switch (id) {
    case PickEnglish: case PickRussian: case PickChinese: return uiText(IDS_TIP_PICK_LANGUAGE);
    case Home: case LanguageBox: return uiText(IDS_TIP_HOME);
    case StudyBack: return uiText(IDS_TIP_BACK);
    case Study: return uiText(IDS_TIP_STUDY);
    case Talk: return uiText(IDS_TIP_CONVERSATION);
    case TestRoom: return uiText(IDS_TIP_TEST_ROOM);
    case LicensePage: return text + wstring(uiText(IDS_TIP_LICENSE));
    case PickLicense: return uiText(IDS_TIP_MANAGE_LICENSE);
    case Options: return uiText(IDS_TIP_SETTINGS);
    case Done: return uiText(IDS_TIP_SAVE_SETTINGS);
    case Devices: return uiText(IDS_TIP_CHECK_DEVICES);
    case Example: return uiText(allLines() ? IDS_TIP_PLAY_ALL : IDS_TIP_HEAR_EXAMPLE);
    case Replay: return uiText(IDS_TIP_MY_VOICE);
    case WordPlay: return uiText(IDS_TIP_PLAY_WORD);
    case PickMP3: return uiText(IDS_TIP_REFERENCE_MP3);
    case OpenWave: return uiText(IDS_TIP_OPEN_WAV);
    case CustomSentence: return uiText(IDS_TIP_MY_SENTENCE);
    case CheckMic: return uiText(IDS_TIP_CHECK_MICROPHONE);
    case Prepare: return uiText(IDS_TIP_PREPARE);
    case ReviewSwitch: return uiText(review ? IDS_TIP_SHOW_SENTENCES : IDS_TIP_SHOW_SCORES);
    case PersonScore: return uiText(IDS_TIP_SCORE);
    case ScoreDetails: case RoomDetails: return uiText(IDS_TIP_DETAILS);
    case Pause: return uiText(paused ? IDS_TIP_RESUME : IDS_TIP_PAUSE);
    case Skip: return uiText(IDS_TIP_SKIP);
    case End: return uiText(IDS_TIP_END);
    case CopyId: return uiText(IDS_TIP_COPY_ID);
    case Activate: return uiText(IDS_TIP_OPEN_LICENSE);
    case ModelRequest: return uiText(IDS_TIP_MODEL_REQUEST);
    case RoomRefresh: return uiText(IDS_TIP_REFRESH);
    case MainAction:
        if (!wcscmp(text, uiText(IDS_SUBMIT_REPLY)))
            return uiText(IDS_TIP_SUBMIT);
        if (study && job == Task::None)
            return uiText(IDS_TIP_RECORD);
        break;
    }
    return text;
}

void colorTooltip() {
    if (!tooltip)
        return;
    SendMessageW(tooltip, TTM_SETTIPBKCOLOR, surface, 0);
    SendMessageW(tooltip, TTM_SETTIPTEXTCOLOR, ink, 0);
}

// Call after all buttons exist.
void createTooltip() {
    tooltip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                              CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, window, NULL,
                              GetModuleHandleW(NULL), NULL);
    if (!tooltip)
        return; // The program works without explanations.
    SetWindowTheme(tooltip, L"", L""); // The Windows style would ignore the theme colors.
    SendMessageW(tooltip, WM_SETFONT, reinterpret_cast<WPARAM>(normal), FALSE);
    SendMessageW(tooltip, TTM_SETMAXTIPWIDTH, 0, px(UI_TOOLTIP_MAX_WIDTH));
    RECT margin = bounds(px(UI_TOOLTIP_PADDING), px(UI_TOOLTIP_PADDING), px(UI_TOOLTIP_PADDING),
                         px(UI_TOOLTIP_PADDING));
    SendMessageW(tooltip, TTM_SETMARGIN, 0, reinterpret_cast<LPARAM>(&margin));
    for (map<int, HWND>::const_iterator it = controls.begin(); it != controls.end(); ++it) {
        wchar_t type[16] = {};
        GetClassNameW(it->second, type, _countof(type));
        if (lstrcmpiW(type, L"BUTTON") || (GetWindowLongPtrW(it->second, GWL_STYLE) & BS_TYPEMASK) != BS_OWNERDRAW)
            continue;
        TTTOOLINFOW tool = {};
        tool.cbSize = TTTOOLINFOW_V1_SIZE;
        tool.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
        tool.hwnd = window;
        tool.uId = reinterpret_cast<UINT_PTR>(it->second);
        tool.lpszText = LPSTR_TEXTCALLBACKW; // Windows asks for the text each time, see showHint
        SendMessageW(tooltip, TTM_ADDTOOLW, 0, reinterpret_cast<LPARAM>(&tool));
    }
    colorTooltip();
}

// Answer the question of Windows for the text. False for other notifications.
bool showHint(NMHDR *message) {
    if (!tooltip || message->hwndFrom != tooltip || message->code != TTN_GETDISPINFOW)
        return false;
    tooltipText = buttonHint(GetDlgCtrlID(reinterpret_cast<HWND>(message->idFrom)));
    reinterpret_cast<NMTTDISPINFOW *>(message)->lpszText = const_cast<wchar_t *>(tooltipText.c_str());
    return true;
}
