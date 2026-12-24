// Study and Conversation panels and audio activity.
// Member definitions included inside App.

void paintLesson(HDC dc) {
    int x = left, w = span(), top = panel(), n = lineCount();
    if (catalog) {
        label(dc, x, 23, w, 24, study ? L"STUDY    /    FAMILY ALBUM" : L"CONVERSATION", smallFont, accent);
        label(dc, x, 47, w, 40,
              grade ? L"Grade " + num(grade) + L"   /   Choose a unit" : wstring(L"Choose a grade"), title,
              ink);
        label(dc, x, 87, w, 25,
              grade   ? L"Select a story below or use the numbered units on the left."
              : study ? L"Start with two sentences and progress to the complete story."
                      : L"Start with short greetings and progress to the complete family stories.",
              normal, muted);
        return;
    }
    label(dc, x, 19, w, 23,
          customStudy() ? wstring(L"STUDY    /    CUSTOM")
                        : (study ? wstring() : wstring(L"CONVERSATION    /    ")) + L"GRADE " + num(grade) + L"    /    UNIT 0" +
                              num(selected(UnitBox) + 1),
          smallFont, accent);
    label(dc, x, 42,
          w - (silentReview() ? 310
               : study        ? 263
               : finished     ? 344
               : running      ? 194
                              : 0),
          40, wide(unit().title), title, ink);
    if (silentReview() || (!study && finished)) {
        int chat = chatWidth();
        box(dc, x, 100, chat, height - 228, 18, surface);
        if (silentReview() || showingScore)
            box(dc, x + chat + 14, 100, w - chat - 14, height - 228, 18, surface);
        label(dc, x, height - 115, w, 44, status, normal, muted, true);
        return;
    }
    {
        box(dc, x, 100, w, 168, 20, blend(primaryFill, navy, 23), true);
        wstring heading =
            allLines() ? L"Line " + num(turn + 1) + L" / " + num(n) + L"    " + wide(names[roleOf(line())])
            : study    ? L"READ ALOUD    /    " + wide(names[roleOf(line())])
            : finished ? L"SESSION COMPLETE"
            : !running ? (grade == GradeCount ? L"FAMILY ALBUM    /    " : L"CONVERSATION    /    ") + num(n) + L" LINES"
            : mine()   ? learnerName() + L"    /    YOUR TURN"
                       : wide(names[roleOf(line())]);
        int inset = 26;
        if (running) {
            label(dc, x + 20, 111, 42, 30, num(turn + 1), brand, white);
            inset = 64;
        }
        if (study || running) {
            drawLineSpeaker(dc, line(), px(x + inset), px(106), px(37));
            inset += 47;
        }
        label(dc, x + inset, 111, w - (allLines() ? 290 : 30) - inset, 28, heading, bold,
              blend(white, gradient, 16));
        wstring prompt;
        if (showScript())
            prompt = wide(line().text);
        else if (!study && !running)
            prompt = wide(unit().summary);
        if (!finished && showScript() && (study || language() == Language::Mandarin)) {
            label(dc, x + 26, 144, w - 182, 52, prompt, w >= 749 ? large : bold, white, true);
            label(dc, x + 26, 196, w - 182, 41, study ? ipaGuide : wide(line().pinyin), normal, white, true);
        } else if (!prompt.empty())
            label(dc, x + 26, 155, w - 200, 76, prompt, large, white, true);
        int count = job != Task::None && control.audioActive() ? (prompt.empty() ? 36 : 19) : 0;
        for (int i = 0; i < count; i++) {
            int a = 4 + bars[36 - count + i] / 4;
            box(dc, (prompt.empty() ? x + 30 : x + w - 159) + 7 * i, 181 - a, 4, 2 * a, 2,
                blend(white, gradient, 24));
        }
        for (int i = 0; i < n; i++) {
            int step = (w - 48) / n;
            box(dc, x + 26 + i * step, 238, step - 5, 5, 2,
                i <= turn && !preparing() ? RGB(255, 218, 122) : blend(gradient, white, 38));
        }
    }
    if (running || IsWindowVisible(get(Results))) {
        box(dc, x, top, w, height - top - 128, 18, GetFocus() == get(Results) ? accent : outline);
        box(dc, x + 2, top + 2, w - 4, height - top - 132, 16, surface);
        if (running && showingScore)
            box(dc, x + chatWidth(), top + 12, 2, height - top - 152, 1, outline);
    } else
        box(dc, x, top, w, height - top - 128, 18, surface);
    if (study) {
        label(dc, x + 22, top + 9, w - (review ? 330 : 180), 34,
              review          ? L"Your scores"
              : customStudy() ? L"Sentence and pronunciation"
              : allLines()    ? L"Practice all sentences"
                              : L"Practice this line",
              brand, ink);
    } else if (preparing()) {
        label(dc, x + 26, top + 15, w - 56, 35, L"Set up your conversation", brand, ink);
        label(dc, x + 26, top + 65, 190, 25, L"Your role", bold, muted);
        label(dc, x + 334, top + 65, 235, 25, L"Evaluation", bold, muted);
        if (!english())
            label(dc, x + 334, top + 94, w - 354, 40,
                  language() == Language::Russian ? L"Word match + sound" : L"Character match + sound", bold,
                  accent);
        label(dc, x + 26, top + 149, w - 54, 60,
              L"The microphone opens on your turns. Wait for Listening, then speak. Submit your reply or "
              L"wait for the timer.",
              normal, muted, true);
        if (height > 702 && mode() == Mode::Advanced)
            label(dc, x + 26, top + 213, w - 54, 48, L"Advanced scoring analyzes up to 15 seconds per line.",
                  normal, accent, true);
    }
    label(dc, x, height - 115, w, 44, status, normal, muted, true);
}
