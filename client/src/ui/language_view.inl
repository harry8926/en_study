// Language selection cards.
// Member definitions included inside App.

int pickerWidth() const {
    return min(UI_LANGUAGE_PAGE_MAX_WIDTH, width - UI_LANGUAGE_PAGE_SIDE_SPACE);
}

int pickerTop() const {
    return max(UI_LANGUAGE_PAGE_MIN_TOP, (height - UI_LANGUAGE_PAGE_CONTENT_HEIGHT) / 2);
}

void paintPicker(HDC dc) {
    int w = pickerWidth(), x = (width - w) / 2, y = pickerTop();
    box(dc, x, y, w, UI_LANGUAGE_BANNER_HEIGHT, UI_LANGUAGE_BANNER_CORNER,
        blend(primaryFill, navy, UI_LANGUAGE_BANNER_DARKEN_PERCENT), true);
    label(dc, x + UI_LANGUAGE_BANNER_PADDING, y + UI_LANGUAGE_BANNER_CAPTION_TOP,
          w - 2 * UI_LANGUAGE_BANNER_PADDING, UI_LANGUAGE_BANNER_CAPTION_HEIGHT,
          uiText(IDS_PRACTICE_AND_ALBUM_HEADING), smallFont, white);
    label(dc, x + UI_LANGUAGE_BANNER_PADDING, y + UI_LANGUAGE_BANNER_TITLE_TOP,
          w - 2 * UI_LANGUAGE_BANNER_PADDING, UI_LANGUAGE_BANNER_TITLE_HEIGHT,
          uiText(IDS_CHOOSE_A_PRACTICE_LANGUAGE), title, white);
    label(dc, x + UI_LANGUAGE_BANNER_PADDING, y + UI_LANGUAGE_BANNER_HELP_TOP,
          w - 2 * UI_LANGUAGE_BANNER_PADDING, UI_LANGUAGE_BANNER_HELP_HEIGHT,
          uiText(IDS_SELECT_LANGUAGE_HINT), normal,
          white);
    wstring state = !licenseError.empty() ? uiText(IDS_LICENSE_UNAVAILABLE) : entitlement.status();
    if (!entitlement.activated() && entitlement.allowed())
        state = uiText(IDS_TRIAL_LABEL) + state;
    label(dc, x + UI_LANGUAGE_STATUS_LEFT, y + UI_LANGUAGE_LICENSE_TOP, w - UI_LANGUAGE_LICENSE_SIDE_SPACE,
          UI_LANGUAGE_LICENSE_HEIGHT, state, bold, ink);
    wstring message = licenseError.empty() ? pickerMessage : licenseError;
    bool warning = !message.empty();
    if (!warning)
        message = entitlement.languages() == licensing::AllLanguages
                      ? uiText(IDS_SWITCH_LANGUAGES_LATER)
                      : uiText(IDS_SELECT_LOCKED_LANGUAGE_HINT);
    label(dc, x + UI_LANGUAGE_STATUS_LEFT, y + UI_LANGUAGE_MESSAGE_TOP, w - 2 * UI_LANGUAGE_STATUS_LEFT,
          UI_LANGUAGE_MESSAGE_HEIGHT, message, normal, warning ? amber : muted, true);
}

void drawLanguage(HDC dc, int index, int w, int h, bool over, bool focus) {
    const wchar_t *codes[] = {uiText(IDS_ENGLISH_BADGE), uiText(IDS_RUSSIAN_BADGE), uiText(IDS_MANDARIN_BADGE)};
    const wchar_t *details[] = {uiText(IDS_ENGLISH_FEATURES),
                                uiText(IDS_RUSSIAN_FEATURES), uiText(IDS_MANDARIN_FEATURES)};
    bool allowed = entitlement.permits(index);
    COLORREF color = allowed ? accent : amber;
    int edge = focus ? 2 : 1;
    box(dc, 0, 0, w - 1, h - 1, UI_LANGUAGE_CARD_CORNER, focus || over ? color : outline);
    box(dc, edge, edge, w - 1 - edge * 2, h - 1 - edge * 2, UI_LANGUAGE_CARD_CORNER - edge,
        over ? blend(surface, color, UI_LANGUAGE_CARD_HOVER_PERCENT) : surface);
    box(dc, UI_LANGUAGE_CODE_LEFT, UI_LANGUAGE_CODE_TOP, UI_LANGUAGE_CODE_SIZE, UI_LANGUAGE_CODE_SIZE,
        UI_LANGUAGE_CODE_CORNER, blend(surface, color, UI_LANGUAGE_CODE_PERCENT));
    label(dc, UI_LANGUAGE_CODE_TEXT_LEFT, UI_LANGUAGE_CODE_TOP, UI_LANGUAGE_CODE_TEXT_WIDTH,
          UI_LANGUAGE_CODE_SIZE, codes[index], brand, color);
    label(dc, UI_LANGUAGE_NAME_LEFT, UI_LANGUAGE_NAME_TOP, w - UI_LANGUAGE_NAME_SIDE_SPACE,
          UI_LANGUAGE_NAME_HEIGHT, licensing::languageNames(BYTE(1 << index)), large, ink);
    label(dc, UI_LANGUAGE_NAME_LEFT, UI_LANGUAGE_DETAILS_TOP, w - UI_LANGUAGE_DETAILS_SIDE_SPACE,
          UI_LANGUAGE_DETAILS_HEIGHT, details[index], normal, muted);
    box(dc, w - UI_OPEN_BADGE_RIGHT, UI_OPEN_BADGE_TOP, UI_OPEN_BADGE_WIDTH, UI_OPEN_BADGE_HEIGHT,
        UI_OPEN_BADGE_CORNER, allowed ? primaryFill : blend(surface, color, UI_LOCKED_BADGE_PERCENT));
    label(dc, w - UI_OPEN_BADGE_TEXT_RIGHT, UI_OPEN_BADGE_TOP, UI_OPEN_BADGE_TEXT_WIDTH,
          UI_OPEN_BADGE_HEIGHT, allowed ? uiText(IDS_OPEN) : uiText(IDS_LOCKED), bold, allowed ? white : color);
    glyph(dc, w - UI_OPEN_BADGE_ICON_RIGHT, UI_OPEN_BADGE_ICON_TOP, allowed ? Next : LockIcon,
          allowed ? white : color);
}
