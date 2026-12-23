// Prepare models and dispatch recording, scoring and playback.
// Member definitions included inside App.

void prepareModels() {
    if (job != Task::None || running || editing || room.visible || onLicense || picking ||
        !checked(EnablePrepare) || (study && catalog))
        return;
    checkLicense();
    if (picking || !entitlement.permits(language())) {
        sync();
        return;
    }
    Language::Value lang = language();
    // The first bot can use a different model from the learner.
    int first = study && !allLines() ? turn : 0;
    if (!study) {
        for (int i = 0; i < lineCount(); ++i)
            if (roleOf(unit().lines[i]) != selected(Role)) {
                first = i;
                break;
            }
    }
    int speaker = speakerId(unit().lines[first]);
    control.reset();
    preparePercent = 5;
    status = L"Loading speech recognition...";
    work.start([this, lang, speaker]() -> Outcome {
        speech->prepareRecognizer(lang);
        if (control.cancel)
            return Outcome();
        preparePercent = lang == Language::English ? 35 : 50;
        speech->prepareVoice(speaker, lang);
        if (lang == Language::English && !control.cancel) {
            preparePercent = 65;
            speech->preparePronunciation();
        }
        preparePercent = 100;
        return Outcome();
    });
    job = Task::PrepareModels;
    sync();
}

void begin(Task::Value task, Audio clip = Audio()) {
    if (job != Task::None)
        return;
    if (!running) {
        checkLicense();
        if (picking || !entitlement.permits(language())) {
            sync();
            return;
        }
    }
    scoreReady = false;
    control.reset();
    std::fill(bars.begin(), bars.end(), 0);
    advanceAt = 0;
    Line entry = line();
    if (!allLines())
        useImported(entry, turn);
    int policy = selected(AudioSource);
    auto target = entry.text;
    bool single = study;
    bool whole = allLines();
    if (whole && task != Task::Playback)
        cueLine(0);
    vector<Line> script;
    vector<int> voices;
    if (whole) {
        script.assign(unit().lines.begin(), unit().lines.begin() + lineCount());
        for (size_t i = 0; i < script.size(); ++i) {
            useImported(script[i], int(i));
            voices.push_back(speakerId(script[i]));
            script[i].voice = voices.back();
        }
    }
    Language::Value lang = language();
    Mode::Value evaluation = mode();
    int speaker = speakerId(line());
    float speed = number(Speed, 50, 150) / 100.f;
    int volume = task == Task::Playback ? 100 : number(Volume, 0, 100);
    int limit = study                  ? studySeconds()
                : selected(Timer) == 0 ? autoSeconds(target)
                : selected(Timer) == 1 ? number(Seconds, 1, 3600)
                                       : 0;
    status = task == Task::Record ? L"Opening microphone\u2026" : L"Preparing audio\u2026";
    work.start([this, task, target, entry, policy, clip, single, lang, evaluation, speaker, speed, volume,
                limit, whole, script, voices]() mutable -> Outcome {
        Outcome out;
        if (task == Task::Probe) {
            out.audio = Microphone().capture(control, 3, false);
            return out;
        }
        if (task == Task::Record) {
            Audio recorded;
            if (!whole)
                recorded = recordedExample(entry.reference, policy);
            else if (policy != Reference::Piper) {
                // Report invalid files before recording a whole unit.
                for (size_t i = 0; i < script.size() && !control.cancel; ++i)
                    recordedExample(script[i].reference, policy);
            }
            if (control.cancel)
                return out;
            if (!clip.empty()) {
                control.phase = Phase::Scoring;
                out.audio = std::move(clip);
            } else
                out.audio =
                    Microphone().capture(control, limit, !whole && (single || evaluation == Mode::Advanced));
            if (!control.cancel && single && silentTake(out.audio)) {
                out.audio.clear();
                return out;
            }
            if (!control.cancel && !out.audio.empty())
                out.report = whole
                                 ? speech->passage(script, out.audio, lang, policy, speed,
                                                   std::bind(&App::publishScore, this, std::placeholders::_1))
                                 : speech->evaluate(target, out.audio, evaluation, single, lang, &recorded,
                                                    speaker, speed);
        } else if (whole && task == Task::Sample) {
            for (size_t i = 0; i < script.size() && !control.cancel; ++i) {
                control.phase = Phase::Loading;
                clip = speech->example(script[i], voices[i], speed, lang, policy);
                control.exampleLine = int(i) + 1;
                play(clip, volume, control);
            }
        } else {
            if (task != Task::Playback)
                clip = speech->example(entry, speaker, speed, lang, policy);
            if (!control.cancel)
                play(clip, volume, control);
        }
        return out;
    });
    job = task;
    sync();
}
