// Study and Conversation panels and audio activity.
// Member definitions included inside App.

void paintLesson(HDC dc) {
    int x = left, w = span(), top = panel(), n = lineCount();
    if (catalog) {
        label(dc, x, UI_CATALOG_CAPTION_TOP, w, UI_CATALOG_CAPTION_HEIGHT,
              study ? uiText(IDS_STUDY_FAMILY_ALBUM) : uiText(IDS_CONVERSATION_HEADING), smallFont, accent);
        label(dc, x, UI_CATALOG_TITLE_TOP, w, UI_CATALOG_TITLE_HEIGHT,
              grade ? uiText(IDS_GRADE_NUMBER) + num(grade) + uiText(IDS_CHOOSE_A_UNIT)
                  : wstring(uiText(IDS_CHOOSE_A_GRADE)), title,
              ink);
        label(dc, x, UI_CATALOG_HELP_TOP, w, UI_CATALOG_HELP_HEIGHT,
              grade   ? uiText(IDS_SELECT_STORY_HINT)
              : study ? uiText(IDS_STUDY_GRADES_HINT)
                      : uiText(IDS_CONVERSATION_GRADES_HINT),
              normal, muted);
        return;
    }
    label(dc, x, UI_LESSON_CAPTION_TOP, w, UI_LESSON_CAPTION_HEIGHT,
          customStudy() ? wstring(uiText(IDS_STUDY_CUSTOM))
                        : (study ? wstring() : wstring(uiText(IDS_CONVERSATION_TITLE)))
                            + uiText(IDS_GRADE_HEADING) + num(grade) + uiText(IDS_UNIT_NUMBER_HEADING) +
                              num(selected(UnitBox) + 1),
          smallFont, accent);
    label(dc, x, UI_LESSON_TITLE_TOP,
          w - (silentReview() ? UI_REVIEW_TITLE_SIDE_SPACE
               : study        ? UI_STUDY_TITLE_SIDE_SPACE
               : finished     ? UI_FINISHED_TITLE_SIDE_SPACE
               : running      ? UI_RUNNING_TITLE_SIDE_SPACE
                              : 0),
          UI_LESSON_TITLE_HEIGHT, wide(unit().title), title, ink);
    if (silentReview() || (!study && finished)) {
        int chat = chatWidth();
        box(dc, x, UI_PANEL_TOP, chat, height - UI_REVIEW_PANEL_HEIGHT_MARGIN, UI_PANEL_CORNER, surface);
        if (silentReview() || showingScore)
            box(dc, x + chat + UI_REVIEW_PANE_GAP, UI_PANEL_TOP, w - chat - UI_REVIEW_PANE_GAP,
                height - UI_REVIEW_PANEL_HEIGHT_MARGIN, UI_PANEL_CORNER, surface);
        label(dc, x, height - UI_STATUS_TEXT_BOTTOM, w, UI_STATUS_TEXT_HEIGHT, status, normal, muted, true);
        return;
    }
    {
        box(dc, x, UI_PANEL_TOP, w, UI_SENTENCE_CARD_HEIGHT, UI_SENTENCE_CARD_CORNER, blend(primaryFill, navy, UI_SENTENCE_CARD_DARKEN_PERCENT), true);
        wstring heading =
            allLines() ? uiText(IDS_LINE_NUMBER) + num(turn + 1) + L" / " + num(n) + L"    "
                + wide(names[roleOf(line())])
            : study    ? uiText(IDS_READ_ALOUD_TITLE) + wide(names[roleOf(line())])
            : finished ? uiText(IDS_SESSION_COMPLETE)
            : !running ? (grade == GradeCount ? uiText(IDS_FAMILY_ALBUM_TITLE)
                          : uiText(IDS_CONVERSATION_TITLE)) + num(n) + uiText(IDS_LINES_HEADING)
            : mine()   ? learnerName() + uiText(IDS_YOUR_TURN_HEADING)
                       : wide(names[roleOf(line())]);
        int inset = UI_SENTENCE_CARD_PADDING;
        if (running) {
            label(dc, x + UI_SENTENCE_CARD_NUMBER_LEFT, UI_SENTENCE_CARD_HEADING_TOP,
                  UI_SENTENCE_CARD_NUMBER_WIDTH, UI_SENTENCE_CARD_NUMBER_HEIGHT, num(turn + 1), brand, white);
            inset = UI_SENTENCE_CARD_LEFT_AFTER_NUMBER;
        }
        if (study || running) {
            drawLineSpeaker(dc, line(), px(x + inset), px(UI_SENTENCE_CARD_AVATAR_TOP),
                            px(UI_SENTENCE_CARD_AVATAR_SIZE));
            inset += UI_SENTENCE_CARD_AVATAR_SPACE;
        }
        label(dc, x + inset, UI_SENTENCE_CARD_HEADING_TOP,
              w - (allLines() ? UI_SENTENCE_CARD_LINE_BUTTONS_SPACE : UI_SENTENCE_CARD_RIGHT_SPACE) - inset,
              UI_SENTENCE_CARD_HEADING_HEIGHT, heading, bold,
              blend(white, gradient, UI_SENTENCE_CARD_HEADING_PERCENT));
        wstring prompt;
        if (showScript())
            prompt = wide(line().text);
        else if (!study && !running)
            prompt = wide(unit().summary);
        if (!finished && showScript() && (study || language() == Language::Mandarin)) {
            label(dc, x + UI_SENTENCE_CARD_PADDING, UI_SENTENCE_TEXT_TOP, w - UI_SENTENCE_TEXT_SIDE_SPACE,
                  UI_SENTENCE_TEXT_HEIGHT, prompt, w >= UI_LARGE_SENTENCE_MIN_WIDTH ? large : bold, white, true);
            label(dc, x + UI_SENTENCE_CARD_PADDING, UI_SENTENCE_GUIDE_TOP, w - UI_SENTENCE_TEXT_SIDE_SPACE,
                  UI_SENTENCE_GUIDE_HEIGHT, study ? ipaGuide : wide(line().pinyin), normal, white, true);
        } else if (!prompt.empty())
            label(dc, x + UI_SENTENCE_CARD_PADDING, UI_PROMPT_TEXT_TOP, w - UI_PROMPT_TEXT_SIDE_SPACE,
                  UI_PROMPT_TEXT_HEIGHT, prompt, large, white, true);
        int count = job != Task::None && control.audioActive() ? (prompt.empty() ? SOUND_WAVE_BAR_COUNT
            : SOUND_WAVE_BARS_BESIDE_TEXT) : 0;
        for (int i = 0; i < count; i++) {
            int a = UI_SOUND_WAVE_MIN_HALF_HEIGHT + bars[SOUND_WAVE_BAR_COUNT - count + i] / SOUND_WAVE_LEVEL_DIVISOR;
            box(dc, (prompt.empty() ? x + UI_SOUND_WAVE_LEFT : x + w - UI_SOUND_WAVE_RIGHT)
                + UI_SOUND_WAVE_BAR_SPACING * i, UI_SOUND_WAVE_CENTER_TOP - a, UI_SOUND_WAVE_BAR_WIDTH, 2 * a, 2,
                blend(white, gradient, UI_SOUND_WAVE_COLOR_PERCENT));
        }
        for (int i = 0; i < n; i++) {
            int step = (w - UI_PROGRESS_BAR_SIDE_SPACE) / n;
            box(dc, x + UI_SENTENCE_CARD_PADDING + i * step, UI_PROGRESS_BAR_TOP, step - UI_PROGRESS_BAR_GAP, UI_PROGRESS_BAR_HEIGHT, 2,
                i <= turn && !preparing() ? UI_PROGRESS_BAR_DONE_COLOR
                    : blend(gradient, white, UI_PROGRESS_BAR_TODO_PERCENT));
        }
    }
    if (running || IsWindowVisible(get(Results))) {
        box(dc, x, top, w, height - top - UI_LESSON_PANEL_BOTTOM_SPACE, UI_PANEL_CORNER,
            GetFocus() == get(Results) ? accent : outline);
        box(dc, x + UI_FOCUS_FRAME, top + UI_FOCUS_FRAME, w - 2 * UI_FOCUS_FRAME,
            height - top - UI_LESSON_PANEL_BOTTOM_SPACE - 2 * UI_FOCUS_FRAME,
            UI_PANEL_CORNER - UI_FOCUS_FRAME, surface);
        if (running && showingScore)
            box(dc, x + chatWidth(), top + UI_TRANSCRIPT_OFFSET, 2,
                height - top - UI_TRANSCRIPT_BOTTOM_SPACE, 1, outline);
    } else
        box(dc, x, top, w, height - top - UI_LESSON_PANEL_BOTTOM_SPACE, UI_PANEL_CORNER, surface);
    if (study) {
        label(dc, x + UI_STUDY_PANEL_TITLE_LEFT, top + UI_STUDY_PANEL_TITLE_OFFSET,
              w - (review ? UI_SCORES_TITLE_SIDE_SPACE : UI_STUDY_PANEL_TITLE_SIDE_SPACE),
              UI_STUDY_PANEL_TITLE_HEIGHT,
              review          ? uiText(IDS_YOUR_SCORES)
              : customStudy() ? uiText(IDS_SENTENCE_AND_PRONUNCIATION)
              : allLines()    ? uiText(IDS_PRACTICE_ALL_SENTENCES)
                              : uiText(IDS_PRACTICE_THIS_LINE),
              brand, ink);
    } else if (preparing()) {
        label(dc, x + UI_SETUP_LEFT, top + UI_SETUP_TITLE_OFFSET, w - UI_SETUP_TITLE_SIDE_SPACE,
              UI_SETUP_TITLE_HEIGHT, uiText(IDS_SET_UP_YOUR_CONVERSATION), brand, ink);
        label(dc, x + UI_SETUP_LEFT, top + UI_SETUP_LABEL_OFFSET, UI_SETUP_ROLE_LABEL_WIDTH,
              UI_SETUP_LABEL_HEIGHT, uiText(IDS_YOUR_ROLE), bold, muted);
        label(dc, x + UI_SETUP_EVALUATION_LEFT, top + UI_SETUP_LABEL_OFFSET,
              UI_SETUP_EVALUATION_LABEL_WIDTH, UI_SETUP_LABEL_HEIGHT, uiText(IDS_EVALUATION), bold, muted);
        if (!english())
            label(dc, x + UI_SETUP_EVALUATION_LEFT, top + UI_SETUP_EVALUATION_OFFSET,
                  w - UI_SETUP_EVALUATION_LEFT - UI_SETUP_EVALUATION_RIGHT, UI_SETUP_EVALUATION_HEIGHT,
                  language() == Language::Russian ? uiText(IDS_WORD_MATCH_SOUND)
                      : uiText(IDS_CHARACTER_MATCH_SOUND), bold,
                  accent);
        label(dc, x + UI_SETUP_LEFT, top + UI_SETUP_HELP_OFFSET, w - UI_SETUP_HELP_SIDE_SPACE, UI_SETUP_HELP_HEIGHT,
              uiText(IDS_MICROPHONE_ON_YOUR_TURNS),
              normal, muted, true);
        if (height > UI_SETUP_NOTE_MIN_PAGE_HEIGHT && mode() == Mode::Advanced)
            label(dc, x + UI_SETUP_LEFT, top + UI_SETUP_NOTE_OFFSET, w - UI_SETUP_HELP_SIDE_SPACE,
                  UI_SETUP_NOTE_HEIGHT, uiText(IDS_ADVANCED_SCORING_LIMIT),
                  normal, accent, true);
    }
    label(dc, x, height - UI_STATUS_TEXT_BOTTOM, w, UI_STATUS_TEXT_HEIGHT, status, normal, muted, true);
}
