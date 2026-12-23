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
    RECT rc;
    GetClientRect(window, &rc);
    width = MulDiv(rc.right, 96, dpi);
    height = MulDiv(rc.bottom, 96, dpi);
    int x = left, w = span(), bottom = height - 72;
    roomLayout();
    if ((finished && !study) || silentReview())
        reviewLayout();
    int pw = pickerWidth(), py = pickerTop();
    for (int i = 0; i < 3; i++)
        place(PickEnglish + i, (width - pw) / 2, py + 160 + 100 * i, pw, 88);
    place(PickLicense, (width + pw) / 2 - 184, py + 471, 184, 44);
    place(Home, 14, 82, study && (grade || customStudy()) ? 108 : 218, 39);
    place(StudyBack, 126, 82, 106, 39);
    place(Study, 14, 125, 218, 39);
    place(Talk, 14, 168, 218, 39);
    int step = min(46, (height - 426) / int(units.size()));
    for (int i = 0; i < int(units.size()); i++)
        place(FirstUnit + i, 14, 286 + i * step, 218, step - 4);
    place(PersonScore, x + w - (finished ? 334 : 184), 34, 178, 36);
    int col = (w - 16) / 2, row = min(148, (height - 162) / 3);
    for (int i = 0; i < GradeCount; ++i)
        place(FirstGrade + i, x + (col + 16) * (i % 2), 126 + row * (i / 2), col, row - 14);
    int unitRow = min(99, (height - 150) / int(units.size()));
    for (int i = 0; i < int(units.size()); ++i)
        place(FirstCard + i, x, 118 + i * unitRow, w, unitRow - 10);
    layoutSentenceList();
    place(ReviewSwitch, x + w - 146, silentReview() ? 34 : panel() + 8, 130, 36);
    if (silentReview())
        place(ScoreDetails, x + w - 298, 34, 140, 36);
    place(LicensePage, 14, height - 126, 218, 46);
    place(InstallId, x + 41, 260, w - 212, 22);
    place(CopyId, x + w - 137, 249, 110, 43);
    place(Activate, x, 442, w / 2 - 6, 48);
    place(ModelRequest, x + w / 2 + 6, 442, w / 2 - 6, 48);
    place(ContinuePractice, x, bottom, w, 48);
    place(Options, 14, height - 73, 218, 46);
    place(LineBox, width - 286, 33, 160, 378);
    place(FullScreen, x + 146, 42, 170, 26);
    place(ThemeBox, width - 235, 32, 203, 222);
    place(Prev, width - 118, 33, 39, 40);
    place(Next, width - 71, 33, 39, 40);
    int audioY = 288;
    place(CueBack, x + w - 280, 107, 134, 36);
    place(CueNext, x + w - 138, 107, 118, 36);
    place(Example, x, audioY, 161, 42);
    place(Replay, x + 168, audioY, 121, 42);
    place(OpenWave, x + 296, audioY, 120, 42);
    place(PickMP3, x + 425, audioY, 160, 42);
    place(WordBox, x + 425, audioY, w - 535, 250);
    place(WordPlay, width - 135, audioY, 103, 42);
    int audioControls[] = {Example, Replay, OpenWave, WordBox, WordPlay, ReviewSwitch};
    for (size_t i = 0; i < _countof(audioControls); ++i)
        InvalidateRect(get(audioControls[i]), NULL, TRUE);
    for (int i = 0; i < 3; i++)
        place(Anna + i, x + 26 + i * 102, 386, 94, 44);
    place(Evaluation, x + 334, 386, w - 354, 180);
    layoutTranscript();
    studyActions();
    place(Pause, width - 313, bottom, 103, 48);
    place(Skip, width - 202, bottom, 92, 48);
    place(End, width - 102, bottom, 70, 48);
    place(AudioSource, 22, 518, 202, 165);
    place(StudyProgress, 22, 286, 202, 165);
    place(StudyDelay, 22, 363, 202, 210);
    place(StudyGoal, 22, 440, 202, 210);
    place(Timer, x + 28, 175, 194, 170);
    place(Seconds, x + 264, 187, 92, 20);
    place(IpaSource, x + w - 225, 175, 197, 135);
    place(CustomSentence, x + w - 165, 36, 165, 42);
    place(CustomText, x + 20, panel() + 53, w - 40, height - panel() - 197);
    place(GenerateAhead, x + 28, 272, 270, 26);
    place(EnablePrepare, x + 150, 118, 160, 26);
    place(HideStudy, x + w - 265, 118, 244, 26);
    place(HideBots, x + 28, 218, 275, 26);
    place(HideMine, x + 312, 218, 210, 26);
    place(BotFirst, x + 28, 245, 260, 26);
    place(MineFirst, x + 312, 245, 230, 26);
    place(UseMyVoices, x + 28, 338, 215, 26);
    place(DefaultRole, x + w - 183, 327, 155, 160);
    for (int i = 0; i < 3; i++) {
        int col = x + 28 + i * ((w - 44) / 3);
        place(ModelA + i, col, 389, (w - 44) / 3 - 12, 170);
        place(VoiceA + i, col, 432, (w - 44) / 3 - 12, 320);
    }
    place(LanguageBox, x + 350, 501, w - 378, 42);
    place(Speed, x + 38, 512, 97, 20);
    place(Volume, x + 193, 512, 97, 20);
    place(Devices, x, bottom, 181, 48);
    place(Done, x + 193, bottom, w - 193, 48);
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
        place(Prepare, left, height - 72, 166, 48);
        inset = 178;
    }
    place(MainAction, left + inset, height - 72, running ? span() - 293 : span() - inset, 48);
}
