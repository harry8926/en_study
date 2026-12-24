// Route button presses, list selections and settings changes.
// Member definitions included inside App.

// False on the empty space below the last sentence.
bool pointerOnSentence() const {
    const DWORD position = GetMessagePos();
    const POINTS pointer = MAKEPOINTS(position);
    POINT point = {pointer.x, pointer.y};
    HWND list = get(SentenceList);
    ScreenToClient(list, &point);
    const LRESULT row = SendMessageW(list, LB_ITEMFROMPOINT, 0, MAKELPARAM(point.x, point.y));
    RECT area;
    return SendMessageW(list, LB_GETITEMRECT, LOWORD(row), reinterpret_cast<LPARAM>(&area)) != LB_ERR &&
           PtInRect(&area, point);
}

void command(int id, int event) {
    if (id == SidebarToggle && event == BN_CLICKED && !picking) {
        compactChoice = !compactChoice;
        save(SETTING_SMALL_SIDEBAR, compactChoice);
        caption(SidebarToggle, compactChoice ? uiText(IDS_EXPAND_SIDEBAR) : uiText(IDS_COLLAPSE_SIDEBAR));
        layout();
        sync();
        RedrawWindow(window, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN);
        return;
    }
    if (editing && event == BN_CLICKED && settingsSwitch(id)) {
        if (id == GenerateAhead && !checked(id))
            speech->clearExamples();
        if (id == FullScreen)
            setFullScreen(checked(FullScreen));
        // BS_AUTOCHECKBOX has committed the new state for both mouse and keyboard.
        RedrawWindow(get(id), NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW | RDW_NOERASE);
        if (id == HideBots || id == HideMine)
            updateScriptSwitches();
        if (id == HideStudy) {
            layoutSentenceList();
            InvalidateRect(get(SentenceList), NULL, FALSE);
        }
        return;
    }
    if (event == BN_CLICKED || event == CBN_SELCHANGE || event == CBN_DROPDOWN)
        cancelStudyNext();
    if (picking) {
        if (event != BN_CLICKED)
            return;
        if (!onLicense) {
            if (id >= PickEnglish && id <= PickChinese)
                chooseLanguage(id - PickEnglish);
            else if (id == PickLicense) {
                refreshLicense();
                licenseMessage = licenseError;
                onLicense = true;
                sync();
                SetFocus(get(Activate));
            }
            return;
        }
        if (id == ContinuePractice) {
            refreshLicense();
            pickerMessage.clear();
            openPicker();
            return;
        }
        if (id != Activate && id != CopyId && id != ModelRequest)
            return;
    }
    if (id == Home && event == BN_CLICKED) {
        if (job != Task::None || running || room.work.valid() || room.inside() || enteringAgain())
            return;
        if (editing)
            settings(true);
        SetWindowTextW(get(StudentPass), L"");
        pickerMessage.clear();
        refreshLicense();
        openPicker();
        return;
    }
    if (event == EN_SETFOCUS || event == EN_KILLFOCUS) {
        if (event == EN_SETFOCUS)
            revealControl(get(id));
        InvalidateRect(window, NULL, FALSE);
        return;
    }
    if (id == RoomList && (event == CBN_SELCHANGE || event == CBN_CLOSEUP)) {
        InvalidateRect(get(RoomList), NULL, FALSE);
        InvalidateRect(window, NULL, FALSE);
        return;
    }
    if (room.work.valid()) {
        if (event == BN_CLICKED && id == RoomAction)
            roomCommand(id);
        return;
    }
    if (event == BN_CLICKED && !running && job == Task::None) {
        if (id == LanguageBox && editing && room.inside()) {
            editing = false;
            room.visible = true;
            sync();
            return;
        }
        if (id == LanguageBox && editing) {
            settings(true);
            refreshLicense();
            pickerMessage.clear();
            openPicker();
            return;
        }
        if (id == Devices && editing) {
            checkDevices(window, false);
            return;
        }
        if (id == TestRoom && entitlement.permits(language())) {
            if (editing)
                settings(true);
            editing = false;
            onLicense = false;
            room.visible = true;
            sync();
            if (!room.signedIn())
                SetFocus(get(StudentName));
            return;
        }
        if (room.visible &&
            ((id >= RoomAction && id <= RoomPassword) || (id >= RoomDetails && id <= RoomNext)) &&
            !onLicense) {
            checkLicense();
            if (entitlement.permits(language()))
                roomCommand(id);
            else
                sync();
            return;
        }
        if (room.visible) {
            room.visible = false;
            SetWindowTextW(get(StudentPass), L"");
        }
        if (id == LicensePage) {
            if (editing)
                settings(true);
            editing = false;
            onLicense = true;
            licenseMessage.clear();
            sync();
            return;
        }
        if (onLicense) {
            if (id == ModelRequest) {
                exportRequest();
                return;
            }
            if (id == Activate) {
                importLicense();
                return;
            }
            if (id == CopyId) {
                SetFocus(get(InstallId));
                SendMessageW(get(InstallId), EM_SETSEL, 0, -1);
                SendMessageW(get(InstallId), WM_COPY, 0, 0);
                return;
            }
            if (!entitlement.allowed())
                return;
            onLicense = false;
            if (id == ContinuePractice) {
                sync();
                return;
            }
        }
    }
    if (onLicense || !entitlement.allowed())
        return;
    if (event == CBN_CLOSEUP && ((id >= ModelA && id <= ModelC) || id == WordBox || id == Evaluation ||
                                 id == Timer || id == ThemeBox || id == IpaSource || id == DefaultRole ||
                                 id == LineBox || (id >= VoiceA && id <= VoiceC)))
        InvalidateRect(get(id), nullptr, FALSE);
    if (id == SentenceList && event == LBN_SELCHANGE) {
        int row = int(SendMessageW(get(SentenceList), LB_GETCURSEL, 0, 0));
        if (allLines() && job == Task::Record && row > 0) {
            cueLine(row - 1);
            sync();
            return;
        }
        if (job != Task::None || running || row < 0) {
            SendMessageW(get(SentenceList), LB_SETCURSEL, allLines() ? 0 : turn + 1, 0);
            return;
        }
        int pick = row == 0 ? lineCount() : row - 1;
        if (pick != selected(LineBox)) {
            SendMessageW(get(LineBox), CB_SETCURSEL, pick, 0);
            reset();
        }
        return;
    }
    if (id == SentenceList && event == LBN_DBLCLK) {
        // The first click has chosen the sentence. The second one may only move the highlight.
        const bool started = job != Task::None || running;
        SendMessageW(get(SentenceList), LB_SETCURSEL, allLines() && job != Task::Record ? 0 : turn + 1, 0);
        if (!started && pointerOnSentence())
            command(Example, BN_CLICKED);
        return;
    }
    if (event == CBN_SELCHANGE && job == Task::None && !running) {
        if (id == ThemeBox) {
            applyTheme();
            save(SETTING_THEME, selected(ThemeBox));
            return;
        }
        if (id == WordBox)
            return;
        if (editing) {
            if (id == IpaSource)
                updateGuide();
            if (id >= VoiceA && id <= VoiceC)
                InvalidateRect(get(id), NULL, FALSE);
            if (id == DefaultRole) {
                int pick = selected(LineBox);
                ensureRole();
                populateLines();
                SendMessageW(get(LineBox), CB_SETCURSEL, pick, 0);
                SendMessageW(get(SentenceList), LB_SETCURSEL, allLines() ? 0 : pick + 1, 0);
            }
            sync();
            return;
        }
        if (id == UnitBox)
            populateLines();
        reset();
        return;
    }
    if (event != BN_CLICKED || after != After::None)
        return;
    if ((id == CueBack || id == CueNext) && allLines() && (job == Task::None || job == Task::Record)) {
        cueLine(turn + (id == CueNext ? 1 : -1));
        if (job == Task::Record)
            SendMessageW(get(SentenceList), LB_SETCURSEL, turn + 1, 0);
        sync();
        return;
    }
    if (id == ScoreDetails && !study && finished) {
        expanded = !showingScore || !expanded;
        showingScore = true;
        SetScrollPos(get(ReviewScores), SB_VERT, 0, FALSE);
        sync();
        return;
    }
    if (id == PersonScore && !study && (running || finished)) {
        followChat = running;
        showingScore = !showingScore;
        if (running && showingScore)
            SetScrollPos(get(ReviewScores), SB_VERT, 0, FALSE);
        sync();
        return;
    }
    if (id == End) {
        interrupt(After::Stop);
        return;
    }
    if (id == Pause) {
        if (paused)
            beginTurn();
        else
            interrupt(After::Hold);
        return;
    }
    if (id == Skip) {
        interrupt(After::Pass);
        return;
    }
    if (job != Task::None) {
        if (id == MainAction) {
            if (job == Task::Record && control.submit)
                return;
            if (job == Task::Record && control.phase == Phase::Listening)
                control.submit = true;
            else if (study)
                interrupt(After::Stop);
        }
        return;
    }
    if (id == CustomSentence && study && !editing && !room.visible && !running) {
        SentenceDialog data = {
            this, personalUnit.lines.empty() ? wstring() : wide(personalUnit.lines.front().text), false};
        if (DialogBoxParamW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDD_CUSTOM_SENTENCE), window,
                            sentenceProc, reinterpret_cast<LPARAM>(&data)) == IDOK)
            practiceText(data.text);
        return;
    }
    if (id == StudyBack && customStudy()) {
        catalog = true;
        populateLines();
        reset();
        SetFocus(get(CustomSentence));
        return;
    }
    if (id == StudyBack && event == BN_CLICKED) {
        if (!grade || editing || room.visible || running || job != Task::None)
            return;
        int focus = catalog ? FirstGrade + grade - 1 : FirstCard + selected(UnitBox);
        if (catalog)
            grade = 0;
        catalog = true;
        populateLines();
        reset();
        SetFocus(get(focus));
        return;
    }
    if (id == Prepare) {
        prepareModels();
        return;
    }
    if (id == CheckMic && silentReview()) {
        begin(Task::Probe);
        return;
    }
    if (id == ScoreDetails && silentReview()) {
        expanded = !expanded;
        SetScrollPos(get(ReviewScores), SB_VERT, 0, FALSE);
        sync();
        return;
    }
    if (id == ScoreDetails && study && review) {
        toggleDetails();
        return;
    }
    if (id == ReviewSwitch) {
        review = !review;
        sync();
        return;
    }
    if (id >= FirstGrade && id < FirstGrade + gradeCount()) {
        grade = id - FirstGrade + 1;
        if (selected(UnitBox) >= int(stories().size()))
            SendMessageW(get(UnitBox), CB_SETCURSEL, 0, 0);
        populateLines();
        reset();
        SetFocus(get(FirstCard));
        return;
    }
    if (id >= FirstCard && id < FirstCard + int(stories().size()))
        id = FirstUnit + id - FirstCard;
    if (id == MainAction) {
        checkLicense();
        if (picking || !entitlement.permits(language())) {
            sync();
            return;
        }
        settings(true);
        if (study) {
            if (allLines())
                SendMessageW(get(SentenceList), LB_SETTOPINDEX, 0, 0);
            silent = false;
            review = false;
            take.clear();
            last = Report();
            clearText();
            SendMessageW(get(WordBox), CB_RESETCONTENT, 0, 0);
            begin(Task::Record);
        } else {
            if (!running) {
                reset();
                clearText();
                running = true;
            }
            beginTurn();
        }
        return;
    }
    if (running)
        return;
    if (id == Options || id == Done) {
        if (editing)
            settings(true);
        editing = !editing;
        sync();
        SetFocus(get(editing ? ThemeBox : Options));
        return;
    }

    if (id >= Anna && id <= Clara) {
        SendMessageW(get(Role), CB_SETCURSEL, id - Anna, 0);
        reset();
        return;
    }
    if (id >= FirstUnit && id < FirstUnit + int(stories().size())) {
        if (editing)
            settings(true);
        editing = false;
        catalog = false;
        SendMessageW(get(UnitBox), CB_SETCURSEL, id - FirstUnit, 0);
        revealUnit(id - FirstUnit);
        populateLines();
        reset();
        return;
    }
    if (id == Study || id == Talk) {
        if (editing)
            settings(true);
        editing = false;
        study = id == Study;
        catalog = true;
        grade = 0;
        // The same cards describe Study and Conversation grades.
        for (int i = 0; i < gradeCount(); ++i)
            InvalidateRect(get(FirstGrade + i), NULL, FALSE);
        populateLines();
        reset();
        SetFocus(get(FirstGrade));
        return;
    }
    if (id == Prev || id == Next) {
        SendMessageW(get(LineBox), CB_SETCURSEL, selected(LineBox) + (id == Next ? 1 : -1), 0);
        reset();
    }
    if (id == PickMP3) {
        pickReference();
        return;
    }
    if (id == OpenWave) {
        wchar_t path[FILE_PATH_MAX_LETTERS] = {};
        OPENFILENAMEW dialog = {};
        dialog.lStructSize = sizeof dialog;
        dialog.hwndOwner = window;
        const wstring filter = fileFilter(IDS_FILTER_WAV);
        dialog.lpstrFilter = filter.c_str();
        dialog.lpstrFile = path;
        dialog.nMaxFile = FILE_PATH_MAX_LETTERS;
        dialog.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_DONTADDTORECENT;
        if (GetOpenFileNameW(&dialog))
            importWave(path);
    }
    if (id == Example) {
        if (allLines())
            review = false;
        if (allLines()) {
            SendMessageW(get(SentenceList), LB_SETTOPINDEX, 0, 0);
        }
        settings(true);
        begin(Task::Sample);
    }
    if (id == Replay)
        begin(Task::Playback, take);
    if (id == WordPlay && selected(WordBox) >= 0) {
        auto &w = last.words.at(selected(WordBox));
        int a = max(0, w.phones.front().startMs - WORD_PLAYBACK_MARGIN_MS) * AUDIO_SAMPLES_PER_MS;
        int b = min(int(take.size()), (w.phones.back().endMs + WORD_PLAYBACK_MARGIN_MS) * AUDIO_SAMPLES_PER_MS);
        if (b > a)
            begin(Task::Playback, Audio(take.begin() + a, take.begin() + b));
    }
}
