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
        status = L"Stopping\u2026";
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
            turnStage == Revealed ? L"Paused. Resume to continue." : L"Paused. Resume to restart this line.";
    }
    if (what == After::Stop) {
        if (running) {
            reset();
            return;
        }
        status = L"Stopped.";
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
        if (finished && GetTickCount64() - scoredAt < 1100)
            InvalidateRect(get(ReviewScores), nullptr, FALSE);
        return;
    }
    if (job == Task::PrepareModels && !work.ready()) {
        int progress = preparePercent.load();
        wstring message = control.cancel  ? L"Stopping preparation..."
                          : progress < 35 ? L"Loading speech recognition..."
                          : progress < 65 ? L"Loading the selected voice..."
                                          : progress < 90 ? L"Loading English pronunciation..." : L"Generating first example...";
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
            status = control.submit ? L"Submitting\u2026"
                                    : L"\u25cf  Listening    \u00b7    " +
                                          (left ? num(left) + L" s remaining" : L"Submit when ready");
        }
        if (p == Phase::Scoring) {
            if (allLines() && scoreReady) {
                scoreReady = false;
                studyResult(preview);
                sync();
            }
            status = review && allLines() ? L"Scores ready. Comparing reference audio..."
                                          : L"Evaluating your reply on this computer...";
        }
        if (job == Task::Probe)
            status = L"Speak for three seconds to check the microphone...";
        if (p == Phase::Playing)
            status = job == Task::Bot ? wide(names[roleOf(line())]) + L" is speaking\u2026"
                                      : L"Playing audio\u2026";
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
            status = L"Playback finished.";
        bool canSubmit = job == Task::Record && p == Phase::Listening && !control.submit;
        caption(MainAction, canSubmit                  ? L"Submit reply"
                            : study && !control.submit ? L"Stop"
                                                       : L"Working\u2026");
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
            status = L"Ready. Speech models are loaded for practice.";
        else if (done == Task::Probe) {
            status = silentTake(out.audio)
                         ? L"No sound detected. Check your input device and microphone volume."
                         : L"Microphone picked up sound. Try again.";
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
            status = L"No speech detected. Check your microphone or speak closer and try again.";
        } else if (done == Task::Record && allLines() && review && take.empty()) {
            // Keep the user's scroll position while the last measurement arrives.
            take.swap(out.audio);
            last = std::move(out.report);
            status = last.similarity >= 0 ? wide(last.source) + L" similarity   " + points(last.similarity) +
                                                L"     Show details for sentence scores."
                                          : L"Reference comparison unavailable. Scores are ready.";
        } else if (done == Task::Record)
            studyResult(out);
        else
            status = L"Ready to practice.";
    } catch (const exception &e) {
        paused = running;
        status = wide(e.what());
    }
    sync();
}
