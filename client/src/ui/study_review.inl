// Study results, pronunciation details and replay links.
// Member definitions included inside App.

void showMistakes(const Mistakes &list, bool right = false) {
    wstring counts = language() == Language::Mandarin ? uiText(IDS_CHARACTER_MISTAKES_LABEL)
        : uiText(IDS_WORD_MISTAKES_LABEL);
    counts += num(int(list.words.size())) + uiText(IDS_SUMMARY_PRONUNCIATION_FLAGS);
    counts += list.assessed ? num(int(list.phones.size())) : wstring(uiText(IDS_NOT_ASSESSED));
    append(counts, accent, UI_RESULT_FONT_POINTS, true, right);
    for (size_t i = 0; i < list.words.size(); ++i)
        append(list.words[i], amber, UI_RESULT_FONT_POINTS, false, right);
    for (size_t i = 0; i < list.phones.size(); ++i)
        append(list.phones[i], amber, UI_RESULT_FONT_POINTS, false, right);
    for (size_t i = 0; i < list.notes.size(); ++i)
        append(list.notes[i], muted, UI_RESULT_SMALL_FONT_POINTS, false, right);
}

void appendOriginal(const Line &l, bool right = false) {
    append(uiText(IDS_ORIGINAL_LABEL) + wide(l.text), ink, UI_RESULT_HEADING_FONT_POINTS, true, right);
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
        append(wide(l.pinyin), muted, UI_RESULT_FONT_POINTS, false, right);
}

void appendHeard(const Report &r, bool right = false) {
    append(r.heard.empty() ? uiText(IDS_NO_WORDS_RECOGNIZED) : uiText(IDS_RECOGNIZED_LABEL) + wide(r.heard),
           ink, UI_RESULT_HEADING_FONT_POINTS, false,
           right);
    if (!r.heardPhones.empty())
        append(uiText(IDS_DETECTED_SOUNDS_LABEL) + wide(r.heardPhones), muted, UI_RESULT_SMALL_FONT_POINTS,
               false, right);
}

void studyResult(Outcome &out) {
    take = std::move(out.audio);
    last = std::move(out.report);
    review = true;
    clearText();
    SendMessageW(get(WordBox), CB_RESETCONTENT, 0, 0);
    append(scoreSummary(last.score, last.match, last.pronunciation, last.similarity), accent,
           UI_RESULT_HEADING_FONT_POINTS, true);
    if (allLines()) {
        Mistakes issues;
        collect(issues, last, -1);
        if (english() && last.pronunciation < 0)
            append(uiText(IDS_TOTAL_USES_WORD_MATCH), amber, UI_RESULT_SMALL_FONT_POINTS);
        showMistakes(issues);
    }
    if (!last.source.empty())
        append(uiText(IDS_REFERENCE_LABEL) + wide(last.source), muted, UI_RESULT_SMALL_FONT_POINTS);
    if (!allLines())
        appendOriginal(line());
    else {
        wstring script;
        for (int i = 0; i < lineCount(); ++i) {
            if (i)
                script += L" ";
            script += wide(unit().lines[i].text);
        }
        append(uiText(IDS_ORIGINAL_LABEL) + script, ink, UI_RESULT_FONT_POINTS, true);
    }
    appendHeard(last);
    if (!english()) {
        if (allLines() && language() == Language::Mandarin)
            for (int i = 0; i < lineCount(); ++i)
                appendReading(unit().lines[i]);
        status =
            uiText(IDS_SIMILARITY_HINT);
    }
    for (size_t i = 0; i < last.words.size(); ++i)
        item(WordBox, num(int(i) + 1) + L"  " + wide(last.words[i].text));
    SendMessageW(get(WordBox), CB_SETCURSEL, 0, 0);
    SendMessageW(get(Results), EM_SETSEL, 0, 0);
    SendMessageW(get(Results), WM_VSCROLL, SB_TOP, 0);
    if (english())
        status = uiText(IDS_PRACTICE_ESTIMATE_HINT);
    int policy = selected(StudyProgress), goal = selected(StudyGoal) + 1;
    if (allLines()) {
        status =
            uiText(IDS_SCROLL_FOR_MISTAKES_HINT);
        return;
    }
    if (policy <= 0 || customStudy() || (english() && last.pronunciation < 0) ||
        GetForegroundWindow() != window)
        return;
    if (!Progression::advance(policy, last.score, goal * MARKS_PER_POINT, turn, lineCount(), false)) {
        status = policy == Progression::PassScore && last.score < goal * MARKS_PER_POINT
                     ? uiText(IDS_GOAL_LABEL) + num(goal) + uiText(IDS_RECORD_AGAIN_FOR_GOAL)
                     : wstring(uiText(IDS_LAST_SENTENCE));
        return;
    }
    int delay = selected(StudyDelay) + 1;
    studyNextAt = GetTickCount64() + delay * MS_PER_SECOND;
    status = uiText(IDS_NEXT_SENTENCE_IN) + num(delay) + uiText(IDS_PRESS_ESC_TO_STAY);
}

void appendStudyDetails() {
    for (size_t k = 0; k < last.lineScores.size(); ++k) {
        int value = last.lineScores[k];
        append(num(int(k) + 1) + L".   " + (value < 0 ? wstring(uiText(IDS_UNALIGNED_WORD)) : num(value) + L"/100") +
                   L"    " + wide(unit().lines[k].text),
               value < SOUND_PASS_SCORE ? amber : ink, UI_RESULT_FONT_POINTS);
    }
    if (!last.words.empty())
        append(uiText(IDS_SELECT_WORD_HINT), muted,
               UI_RESULT_SMALL_FONT_POINTS);
    for (size_t j = 0; j < last.words.size(); ++j) {
        const Word &w = last.words[j];
        wostringstream heading;
        heading << wide(w.text) << L"      " << w.score() << L" / 100       " << fixed << setprecision(2)
                << w.phones.front().startMs / double(MS_PER_SECOND) << L" \u2013 " << w.phones.back().endMs / double(MS_PER_SECOND) << L" s";
        append(heading.str(), accent, UI_RESULT_HEADING_FONT_POINTS, true);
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
            append(uiText(IDS_SENTENCE_AND_SOUND_SCORES), accent, UI_RESULT_HEADING_FONT_POINTS, true);
        if (study)
            appendStudyDetails();
        scrollReview(runs[detailRun].start);
    }
    sync();
}
