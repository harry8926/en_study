// Position controls in logical pixels at the current DPI.
// Member definitions included inside App.

void layoutSentenceList() {
    const int rowHeight = checked(HideStudy) ? 38 : 50;
    int visibleRows = min(lineCount() + 1, (height - panel() - 192) / rowHeight);
    SendMessageW(get(SentenceList), LB_SETITEMHEIGHT, 0, px(rowHeight));
    place(SentenceList, left + 15, panel() + 53, span() - 30, visibleRows * rowHeight);
}

void layout() {
    if (!controls.count(Results))
        return;
    measurePage();
    int x = left, w = span(), bottom = height - 72;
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
        int y = 54;
        for (size_t i = 0; i < _countof(navigation); ++i) {
            if ((navigation[i] == StudyBack && !back) || (navigation[i] == SidebarToggle && narrow()))
                continue;
            place(navigation[i], 10, y, 56, 34);
            y += 38;
        }
        place(LicensePage, 10, viewHeight - 126, 56, 46);
        place(Options, 10, viewHeight - 73, 56, 46);
    } else {
        placeDesigned(SidebarToggle);
        placeDesigned(Home, 0, 0, back ? 0 : 110);
        placeDesigned(StudyBack);
        placeDesigned(Study);
        placeDesigned(Talk);
        placeDesigned(TestRoom);
        placeDesigned(LicensePage, 0, viewHeight - 780);
        placeDesigned(Options, 0, viewHeight - 780);
    }
    layoutRail();
    place(PersonScore, x + w - (finished ? 334 : 184), 34, 178, 36);
    int col = (w - 16) / 2, row = min(148, (height - 162) / 3);
    for (int i = 0; i < GradeCount; ++i)
        place(FirstGrade + i, x + (col + 16) * (i % 2), 126 + row * (i / 2), col, row - 14);
    int unitRow = min(99, (height - 150) / int(stories().size()));
    for (int i = 0; i < int(stories().size()); ++i)
        place(FirstCard + i, x, 118 + i * unitRow, w, unitRow - 10);
    layoutSentenceList();
    place(ReviewSwitch, x + w - 146, silentReview() ? 34 : panel() + 8, 130, 36);
    if (silentReview())
        place(ScoreDetails, x + w - 298, 34, 140, 36);
    place(InstallId, x + 41, 260, w - 212, 22);
    placeDesigned(CopyId, x + w - 800, 0);
    placeDesigned(Activate, x, 0, w / 2 - 400);
    placeDesigned(ModelRequest, x + w / 2 - 400, 0, w / 2 - 400);
    placeDesigned(ContinuePractice, x, height - 780, w - 800);
    placeDesigned(LineBox, x + w - 800, 0);
    placeDesigned(FullScreen, x, 0);
    placeDesigned(ThemeBox, x + w - 800, 0);
    placeDesigned(Prev, x + w - 800, 0);
    placeDesigned(Next, x + w - 800, 0);
    int audioY = 288;
    placeDesigned(CueBack, x + w - 800, 0);
    placeDesigned(CueNext, x + w - 800, 0);
    placeDesigned(Example, x, 0);
    placeDesigned(Replay, x, 0);
    placeDesigned(OpenWave, x, 0);
    placeDesigned(PickMP3, x, 0);
    place(WordBox, x + 425, audioY, w - 535, 250);
    place(WordPlay, width - 135, audioY, 103, 42);
    int audioControls[] = {Example, Replay, OpenWave, WordBox, WordPlay, ReviewSwitch};
    for (size_t i = 0; i < _countof(audioControls); ++i)
        InvalidateRect(get(audioControls[i]), NULL, TRUE);
    for (int i = 0; i < 3; i++)
        placeDesigned(Anna + i, x);
    placeDesigned(Evaluation, x, 0, w - 800);
    layoutTranscript();
    studyActions();
    placeDesigned(Pause, x + w - 800, height - 780);
    placeDesigned(Skip, x + w - 800, height - 780);
    placeDesigned(End, x + w - 800, height - 780);
    // Settings uses three equal columns, and two columns for the switches.
    const int third = (w - 44) / 3, grow = third - 252, lift = voiceLift();
    const int second = x + max(318, 28 + (w - 44) / 2) - 406;
    placeDesigned(Timer, x, 0, grow);
    place(Seconds, x + 38 + third, 193, 100, 20);
    placeDesigned(IpaSource, x + 2 * grow, 0, grow);
    place(CustomSentence, x + w - 165, 36, 165, 42);
    place(CustomText, x + 20, panel() + 53, w - 40, height - panel() - 197);
    placeDesigned(GenerateAhead, x, 0);
    placeDesigned(EnablePrepare, x, 0);
    placeDesigned(HideStudy, second, 0);
    placeDesigned(HideBots, x, 0);
    placeDesigned(HideMine, second, 0);
    placeDesigned(BotFirst, x, 0);
    placeDesigned(MineFirst, second, 0);
    placeDesigned(UseMyVoices, x, 0);
    placeDesigned(DefaultRole, x + 2 * grow, 0, grow);
    for (int i = 0; i < 3; i++) {
        int col = x + 28 + i * third;
        place(ModelA + i, col, 526, third - 12, 170);
        place(VoiceA + i, col, 572 - lift, third - 12, 320);
    }
    placeDesigned(LanguageBox, x + 2 * grow, -lift, grow);
    place(Speed, x + 38, 663 - lift, 100, 20);
    place(Volume, x + 38 + third, 663 - lift, 100, 20);
    placeDesigned(Devices, x, height - 780);
    placeDesigned(Done, x, height - 780, w - 800);
    InvalidateRect(window, nullptr, TRUE);
}

void layoutTranscript() {
    bool split = running && showingScore;
    int transcript = split ? chatWidth() : span();
    if (running) {
        place(ReviewChat, left + 10, panel() + 12, transcript - 20, height - panel() - 152);
        InvalidateRect(get(ReviewChat), NULL, FALSE);
    } else
        place(Results, left + 16, panel() + 53, span() - 32, height - panel() - 197);
    if (split) {
        place(ReviewScores, left + transcript + 14, panel() + 12, span() - transcript - 26,
              height - panel() - 152);
        InvalidateRect(get(ReviewScores), NULL, FALSE);
    }
}

void studyActions() {
    int inset = silentReview() ? 204 : 0;
    place(CheckMic, left, height - 72, 192, 48);
    if (!running && checked(EnablePrepare) && !silentReview() && !finished) {
        placeDesigned(Prepare, left, height - 780);
        inset = 178;
    }
    // The Study template shows the optional Prepare button beside the action.
    int actionWidth = running ? span() - 293 : span() - inset;
    placeDesigned(MainAction, left + inset - 178, height - 780, actionWidth - 622);
}
