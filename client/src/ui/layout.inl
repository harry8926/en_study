// Position controls in logical pixels at the current DPI.
// Member definitions included inside App.

void layoutSentenceList() {
    const int rowHeight = UI_SENTENCE_ROW_HEIGHT(checked(HideStudy));
    int visibleRows = min(lineCount() + 1, (height - panel() - UI_SENTENCE_LIST_BOTTOM_SPACE) / rowHeight);
    SendMessageW(get(SentenceList), LB_SETITEMHEIGHT, 0, px(rowHeight));
    place(SentenceList, left + UI_SENTENCE_LIST_MARGIN, panel() + UI_LESSON_CONTENT_OFFSET,
          span() - 2 * UI_SENTENCE_LIST_MARGIN, visibleRows * rowHeight);
}

void layout() {
    if (!controls.count(Results))
        return;
    measurePage();
    int x = left, w = span();
    roomLayout();
    if ((finished && !study) || silentReview())
        reviewLayout();
    int pw = pickerWidth(), py = pickerTop();
    for (int i = PickEnglish; i <= PickLicense; ++i)
        placeDesigned(i, (width - pw) / 2, py);
    const bool back = hasBack();
    if (compact) {
        // Keep one button per row between the app icon and the unit numbers.
        const int navigation[] = {SidebarToggle, Home, StudyBack, Study, Talk, TestRoom};
        int y = UI_ICON_BUTTON_TOP;
        for (size_t i = 0; i < _countof(navigation); ++i) {
            if ((navigation[i] == StudyBack && !back) || (navigation[i] == SidebarToggle && narrow()))
                continue;
            place(navigation[i], UI_ICON_BUTTON_LEFT, y, UI_ICON_BUTTON_WIDTH, UI_ICON_BUTTON_HEIGHT);
            y += UI_ICON_BUTTON_SPACING;
        }
        place(LicensePage, UI_ICON_BUTTON_LEFT, viewHeight - UI_ICON_LICENSE_BUTTON_BOTTOM, UI_ICON_BUTTON_WIDTH,
              UI_ICON_BOTTOM_BUTTON_HEIGHT);
        place(Options, UI_ICON_BUTTON_LEFT, viewHeight - UI_ICON_SETTINGS_BUTTON_BOTTOM, UI_ICON_BUTTON_WIDTH,
              UI_ICON_BOTTOM_BUTTON_HEIGHT);
    } else {
        placeDesigned(SidebarToggle);
        placeDesigned(Home, 0, 0, back ? 0 : UI_HOME_EXTRA_WIDTH_WITHOUT_BACK);
        placeDesigned(StudyBack);
        placeDesigned(Study);
        placeDesigned(Talk);
        placeDesigned(TestRoom);
        placeDesigned(LicensePage, 0, viewHeight - UI_DESIGNER_PAGE_HEIGHT);
        placeDesigned(Options, 0, viewHeight - UI_DESIGNER_PAGE_HEIGHT);
    }
    layoutRail();
    place(PersonScore, x + w - UI_SCORE_BUTTON_RIGHT(finished), UI_HEADER_BUTTON_TOP, UI_SCORE_BUTTON_WIDTH,
          UI_HEADER_BUTTON_HEIGHT);
    int col = (w - UI_GRADE_CARD_COLUMN_GAP) / 2;
    int row = min(UI_GRADE_CARD_ROW_MAX_HEIGHT, (height - UI_GRADE_PAGE_HEIGHT_WITHOUT_CARDS) / gradeRows());
    for (int i = 0; i < gradeCount(); ++i)
        place(FirstGrade + i, x + (col + UI_GRADE_CARD_COLUMN_GAP) * (i % GRADE_CARD_COLUMNS), UI_GRADE_CARDS_TOP + row * (i / GRADE_CARD_COLUMNS), col,
              row - UI_GRADE_CARD_ROW_GAP);
    int unitRow = min(UI_UNIT_CARD_ROW_MAX_HEIGHT,
                      (height - UI_UNIT_PAGE_HEIGHT_WITHOUT_CARDS) / int(stories().size()));
    for (int i = 0; i < int(stories().size()); ++i)
        place(FirstCard + i, x, UI_UNIT_CARDS_TOP + i * unitRow, w, unitRow - UI_UNIT_CARD_GAP);
    layoutSentenceList();
    place(ReviewSwitch, x + w - UI_REVIEW_BUTTON_RIGHT, silentReview() ? UI_HEADER_BUTTON_TOP : panel()
          + UI_PANEL_BUTTON_OFFSET,
          UI_REVIEW_BUTTON_WIDTH, UI_HEADER_BUTTON_HEIGHT);
    if (silentReview())
        place(ScoreDetails, x + w - UI_DETAILS_BUTTON_RIGHT_BESIDE_REVIEW, UI_HEADER_BUTTON_TOP,
              UI_DETAILS_BUTTON_WIDTH, UI_HEADER_BUTTON_HEIGHT);
    place(InstallId, x + UI_LICENSE_ID_TEXT_LEFT, UI_LICENSE_ID_TEXT_TOP, w - UI_LICENSE_ID_TEXT_SIDE_SPACE,
          UI_LICENSE_ID_TEXT_HEIGHT);
    PLACE_RIGHT(CopyId);
    placeDesigned(Activate, x, 0, w / 2 - UI_DESIGNER_PAGE_WIDTH / 2);
    placeDesigned(ModelRequest, x + w / 2 - UI_DESIGNER_PAGE_WIDTH / 2, 0, w / 2 - UI_DESIGNER_PAGE_WIDTH / 2);
    PLACE_BOTTOM_WIDE(ContinuePractice);
    PLACE_RIGHT(LineBox);
    PLACE_LEFT(FullScreen);
    PLACE_RIGHT(ThemeBox);
    PLACE_RIGHT(Prev);
    PLACE_RIGHT(Next);
    int audioY = UI_WORD_LIST_TOP;
    PLACE_RIGHT(CueBack);
    PLACE_RIGHT(CueNext);
    PLACE_LEFT(Example);
    PLACE_LEFT(Replay);
    PLACE_LEFT(OpenWave);
    PLACE_LEFT(PickMP3);
    place(WordBox, x + UI_WORD_LIST_LEFT, audioY, w - UI_WORD_LIST_SIDE_SPACE, UI_WORD_OPEN_LIST_HEIGHT);
    place(WordPlay, width - UI_WORD_PLAY_BUTTON_RIGHT, audioY, UI_WORD_PLAY_BUTTON_WIDTH, UI_WORD_PLAY_BUTTON_HEIGHT);
    int audioControls[] = {Example, Replay, OpenWave, WordBox, WordPlay, ReviewSwitch};
    for (size_t i = 0; i < _countof(audioControls); ++i)
        InvalidateRect(get(audioControls[i]), NULL, TRUE);
    for (int i = 0; i < SPEAKER_COUNT; i++)
        PLACE_LEFT(Anna + i);
    PLACE_WIDE(Evaluation);
    layoutTranscript();
    studyActions();
    PLACE_BOTTOM_RIGHT(Pause);
    PLACE_BOTTOM_RIGHT(Skip);
    PLACE_BOTTOM_RIGHT(End);
    // Settings uses three equal columns, and two columns for the switches.
    const int third = UI_SETTINGS_COLUMN_WIDTH(w), lift = voiceLift();
    const int grow = third - UI_SETTINGS_COLUMN_WIDTH(UI_DESIGNER_PAGE_WIDTH);
    const int second = x + max(UI_SECOND_SWITCH_COLUMN_MIN_LEFT,
                               UI_SECOND_SWITCH_COLUMN_LEFT(w)) - UI_SECOND_SWITCH_COLUMN_LEFT(UI_DESIGNER_PAGE_WIDTH);
    placeDesigned(Timer, x, 0, grow);
    // Text boxes sit inside the frames drawn by paintSettings().
    const int textX = x + UI_PANEL_PADDING + UI_TEXT_BOX_PADDING_X, textWidth = UI_TEXT_BOX_WIDTH - 2 * UI_TEXT_BOX_PADDING_X,
              textHeight = UI_TEXT_BOX_HEIGHT - 2 * UI_TEXT_BOX_PADDING_Y, speedY = UI_SPEED_FIELD_TOP + UI_TEXT_BOX_PADDING_Y;
    place(Seconds, textX + third, UI_TIMER_FIELD_TOP + UI_TEXT_BOX_PADDING_Y, textWidth, textHeight);
    placeDesigned(IpaSource, x + 2 * grow, 0, grow);
    place(CustomSentence, x + w - UI_MY_SENTENCE_BUTTON_WIDTH, UI_MY_SENTENCE_BUTTON_TOP,
          UI_MY_SENTENCE_BUTTON_WIDTH, UI_MY_SENTENCE_BUTTON_HEIGHT);
    place(CustomText, x + UI_MY_SENTENCE_MARGIN, panel() + UI_LESSON_CONTENT_OFFSET,
          w - 2 * UI_MY_SENTENCE_MARGIN, height - panel() - UI_LESSON_CONTENT_BOTTOM_SPACE);
    PLACE_LEFT(GenerateAhead);
    PLACE_LEFT(EnablePrepare);
    placeDesigned(HideStudy, second, 0);
    PLACE_LEFT(HideBots);
    placeDesigned(HideMine, second, 0);
    PLACE_LEFT(BotFirst);
    placeDesigned(MineFirst, second, 0);
    PLACE_LEFT(UseMyVoices);
    placeDesigned(DefaultRole, x + 2 * grow, 0, grow);
    for (int i = 0; i < SPEAKER_COUNT; i++) {
        int col = x + UI_PANEL_PADDING + i * third;
        place(ModelA + i, col, UI_VOICE_MODEL_DROPDOWN_TOP, third - UI_SETTINGS_COLUMN_GAP,
              UI_VOICE_MODEL_OPEN_LIST_HEIGHT);
        place(VoiceA + i, col, UI_VOICE_DROPDOWN_TOP - lift, third - UI_SETTINGS_COLUMN_GAP, UI_VOICE_OPEN_LIST_HEIGHT);
    }
    placeDesigned(LanguageBox, x + 2 * grow, -lift, grow);
    place(Speed, textX, speedY - lift, textWidth, textHeight);
    place(Volume, textX + third, speedY - lift, textWidth, textHeight);
    PLACE_BOTTOM_LEFT(Devices);
    PLACE_BOTTOM_WIDE(Done);
    InvalidateRect(window, nullptr, TRUE);
}

