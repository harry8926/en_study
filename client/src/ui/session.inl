// Reset a lesson and manage automatic progression.
// Member definitions included inside App.

void cancelStudyNext() {
    if (!studyNextAt)
        return;
    studyNextAt = 0;
    status = L"Advance cancelled. Review your scores or record again.";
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
        status = customStudy() ? L"Listen to the example, then record up to 15 seconds."
                 : allLines()  ? L"Read every sentence in order. Submit when finished (up to " +
                                    num(studySeconds()) + L" seconds)."
                              : L"Select a sentence or All sentences. Record up to 15 seconds per line.";
    } else {
        personal = bestTenths();
        status = personal < 0 ? L"Ready to start." : L"Personal best   " + points(personal);
    }
    updateGuide();
    layout();
    sync();
    InvalidateRect(get(Study), nullptr, TRUE);
    InvalidateRect(get(Talk), nullptr, TRUE);
}
