// Reset a lesson and manage automatic progression.
// Member definitions included inside App.

void cancelStudyNext() {
    if (!studyNextAt)
        return;
    studyNextAt = 0;
    status = uiText(IDS_ADVANCE_CANCELLED);
    InvalidateRect(window, NULL, FALSE);
}

void reset() {
    studyNextAt = 0;
    showingScore = false;
    expanded = true;
    skippedBots.clear();
    ensureRole();
    turnStage = Waiting;
    running = false;
    paused = false;
    finished = false;
    advanceAt = 0;
    turn = study && !allLines() ? max(0, selected(LineBox)) : 0;
    silent = false;
    review = false;
    SendMessageW(get(SentenceList), LB_SETCURSEL, allLines() ? 0 : turn + 1, 0);
    if (turn == 0)
        SendMessageW(get(SentenceList), LB_SETTOPINDEX, 0, 0);
    mark = -1;
    take.clear();
    last = Report();
    reviews.clear();
    scores.clear();
    textScores.clear();
    soundScores.clear();
    std::fill(bars.begin(), bars.end(), 0);
    SendMessageW(get(WordBox), CB_RESETCONTENT, 0, 0);
    clearText();
    if (study) {
        status = customStudy() ? uiText(IDS_RECORD_AFTER_EXAMPLE_HINT)
                 : allLines()  ? uiText(IDS_READ_ALL_SENTENCES_HINT) +
                                    num(studySeconds()) + uiText(IDS_SECONDS_IN_BRACKETS)
                              : uiText(IDS_SELECT_SENTENCE_HINT);
    } else {
        personal = bestTenths();
        status = personal < 0 ? uiText(IDS_READY_TO_START) : uiText(IDS_PERSONAL_BEST_LABEL) + points(personal);
    }
    updateGuide();
    layout();
    sync();
}