void layoutTranscript() {
    bool split = running && showingScore;
    int transcript = split ? chatWidth() : span();
    if (running) {
        place(ReviewChat, left + UI_REVIEW_PANE_PADDING, panel() + UI_TRANSCRIPT_OFFSET,
              transcript - 2 * UI_REVIEW_PANE_PADDING, height - panel() - UI_TRANSCRIPT_BOTTOM_SPACE);
        InvalidateRect(get(ReviewChat), NULL, FALSE);
    } else
        place(Results, left + UI_RESULT_MARGIN, panel() + UI_LESSON_CONTENT_OFFSET,
              span() - 2 * UI_RESULT_MARGIN, height - panel() - UI_LESSON_CONTENT_BOTTOM_SPACE);
    if (split) {
        place(ReviewScores, left + transcript + UI_REVIEW_PANE_GAP, panel() + UI_TRANSCRIPT_OFFSET,
              span() - transcript - UI_RUNNING_SCORE_SIDE_SPACE,
              height - panel() - UI_TRANSCRIPT_BOTTOM_SPACE);
        InvalidateRect(get(ReviewScores), NULL, FALSE);
    }
}

void studyActions() {
    int inset = silentReview() ? UI_CHECK_MIC_BUTTON_SPACE : 0;
    place(CheckMic, left, height - UI_MAIN_BUTTON_BOTTOM, UI_CHECK_MIC_BUTTON_WIDTH, UI_MAIN_BUTTON_HEIGHT);
    if (!running && checked(EnablePrepare) && !silentReview() && !finished) {
        placeDesigned(Prepare, left, height - UI_DESIGNER_PAGE_HEIGHT);
        inset = UI_PREPARE_BUTTON_SPACE;
    }
    // The Study template shows the optional Prepare button beside the action.
    int actionWidth = running ? span() - UI_SESSION_BUTTONS_SPACE : span() - inset;
    placeDesigned(MainAction, left + inset - UI_PREPARE_BUTTON_SPACE, height - UI_DESIGNER_PAGE_HEIGHT,
                  actionWidth - (UI_DESIGNER_PAGE_WIDTH - UI_PREPARE_BUTTON_SPACE));
}
