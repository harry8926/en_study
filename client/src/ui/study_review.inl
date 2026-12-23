// Study results, pronunciation details and replay links.
// Member definitions included inside App.

void showMistakes(const Mistakes &list, bool right = false) {
    wstring counts = language() == Language::Mandarin ? L"Character mistakes   " : L"Word mistakes   ";
    counts += num(int(list.words.size())) + L"      Pronunciation flags   ";
    counts += list.assessed ? num(int(list.phones.size())) : wstring(L"not assessed");
    append(counts, accent, 11, true, right);
    for (size_t i = 0; i < list.words.size(); ++i)
        append(list.words[i], amber, 11, false, right);
    for (size_t i = 0; i < list.phones.size(); ++i)
        append(list.phones[i], amber, 11, false, right);
    for (size_t i = 0; i < list.notes.size(); ++i)
        append(list.notes[i], muted, 10, false, right);
}

void appendOriginal(const Line &l, bool right = false) {
    append(L"Original    " + wide(l.text), ink, 12, true, right);
    appendReading(l, right);
}

void scrollReview(int start) {
    HWND box = get(Results);
    SendMessageW(box, EM_SETSEL, start, start);
    int target = int(SendMessageW(box, EM_LINEFROMCHAR, start, 0));
    int first = int(SendMessageW(box, EM_GETFIRSTVISIBLELINE, 0, 0));
    SendMessageW(box, EM_LINESCROLL, 0, target - first);
}

void appendReading(const Line &l, bool right = false) {
    if (!l.pinyin.empty())
        append(wide(l.pinyin), muted, 11, false, right);
}

void appendHeard(const Report &r, bool right = false) {
    append(r.heard.empty() ? L"No words recognized" : L"Recognized    " + wide(r.heard), ink, 12, false,
           right);
    if (!r.heardPhones.empty())
        append(L"Detected sounds (IPA estimate)    " + wide(r.heardPhones), muted, 10, false, right);
}

void studyResult(Outcome &out) {
    take = std::move(out.audio);
    last = std::move(out.report);
    review = true;
    clearText();
    SendMessageW(get(WordBox), CB_RESETCONTENT, 0, 0);
    append(scoreSummary(last.score, last.match, last.pronunciation, last.similarity), accent, 12, true);
    if (allLines()) {
        Mistakes issues;
        collect(issues, last, -1);
        if (english() && last.pronunciation < 0)
            append(L"Total uses word match. Pronunciation could not be aligned.", amber, 10);
        showMistakes(issues);
    }
    if (!last.source.empty())
        append(L"Reference    " + wide(last.source), muted, 10);
    if (!allLines())
        appendOriginal(line());
    else {
        wstring script;
        for (int i = 0; i < lineCount(); ++i) {
            if (i)
                script += L" ";
            script += wide(unit().lines[i].text);
        }
        append(L"Original    " + script, ink, 11, true);
    }
    appendHeard(last);
    if (!english()) {
        if (allLines() && language() == Language::Mandarin)
            for (int i = 0; i < lineCount(); ++i)
                appendReading(unit().lines[i]);
        status =
            L"Similarity compares audio with the reference. It does not grade individual sounds or tones.";
    }
    for (size_t i = 0; i < last.words.size(); ++i)
        item(WordBox, num(int(i) + 1) + L"  " + wide(last.words[i].text));
    SendMessageW(get(WordBox), CB_SETCURSEL, 0, 0);
    SendMessageW(get(Results), EM_SETSEL, 0, 0);
    SendMessageW(get(Results), WM_VSCROLL, SB_TOP, 0);
    if (english())
        status = L"Practice estimate. Accent, noise and alignment can affect the scores.";
    int policy = selected(StudyProgress), goal = selected(StudyGoal) + 1;
    if (allLines()) {
        status =
            L"Scroll for mistakes and your transcript. Show details opens individual line and sound scores.";
        return;
    }
    if (policy <= 0 || customStudy() || (english() && last.pronunciation < 0) ||
        GetForegroundWindow() != window)
        return;
    if (!Progression::advance(policy, last.score, goal * 10, turn, lineCount(), false)) {
        status = policy == Progression::PassScore && last.score < goal * 10
                     ? L"Goal " + num(goal) + L"/10. Record again to retry."
                     : wstring(L"Last sentence. Review your scores.");
        return;
    }
    int delay = selected(StudyDelay) + 1;
    studyNextAt = GetTickCount64() + delay * 1000;
    status = L"Next sentence in " + num(delay) + L" s. Press Esc to stay.";
}

void appendStudyDetails() {
    for (size_t k = 0; k < last.lineScores.size(); ++k) {
        int value = last.lineScores[k];
        append(num(int(k) + 1) + L".   " + (value < 0 ? wstring(L"Unaligned (0)") : num(value) + L"/100") +
                   L"    " + wide(unit().lines[k].text),
               value < 60 ? amber : ink, 11);
    }
    if (!last.words.empty())
        append(L"Select a word above to replay your attempt. Scores below 60 are cues for review.", muted,
               10);
    for (size_t j = 0; j < last.words.size(); ++j) {
        const Word &w = last.words[j];
        wostringstream heading;
        heading << wide(w.text) << L"      " << w.score() << L" / 100       " << fixed << setprecision(2)
                << w.phones.front().startMs / 1000. << L" \u2013 " << w.phones.back().endMs / 1000. << L" s";
        append(heading.str(), accent, 12, true);
        wstring details;
        for (size_t k = 0; k < w.phones.size(); ++k)
            details += L"/" + wide(w.phones[k].ipa) + L"/  " + num(w.phones[k].score()) + L"      ";
        append(details);
    }
}

void toggleDetails() {
    if (detailRun) {
        // Remove only the appended details, preserving the formatted conversation.
        HWND box = get(Results);
        SendMessageW(box, EM_SETSEL, runs[detailRun].start, -1);
        SendMessageW(box, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>(L""));
        runs.resize(detailRun);
        detailRun = 0;
        scrollReview(summaryStart);
    } else {
        Mistakes list;
        if (study)
            collect(list, last, -1);
        else
            for (size_t i = 0; i < reviews.size(); ++i) {
                const Attempt &answer = reviews[i];
                collect(list, answer.report, answer.index, answer.skipped);
            }
        detailRun = runs.size();
        if (!allLines())
            showMistakes(list);
        else
            append(L"Sentence and sound scores", accent, 12, true);
        if (study)
            appendStudyDetails();
        scrollReview(runs[detailRun].start);
    }
    sync();
}
