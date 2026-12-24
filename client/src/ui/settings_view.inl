// Activation and settings panels.
// Member definitions included inside App.

void paintLicense(HDC dc) {
    int x = left, w = span();
    label(dc, x, UI_PAGE_CAPTION_TOP, w, UI_PAGE_CAPTION_HEIGHT, uiText(IDS_ENGLISH_PRACTICE_HEADING),
          smallFont, accent);
    label(dc, x, UI_PAGE_TITLE_TOP, w, UI_PAGE_TITLE_HEIGHT, uiText(IDS_OFFLINE_ACTIVATION), title, ink);
    box(dc, x, UI_PANEL_TOP, w, UI_LICENSE_PANEL_HEIGHT, UI_PANEL_CORNER, surface);
    label(dc, x + UI_PANEL_PADDING, UI_LICENSE_STATUS_TOP, w - 2 * UI_PANEL_PADDING,
          UI_LICENSE_STATUS_HEIGHT, licenseError.empty() ? entitlement.status() : uiText(IDS_LICENSE_UNAVAILABLE),
          large, ink);
    wstring info =
        !licenseError.empty()           ? uiText(IDS_LICENSE_PAGE_HINT)
        : entitlement.activated()       ? uiText(IDS_LICENSED_LABEL)
            + licensing::languageNames(entitlement.languages())
        : entitlement.protectedModels() ? uiText(IDS_MODELS_REQUIRE_LICENSE)
        : entitlement.allowed()         ? uiText(IDS_TRIAL_INCLUDES)
                                        : uiText(IDS_TRIAL_UNAVAILABLE);
    label(dc, x + UI_PANEL_PADDING, UI_LICENSE_DETAILS_TOP, w - 2 * UI_PANEL_PADDING,
          UI_LICENSE_DETAILS_HEIGHT, info, normal, muted);
    label(dc, x + UI_PANEL_PADDING, UI_LICENSE_ID_LABEL_TOP, w - 2 * UI_PANEL_PADDING,
          UI_LICENSE_ID_LABEL_HEIGHT, uiText(IDS_INSTALLATION_ID), bold, ink);
    field(dc, InstallId, x + UI_PANEL_PADDING, UI_LICENSE_ID_FIELD_TOP, w - UI_LICENSE_ID_FIELD_SIDE_SPACE,
          UI_LICENSE_ID_FIELD_HEIGHT);
    label(dc, x + UI_PANEL_PADDING, UI_LICENSE_HELP_TOP, w - 2 * UI_PANEL_PADDING, UI_LICENSE_HELP_HEIGHT,
          entitlement.protectedModels() ? uiText(IDS_MODEL_REQUEST_HINT)
          : entitlement.activated() ? uiText(IDS_ADD_LANGUAGE_HINT)
                                    : uiText(IDS_SEND_ID_HINT),
          normal, muted, true);
    label(dc, x, UI_LICENSE_MESSAGE_TOP, w, UI_LICENSE_MESSAGE_HEIGHT, licenseMessage, normal,
          entitlement.activated() ? accent : amber, true);
}

