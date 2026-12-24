// Cancellation, timers and speech worker completion.
// Member definitions included inside App.

struct After {
    enum Value { None, Stop, Hold, Pass, Quit };
};

After::Value after;

void interrupt(After::Value what) {
    advanceAt = 0;
    if (job != Task::None) {
        after = what;
        control.cancel = true;
        status = uiText(IDS_STOPPING);
        sync();
        return;
    }
    after = After::None;
    control.reset();
    if (what == After::Quit) {
        DestroyWindow(window);
        return;
    }
    if (what == After::Pass) {
        if (turnStage == Revealed)
            advanceTurn();
        else
            complete(Report(), true);
        return;
    }
    if (what == After::Hold) {
        paused = true;
        status =
            turnStage == Revealed ? uiText(IDS_PAUSED) : uiText(IDS_PAUSED_RESTART_LINE);
    }
    if (what == After::Stop) {
        if (running) {
            reset();
            return;
        }
        status = uiText(IDS_STOPPED);
    }
    sync();
}

void tick() {
    roomMonitor();
    if (room.inside())
        roomClock();
    if (room.work.valid()) {
        roomTick();
        return;
    }
    if (!running && job == Task::None && GetTickCount64() >= nextCheck) {
        checkLicense();
        sync();
    }
    if (job == Task::None) {
        if (studyNextAt && GetTickCount64() >= studyNextAt) {
            studyNextAt = 0;
            if (study && !catalog && !editing && !room.visible && !onLicense && !picking && review &&
                !running && GetForegroundWindow() == window && turn + 1 < lineCount()) {
                SendMessageW(get(LineBox), CB_SETCURSEL, turn + 1, 0);
                reset();
            }
        }
        if (advanceAt && GetTickCount64() >= advanceAt)
            beginTurn();
        if (finished && GetTickCount64() - scoredAt < SCORE_REDRAW_MS)
            InvalidateRect(get(ReviewScores), nullptr, FALSE);
        return;
    }
    if (job == Task::PrepareModels && !work.ready()) {
        int progress = preparePercent.load();
        wstring message = control.cancel  ? uiText(IDS_STOPPING_PREPARATION)
                          : progress < PREPARE_PERCENT_ENGLISH_RECOGNITION ? uiText(IDS_LOADING_SPEECH_RECOGNITION)
                          : progress < PREPARE_PERCENT_VOICE ? uiText(IDS_LOADING_THE_SELECTED_VOICE)
                                          : progress < PREPARE_PERCENT_PRONUNCIATION
                                              ? uiText(IDS_LOADING_ENGLISH_PRONUNCIATION)
                                              : uiText(IDS_GENERATING_FIRST_EXAMPLE);
        if (message != status) {
            status = message;
            InvalidateRect(window, NULL, FALSE);
            InvalidateRect(get(Prepare), NULL, FALSE);
        }
        return;
    }
    if (!work.ready()) {
        if (control.cancel)
            return;
        auto p = control.phase.load();
        if (p == Phase::Listening) {
            int left = control.seconds.load();
            status = control.submit ? uiText(IDS_SUBMITTING)
                                    : uiText(IDS_LISTENING_WITH_DOT) +
                                          (left ? num(left) + uiText(IDS_SECONDS_REMAINING_SUFFIX)
                                           : uiText(IDS_SUBMIT_WHEN_READY));
        }
        if (p == Phase::Scoring) {
            if (allLines() && scoreReady) {
                scoreReady = false;
                studyResult(preview);
                sync();
            }
            status = review && allLines() ? uiText(IDS_COMPARING_REFERENCE_AUDIO)
                                          : uiText(IDS_EVALUATING_YOUR_REPLY);
        }
        if (job == Task::Probe)
            status = uiText(IDS_SPEAK_TO_CHECK_MICROPHONE);
        if (p == Phase::Playing)
            status = job == Task::Bot ? wide(names[roleOf(line())]) + uiText(IDS_IS_SPEAKING_SUFFIX)
                                      : uiText(IDS_PLAYING_AUDIO);
        int playingLine = control.exampleLine.load();
        if (p == Phase::Playing && allLines() && job == Task::Sample && playingLine > 0 &&
            turn != playingLine - 1) {
            cueLine(playingLine - 1);
        }
        if (control.audioActive()) {
            rotate(bars.begin(), bars.begin() + 1, bars.end());
            bars.back() = control.level.load();
        }
        if (p == Phase::Finished)
            status = uiText(IDS_PLAYBACK_FINISHED);
        bool canSubmit = job == Task::Record && p == Phase::Listening && !control.submit;
        caption(MainAction, canSubmit                  ? uiText(IDS_SUBMIT_REPLY)
                            : study && !control.submit ? uiText(IDS_STOP)
                                                       : uiText(IDS_WORKING));
        enable(MainAction, canSubmit || (study && !control.submit));
        InvalidateRect(window, nullptr, FALSE);
        return;
    }
    Task::Value done = job;
    job = Task::None;
    if (allLines() && done != Task::Playback && done != Task::PrepareModels) {
        cueLine(0);
        SendMessageW(get(SentenceList), LB_SETCURSEL, 0, 0);
        SendMessageW(get(SentenceList), LB_SETTOPINDEX, 0, 0);
        InvalidateRect(get(SentenceList), NULL, FALSE);
    }
    if (after != After::None) {
        try {
            work.get();
        } catch (...) {
        }
        interrupt(after);
        return;
    }
    try {
        auto out = work.get();
        if (done == Task::PrepareModels)
            status = uiText(IDS_READY_MODELS_LOADED);
        else if (done == Task::Probe) {
            status = silentTake(out.audio)
                         ? uiText(IDS_NO_SOUND_FROM_MICROPHONE)
                         : uiText(IDS_MICROPHONE_WORKS);
        } else if (running)
            complete(out.report, done == Task::Record && out.audio.empty(), &out.audio);
        else if (done == Task::Record && out.audio.empty()) {
            silent = review = expanded = true;
            take.clear();
            last = Report();
            studyNextAt = 0;
            string original;
            for (int i = 0; i < (allLines() ? lineCount() : 1); ++i)
                original += (i ? " " : "") + (allLines() ? unit().lines[i] : line()).text;
            last.compare(original, "");
            SetScrollPos(get(ReviewChat), SB_VERT, 0, FALSE);
            SetScrollPos(get(ReviewScores), SB_VERT, 0, FALSE);
            status = uiText(IDS_NO_SPEECH_CHECK_MICROPHONE);
        } else if (done == Task::Record && allLines() && review && take.empty()) {
            // Keep the user's scroll position while the last measurement arrives.
            take.swap(out.audio);
            last = std::move(out.report);
            status = last.similarity >= 0 ? wide(last.source) + uiText(IDS_SIMILARITY_SUFFIX)
                + points(last.similarity) +
                                                uiText(IDS_SHOW_DETAILS_FOR_SCORES)
                                          : uiText(IDS_COMPARISON_UNAVAILABLE);
        } else if (done == Task::Record)
            studyResult(out);
        else
            status = uiText(IDS_READY_TO_PRACTICE);
    } catch (const exception &e) {
        paused = running;
        status = wide(e.what());
    }
    sync();
}
