// Prepare models and dispatch recording, scoring and playback.
// Member definitions included inside App.

void prepareModels() {
    if (job != Task::None || running || editing || room.visible || onLicense || picking ||
        !checked(EnablePrepare) || catalog)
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
    Line initial = unit().lines[first];
    useImported(initial, first);
    int speaker = speakerId(initial);
    bool ahead = checked(GenerateAhead);
    float speed = number(Speed, SPEED_MIN_PERCENT, SPEED_MAX_PERCENT) / 100.f;
    int policy = selected(AudioSource);
    control.reset();
    preparePercent = PREPARE_PERCENT_STARTED;
    status = uiText(IDS_LOADING_SPEECH_RECOGNITION);
    work.start([this, lang, speaker, initial, ahead, speed, policy]() -> Outcome {
        speech->prepareRecognizer(lang);
        if (control.cancel)
            return Outcome();
        preparePercent = lang == Language::English ? PREPARE_PERCENT_ENGLISH_RECOGNITION
            : PREPARE_PERCENT_OTHER_RECOGNITION;
        speech->prepareVoice(speaker, lang);
        if (lang == Language::English && !control.cancel) {
            preparePercent = PREPARE_PERCENT_VOICE;
            speech->preparePronunciation();
        }
        if (ahead && !control.cancel) {
            preparePercent = PREPARE_PERCENT_PRONUNCIATION;
            speech->cachedExample(initial, speaker, speed, lang, policy);
        }
        preparePercent = PREPARE_PERCENT_DONE;
        return Outcome();
    });
    job = Task::PrepareModels;
    sync();
}

// Only the audio device runs concurrently with synthesis. The local worker
// joins before scoring, changing voices or handing the engine back to the UI.
void prefetch(Worker<int> &worker, const Line &next, float speed, Language::Value lang, int policy) {
    if (next.text.empty() || control.cancel)
        return;
    try {
        worker.start([this, next, speed, lang, policy]() -> int {
            if (!control.cancel)
                speech->cachedExample(next, next.voice, speed, lang, policy);
            return 0;
        });
    } catch (const std::exception &) {
        // A missing worker is a cache miss. Normal playback retries on demand.
    }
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
    bool ahead = checked(GenerateAhead);
    Line upcoming;
    if (ahead && !whole && (task == Task::Sample || task == Task::Bot || task == Task::Record)) {
        for (int i = turn + 1; i < lineCount(); ++i) {
            const Line &candidate = unit().lines[i];
            if (!study && roleOf(candidate) == selected(Role))
                continue;
            upcoming = candidate;
            useImported(upcoming, i);
            upcoming.voice = speakerId(candidate);
            break;
        }
    }
    Mode::Value evaluation = mode();
    int speaker = speakerId(line());
    float speed = number(Speed, SPEED_MIN_PERCENT, SPEED_MAX_PERCENT) / 100.f;
    int volume = task == Task::Playback ? VOLUME_MAX_PERCENT : number(Volume, 0, VOLUME_MAX_PERCENT);
    int limit = study                  ? studySeconds()
                : selected(Timer) == 0 ? autoSeconds(target)
                : selected(Timer) == 1 ? number(Seconds, 1, REPLY_TIME_MAX_SECONDS)
                                       : 0;
    status = task == Task::Record ? uiText(IDS_OPENING_MICROPHONE) : uiText(IDS_PREPARING_AUDIO);
    work.start([this, task, target, entry, policy, clip, single, lang, evaluation, speaker, speed, volume,
                limit, whole, script, voices, ahead, upcoming]() mutable -> Outcome {
        Outcome out;
        if (task == Task::Probe) {
            out.audio = Microphone().capture(control, MICROPHONE_TEST_SECONDS, false);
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
            } else {
                Worker<int> producer;
                prefetch(producer, upcoming, speed, lang, policy);
                out.audio =
                    Microphone().capture(control, limit, !whole && (single || evaluation == Mode::Advanced));
            }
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
                clip = ahead ? speech->cachedExample(script[i], voices[i], speed, lang, policy)
                             : speech->example(script[i], voices[i], speed, lang, policy);
                Worker<int> producer;
                if (ahead && i + 1 < script.size())
                    prefetch(producer, script[i + 1], speed, lang, policy);
                control.exampleLine = int(i) + 1;
                play(clip, volume, control);
            }
        } else {
            if (task != Task::Playback)
                clip = ahead ? speech->cachedExample(entry, speaker, speed, lang, policy)
                             : speech->example(entry, speaker, speed, lang, policy);
            Worker<int> producer;
            prefetch(producer, upcoming, speed, lang, policy);
            if (!control.cancel)
                play(clip, volume, control);
        }
        return out;
    });
    job = task;
    sync();
}