void paintSettings(HDC dc) {
    int x = left, w = span();
    label(dc, x, UI_PAGE_CAPTION_TOP, w, UI_PAGE_CAPTION_HEIGHT, uiText(IDS_PREFERENCES), smallFont, accent);
    label(dc, x, UI_PAGE_TITLE_TOP, w, UI_PAGE_TITLE_HEIGHT, uiText(IDS_SETTINGS), title, ink);
    label(dc, width - UI_THEME_LABEL_RIGHT, UI_THEME_LABEL_TOP, UI_THEME_LABEL_WIDTH, UI_THEME_LABEL_HEIGHT,
          uiText(IDS_THEME), bold, muted);
    const int third = UI_SETTINGS_COLUMN_WIDTH(w), columnWidth = third - UI_SETTINGS_COLUMN_GAP;
    const int column1 = x + UI_PANEL_PADDING, column2 = column1 + third, column3 = column2 + third;
    const int lift = voiceLift();
    box(dc, x, UI_PANEL_TOP, w, UI_PRACTICE_PANEL_HEIGHT, UI_PANEL_CORNER, surface);
    label(dc, column1, UI_PRACTICE_TITLE_TOP, w - 2 * UI_PANEL_PADDING, UI_SETTINGS_TITLE_HEIGHT,
          SETTINGS_SECTION, large, ink);
    label(dc, column1, UI_TIMER_LABEL_TOP, columnWidth, UI_LABEL_HEIGHT, uiText(IDS_REPLY_TIMER), bold, muted);
    label(dc, column2, UI_TIMER_LABEL_TOP, columnWidth, UI_LABEL_HEIGHT,
          third < UI_FIXED_TIME_LONG_LABEL_MIN_WIDTH ? uiText(IDS_REPLY_SECONDS_RANGE) : uiText(IDS_FIXED_TIME_RANGE),
          bold, muted);
    label(dc, column3, UI_TIMER_LABEL_TOP, third - 2, UI_LABEL_HEIGHT, uiText(IDS_PRONUNCIATION_GUIDE), bold, muted);
    field(dc, Seconds, column2, UI_TIMER_FIELD_TOP, UI_TEXT_BOX_WIDTH, UI_TEXT_BOX_HEIGHT);
    box(dc, x, UI_VOICES_PANEL_TOP, w, UI_VOICES_PANEL_HEIGHT - lift, UI_PANEL_CORNER, surface);
    label(dc, column1, UI_VOICES_TITLE_TOP, UI_VOICES_NOTE_LEFT - UI_PANEL_PADDING - UI_VOICES_TITLE_GAP,
          UI_SETTINGS_TITLE_HEIGHT,
          english() ? uiText(IDS_PIPER_VOICES) : uiText(IDS_SPEECH_VOICES), large, ink);
    if (english())
        label(dc, x + UI_VOICES_NOTE_LEFT, UI_VOICES_NOTE_TOP, w - UI_VOICES_NOTE_LEFT - UI_PANEL_PADDING,
              UI_VOICES_NOTE_HEIGHT,
              uiText(IDS_VOICE_LABELS_ARE_ESTIMATES), smallFont, muted);
    label(dc, column3 - UI_DEFAULT_SPEAKER_LABEL_SPACE, UI_DEFAULT_SPEAKER_LABEL_TOP,
          UI_DEFAULT_SPEAKER_LABEL_SPACE - UI_DEFAULT_SPEAKER_LABEL_GAP, UI_SETTINGS_TITLE_HEIGHT,
              uiText(IDS_DEFAULT_SPEAKER), bold, muted);
    for (int i = 0; i < SPEAKER_COUNT; i++) {
        int col = column1 + i * third;
        label(dc, col, UI_VOICE_NAME_TOP, columnWidth, UI_LABEL_HEIGHT, wide(names[i]), bold, muted);
        if (english() && selected(ModelA + i) > 0) {
            drawSpeaker(dc, selected(ModelA + i) == 1 ? 0 : 1, px(col),
                        px(UI_VOICE_DROPDOWN_TOP + UI_SINGLE_SPEAKER_OFFSET),
                        px(UI_AVATAR_SIZE));
            label(dc, col + UI_SINGLE_SPEAKER_TEXT_LEFT, UI_VOICE_DROPDOWN_TOP + UI_SINGLE_SPEAKER_OFFSET,
                  third - UI_SINGLE_SPEAKER_SIDE_SPACE, UI_AVATAR_SIZE, uiText(IDS_SINGLE_SPEAKER),
                  normal, muted);
        }
    }
    label(dc, column1, UI_SPEED_LABEL_TOP - lift, columnWidth, UI_SPEED_LABEL_HEIGHT,
          uiText(IDS_SPEED_RANGE), bold, muted);
    label(dc, column2, UI_SPEED_LABEL_TOP - lift, columnWidth, UI_SPEED_LABEL_HEIGHT,
          uiText(IDS_VOLUME_RANGE), bold, muted);
    label(dc, column3, UI_SPEED_LABEL_TOP - lift, columnWidth, UI_SPEED_LABEL_HEIGHT,
          uiText(IDS_PRACTICE_LANGUAGE), bold, muted);
    field(dc, Speed, column1, UI_SPEED_FIELD_TOP - lift, UI_TEXT_BOX_WIDTH, UI_TEXT_BOX_HEIGHT);
    field(dc, Volume, column2, UI_SPEED_FIELD_TOP - lift, UI_TEXT_BOX_WIDTH, UI_TEXT_BOX_HEIGHT);
    label(dc, x, height - UI_NAME_ROW_BOTTOM + UI_NAME_LABEL_OFFSET, UI_NAME_LABEL_WIDTH,
          UI_NAME_LABEL_HEIGHT, uiText(IDS_YOUR_NAME), bold, muted);
    field(dc, UserName, x + UI_NAME_FIELD_LEFT, height - UI_NAME_ROW_BOTTOM, UI_NAME_FIELD_WIDTH, UI_NAME_ROW_HEIGHT);
    label(dc, x + UI_SERVER_LABEL_LEFT, height - UI_NAME_ROW_BOTTOM + UI_NAME_LABEL_OFFSET,
          UI_SERVER_LABEL_WIDTH, UI_NAME_LABEL_HEIGHT, uiText(IDS_TEST_SERVER), bold, muted);
    field(dc, ServerUrl, x + UI_SERVER_FIELD_LEFT, height - UI_NAME_ROW_BOTTOM, w - UI_SERVER_FIELD_LEFT,
          UI_NAME_ROW_HEIGHT);
}
