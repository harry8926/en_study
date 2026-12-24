// Visibility and availability of controls on each page.
// Member definitions included inside App.

void updatePage(bool idle) {
    for (int id = PickEnglish; id <= PickLicense; id++) {
        show(id, picking && !onLicense);
        InvalidateRect(get(id), NULL, FALSE);
    }
    if (picking) {
        for (auto it = controls.begin(); it != controls.end(); ++it) {
            int id = it->first;
            if (id >= PickEnglish && id <= PickLicense)
                continue;
            show(id, onLicense && id >= InstallId && id <= ContinuePractice);
        }
        caption(ContinuePractice, uiText(IDS_BACK_TO_LANGUAGES));
        return;
    }
    caption(ContinuePractice, uiText(IDS_CONTINUE_PRACTICE));
    show(SidebarToggle, !narrow());
    show(Home, true);
    show(StudyBack, hasBack());
    enable(StudyBack, idle && !editing && !onLicense && !room.visible);
    enable(Home, idle && !room.work.valid() && !room.inside() && !enteringAgain());
    show(Study, true);
    show(Talk, true);
    show(Options, true);
    show(LicensePage, true);
    show(Prepare, checked(EnablePrepare) && !editing && !room.visible && !onLicense && !running &&
                      !finished && !silentReview() && !catalog);
    enable(Prepare, idle);
    bool progressSettings = !compact && editing && !onLicense && !room.visible;
    show(StudyProgress, progressSettings && railShows(RailSettings, 0));
    show(StudyDelay, progressSettings && railShows(RailSettings, 1));
    show(StudyGoal, progressSettings && railShows(RailSettings, 2));
    show(AudioSource, progressSettings && railShows(RailSettings, 3));
    enable(StudyDelay, selected(StudyProgress) > 0);
    enable(StudyGoal, selected(StudyProgress) == Progression::PassScore);
    bool browse = catalog && !editing && !onLicense && !room.visible;
    bool lesson = study && !catalog && !editing && !onLicense && !room.visible;
    for (int i = 0; i < GRADES_MAX; ++i) {
        bool exists = i < gradeCount();
        if (exists)
            caption(FirstGrade + i, gradeName(i + 1).c_str());
        show(FirstGrade + i, exists && browse && !grade);
    }
    for (int i = 0; i < UnitSlots; ++i) {
        bool exists = i < int(stories().size());
        if (exists) {
            caption(FirstUnit + i, wide(stories()[i].title).c_str());
            caption(FirstCard + i, wide(stories()[i].title).c_str());
        }
        show(FirstUnit + i, railShows(RailUnits, i));
        show(FirstCard + i, exists && browse && grade != 0);
    }
    bool quiet = lesson && silentReview();
    show(CheckMic, quiet);
    bool cues = lesson && allLines() && !quiet;
    show(CueBack, cues);
    show(CueNext, cues);
    bool manualCue = cues && (idle || job == Task::Record);
    enable(CueBack, manualCue && turn > 0);
    enable(CueNext, manualCue && turn + 1 < lineCount());
    show(PickMP3,
         lesson && !quiet && !customStudy() && !allLines() && !(review && detailRun && !last.words.empty()));
    enable(PickMP3, idle);
    show(CustomSentence, (study && browse) || (lesson && !quiet && customStudy()));
    enable(CustomSentence, idle);
    caption(CustomSentence, customStudy() ? uiText(IDS_EDIT_SENTENCE) : uiText(IDS_MY_SENTENCE));
    show(CustomText, lesson && customStudy() && !review);
    show(SentenceList, lesson && !review && !customStudy());
    place(ReviewSwitch, left + span() - UI_REVIEW_BUTTON_RIGHT, quiet ? UI_HEADER_BUTTON_TOP : panel()
          + UI_PANEL_BUTTON_OFFSET,
          UI_REVIEW_BUTTON_WIDTH, UI_HEADER_BUTTON_HEIGHT);
    show(ReviewSwitch, lesson && (silent || !take.empty()));
    bool scored = (lesson && review) || (!study && finished && !editing && !onLicense && !room.visible);
    bool conversation = !study && (running || finished) && !editing && !onLicense && !room.visible;
    show(PersonScore, conversation);
    if (conversation) {
        place(PersonScore, left + span() - UI_SCORE_BUTTON_RIGHT(finished), UI_HEADER_BUTTON_TOP, UI_SCORE_BUTTON_WIDTH,
              UI_HEADER_BUTTON_HEIGHT);
        wstring score = uiText(IDS_SCORE);
        if (showingScore)
            // Leave room for the score on the button.
            score = (learnerName().size() > SCORE_BUTTON_NAME_MAX_LETTERS
                     ? learnerName().substr(0, SCORE_BUTTON_NAME_MAX_LETTERS - 1) + L"\u2026"
                     : learnerName()) + L"   " +
                    (scores.empty() ? wstring(uiText(IDS_NO_REPLIES)) : points(average(scores)));
        caption(PersonScore, score.c_str());
    }
    show(ScoreDetails, scored);
    if (scored) {
        place(ScoreDetails, left + span() - (study ? UI_DETAILS_BUTTON_RIGHT_BESIDE_REVIEW : UI_DETAILS_BUTTON_RIGHT),
              study && !quiet ? panel() + UI_PANEL_BUTTON_OFFSET : UI_HEADER_BUTTON_TOP,
                  UI_DETAILS_BUTTON_WIDTH, UI_HEADER_BUTTON_HEIGHT);
        caption(ScoreDetails, (quiet   ? expanded
                               : study ? detailRun
                                       : showingScore && expanded)
                                  ? uiText(IDS_HIDE_DETAILS)
                                  : uiText(IDS_SHOW_DETAILS));
        enable(ScoreDetails, idle);
    }
    enable(LicensePage, idle);
    wstring state = entitlement.activated()         ? uiText(IDS_LICENSE_ACTIVE)
                    : entitlement.protectedModels() ? uiText(IDS_ACTIVATE_MODELS)
                                                    : uiText(IDS_TRIAL_DAYS) + entitlement.status();
    caption(LicensePage, state.c_str());
    refreshSidebar();
    show(InstallId, onLicense);
    show(CopyId, onLicense);
    show(Activate, onLicense);
    show(ModelRequest, onLicense);
    show(ContinuePractice, onLicense && entitlement.allowed());
    if (room.visible || onLicense) {
        show(ReviewChat, false);
        show(ReviewScores, false);
    }
    // Before the early returns below: these pages can be opened straight from Settings.
    const bool settingsOpen = editing && !onLicense && !room.visible;
    int settingsControls[] = {Done,       Devices,     ThemeBox,    LanguageBox, Timer,     Seconds,
                              HideBots,   HideMine,    HideStudy,   BotFirst,    MineFirst, EnablePrepare,
                              FullScreen, GenerateAhead, DefaultRole, UseMyVoices, IpaSource,   VoiceA,    VoiceB,
                              VoiceC,     Speed,       Volume};
    for (size_t q = 0; q < _countof(settingsControls); ++q) {
        int id = settingsControls[q];
        show(id, settingsOpen);
    }
    if (settingsOpen)
        updateScriptSwitches();
    enable(UseMyVoices, english());
    for (int i = 0; i < SPEAKER_COUNT; i++) {
        show(ModelA + i, settingsOpen && english());
        show(VoiceA + i, settingsOpen && (!english() || selected(ModelA + i) == 0));
        InvalidateRect(get(ModelA + i), NULL, FALSE);
    }
    roomPage(idle);
    if (room.visible && !onLicense)
        return;
    if (onLicense) {
        for (auto it = controls.begin(); it != controls.end(); ++it) {
            int id = it->first;
            if (id == Study || id == Talk || id == Options || id >= FirstUnit) {
                enable(id, entitlement.allowed());
            } else if (id < LicensePage)
                show(id, false);
        }
        return;
    }
    int idleControls[] = {Study, Talk, Options, LineBox, Example, OpenWave};
    for (size_t q = 0; q < _countof(idleControls); ++q) {
        int id = idleControls[q];
        enable(id, idle);
    }
    for (int i = 0; i < int(stories().size()); i++)
        enable(FirstUnit + i, idle);
    InvalidateRect(get(LineBox), nullptr, FALSE);
    show(UnitBox, false);
    enable(Seconds, selected(Timer) == 1);
    int studyControls[] = {LineBox, Prev, Next, Example, Replay, OpenWave};
    for (size_t q = 0; q < _countof(studyControls); ++q) {
        int id = studyControls[q];
        show(id, lesson && !quiet && (!customStudy() || (id != LineBox && id != Prev && id != Next)));
    }
    int wordControls[] = {WordBox, WordPlay};
    for (size_t q = 0; q < _countof(wordControls); ++q) {
        int id = wordControls[q];
        show(id, lesson && review && detailRun && !last.words.empty());
    }
    int sessionControls[] = {Pause, Skip, End};
    for (size_t q = 0; q < _countof(sessionControls); ++q) {
        int id = sessionControls[q];
        show(id, !editing && running);
    }
    show(Role, false);
    if (preparing()) {
        for (int i = 0; i < SPEAKER_COUNT; ++i)
            enable(Anna + i, idle && hasRole(i));
        enable(Evaluation, idle);
    }
    int setupControls[] = {Anna, Ben, Clara, Evaluation};
    for (size_t q = 0; q < _countof(setupControls); ++q) {
        int id = setupControls[q];
        show(id, !editing && preparing() && (id != Evaluation || english()));
        InvalidateRect(get(id), nullptr, FALSE);
    }
    show(Results, lesson && review && !quiet);
    show(ReviewChat, quiet || (conversation && (running || finished)));
    if (conversation && running)
        layoutTranscript();
    show(ReviewScores, quiet || (conversation && showingScore));
    if (quiet || (conversation && finished))
        reviewLayout();
    show(MainAction, !editing && !browse);
    studyActions();
}
