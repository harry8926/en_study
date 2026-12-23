// Script visibility, turn progression and completed replies.
// Member definitions included inside App.

bool showScript() const {
    if (study)
        return true;
    // Keep the reading cue separate from the pending transcript entry.
    return running && !hidden() &&
           (turnStage == Revealed || (turnStage == Announced && checked(mine() ? MineFirst : BotFirst)) ||
            (mine() && job == Task::Record && control.phase == Phase::Listening && !control.submit));
}

void beginTurn() {
    paused = false;
    if (turnStage == Revealed) {
        advanceTurn();
        return;
    }
    // A retry reuses the pending header. Paint it before opening the device.
    turnStage = Announced;
    followChat = true;
    sync();
    UpdateWindow(window);
    RedrawWindow(get(ReviewChat), NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
    begin(mine() ? Task::Record : Task::Bot);
}

void complete(const Report &report, bool skipped = false, Audio *audio = NULL) {
    if (skipped && !mine())
        skippedBots.push_back(turn);
    bool me = mine();
    followChat = true;
    if (!me && !skipped && !hidden()) {
        turnStage = Revealed;
        advanceAt = GetTickCount64() + 1500;
        status = L"Playback finished.";
        sync();
        return;
    }
    if (me) {
        scores.push_back(skipped ? 0 : report.score);
        double sound = skipped ? 0 : report.similarity;
        textScores.push_back(skipped ? 0 : report.match);
        if (sound >= 0)
            soundScores.push_back(sound);
        Attempt answer = {turn, skipped, report};
        if (skipped)
            answer.report.compare(line().text, "");
        if (showingScore)
            SetScrollPos(get(ReviewScores), SB_VERT, 0, FALSE);
        if (audio && audio->size() <= 60 * 16000)
            answer.audio.swap(*audio);
        reviews.push_back(std::move(answer));
        if (turn + 1 == lineCount()) {
            // Leave the last reply visible before switching to the summary.
            turnStage = Revealed;
            advanceAt = GetTickCount64() + 1500;
            status = L"Reply complete.";
            sync();
            return;
        }
    }
    advanceTurn();
}

void advanceTurn() {
    bool me = mine();
    turnStage = Waiting;
    if (turn + 1 == int(unit().lines.size())) {
        running = false;
        finished = true;
        paused = false;
        advanceAt = 0;
        mark = rounded(average(scores));
        personal = max(mark, bestTenths());
        save(bestKey() + L".Tenths", personal);
        scoredAt = GetTickCount64();
        showingScore = expanded = true;
        SetScrollPos(get(ReviewChat), SB_VERT, 0, FALSE);
        SetScrollPos(get(ReviewScores), SB_VERT, 0, FALSE);
        status = wide(feedback(rounded(mark / 10.))) + L"    Best " + points(personal) +
                 L"    Skipped replies count as zero.";
    } else {
        ++turn;
        paused = false;
        advanceAt = GetTickCount64() + (me ? 1200 : 500);
        status = mine() ? L"Your turn is next. Wait for the microphone."
                        : L"Next   \u00b7   " + wide(names[roleOf(line())]);
    }
    sync();
}
