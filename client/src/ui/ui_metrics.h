#pragma once
#include "../app_values.h"

// Sizes, positions and color strengths of the interface. Change a value here and
// rebuild; the drawing and layout code uses only these names.
//
//  * All values are logical pixels at 100% display scaling. The app scales them.
//  * _TOP and _LEFT are distances from the top and left edge, _BOTTOM and _RIGHT
//    from the bottom and right edge, of the page, card or button in the name.
//  * _CORNER is the radius of rounded corners.
//  * _PERCENT mixes two theme colors: 0 keeps the first, 100 gives the second.
//  * Buttons, switches and some dropdowns get their position from the dialogs in
//    EnglishPractice.rc. If you move one there, move its label here as well.
//  * Theme colors are in themes.h. Icons are SVG files in res/icons.

// ---- Calculations -----------------------------------------------------------
#define UI_STANDARD_DPI 96 // 100% display scaling
#define TO_LOGICAL(pixels) MulDiv(pixels, UI_STANDARD_DPI, dpi) // px() is the opposite
#define UI_SCALE (dpi / float(UI_STANDARD_DPI))        // for drawing with GDI+
#define CENTERED(space, size) (((space) - (size)) / 2) // start that centers size in space

// ---- Window and page --------------------------------------------------------
#define UI_WINDOW_MIN_WIDTH 800
#define UI_WINDOW_MIN_HEIGHT 520
#define UI_WINDOW_START_WIDTH 1120
#define UI_WINDOW_START_HEIGHT 810
#define UI_ICONS_ONLY_BELOW_WIDTH 900 // below this width the sidebar shows icons only
#define UI_DESIGNER_PAGE_WIDTH 800 // size of the dialogs in EnglishPractice.rc
#define UI_DESIGNER_PAGE_HEIGHT 780
#define UI_PAGE_LEFT(compact) ((compact) ? 96 : 278)
#define UI_PAGE_RIGHT_MARGIN 32

// Smallest page heights. A lower window scrolls the page.
#define UI_LESSON_PAGE_MIN_HEIGHT 673
#define UI_LANGUAGE_PAGE_MIN_HEIGHT 616
#define UI_REVIEW_PAGE_MIN_HEIGHT 480

// ---- Sidebar ----------------------------------------------------------------
#define UI_SIDEBAR_WIDTH(compact) ((compact) ? 76 : 246)
#define UI_LOGO_SIZE(compact) ((compact) ? 38 : 46)
#define UI_LOGO_LEFT(compact) ((compact) ? 19 : 20)
#define UI_LOGO_TOP(compact) ((compact) ? 8 : 25)
#define UI_HOME_EXTRA_WIDTH_WITHOUT_BACK 110 // added to Home when Back is hidden
#define UI_SIDEBAR_DIVIDER_BOTTOM 138
#define UI_STATUS_DOT_COLOR RGB(82, 222, 184) // the dot beside Offline / Signed in

// Icons-only sidebar
#define UI_ICON_BUTTON_LEFT 10
#define UI_ICON_BUTTON_TOP 54
#define UI_ICON_BUTTON_WIDTH 56
#define UI_ICON_BUTTON_HEIGHT 34
#define UI_ICON_BUTTON_SPACING 38
#define UI_ICON_LICENSE_BUTTON_BOTTOM 126
#define UI_ICON_SETTINGS_BUTTON_BOTTOM 73
#define UI_ICON_BOTTOM_BUTTON_HEIGHT 46

// Unit list in the sidebar
#define UI_UNIT_LIST_TOP 286
#define UI_UNIT_ROW_MIN_HEIGHT 41
#define UI_UNIT_ROW_MAX_HEIGHT 46
#define UI_UNIT_ROW_GAP 4
#define UI_UNIT_ROW_LEFT(compact) ((compact) ? UI_ICON_BUTTON_LEFT : 14)
#define UI_UNIT_ROW_WIDTH(compact) ((compact) ? UI_ICON_BUTTON_WIDTH : 218)
#define UI_UNIT_ROW_SCROLLBAR_SPACE(compact) ((compact) ? 12 : 7) // narrower rows beside a scrollbar
#define UI_SIDEBAR_HEIGHT_WITHOUT_UNITS 424 // height used by the rest of the sidebar
#define UI_UNIT_ROW_NUMBER_LEFT 10
#define UI_UNIT_ROW_NUMBER_WIDTH 29
#define UI_UNIT_ROW_NUMBER_HEIGHT 28
#define UI_UNIT_ROW_NUMBER_CORNER 8

// Progression options in the sidebar of Settings
#define UI_SIDEBAR_OPTIONS_TOP 253
#define UI_SIDEBAR_OPTION_LABEL_TOP 255
#define UI_SIDEBAR_OPTION_ROW_HEIGHT 77
#define UI_SIDEBAR_OPTION_COUNT 4
#define UI_SIDEBAR_HEIGHT_WITHOUT_OPTIONS 391

// Scrollbars of the page and the sidebar
#define UI_PAGE_SCROLLBAR_MARGIN 2
#define UI_SIDEBAR_SCROLLBAR_BOTTOM 144
#define UI_SIDEBAR_SCROLLBAR_MIN_HEIGHT 40

// ---- Buttons ----------------------------------------------------------------
#define UI_BUTTON_CORNER 11
#define UI_BORDER_THICKNESS 1
#define UI_FOCUS_BORDER_THICKNESS 2
#define UI_ICON_SIZE 20
#define UI_ICON_TEXT_GAP 6
#define UI_ICON_TEXT_MIN_MARGIN 4 // the icon is hidden when less space is left
#define UI_SIDEBAR_BUTTON_ICON_LEFT 14
#define UI_SIDEBAR_BUTTON_TEXT_LEFT 49
#define UI_SIDEBAR_BUTTON_TEXT_RIGHT 4
#define UI_MAIN_BUTTON_BOTTOM 72 // the large buttons at the bottom of a page
#define UI_MAIN_BUTTON_HEIGHT 48

#define UI_SIDEBAR_SELECTED_PERCENT 45 // theme color in the selected sidebar entry
#define UI_SIDEBAR_HOVER_PERCENT 10
#define UI_UNIT_ROW_NUMBER_PERCENT 10
#define UI_BACK_DISABLED_TEXT_PERCENT 35 // text of an unavailable Back button
#define UI_MAIN_BUTTON_HOVER_PERCENT 21
#define UI_MAIN_BUTTON_DISABLED_PERCENT 35
#define UI_MAIN_BUTTON_BORDER_PERCENT 20
#define UI_BUTTON_BORDER_PERCENT 32

// Buttons on the right of the page title
#define UI_HEADER_BUTTON_TOP 34
#define UI_HEADER_BUTTON_HEIGHT 36
#define UI_REVIEW_BUTTON_WIDTH 130
#define UI_REVIEW_BUTTON_RIGHT 146
#define UI_DETAILS_BUTTON_WIDTH 140
#define UI_DETAILS_BUTTON_RIGHT 146
#define UI_DETAILS_BUTTON_RIGHT_BESIDE_REVIEW 298
#define UI_SCORE_BUTTON_WIDTH 178
#define UI_SCORE_BUTTON_RIGHT(finished) ((finished) ? 334 : 184)

// Previous line / Next line on the Study card
#define UI_LINE_BUTTON_CORNER 15
#define UI_LINE_BUTTON_DISABLED_PERCENT 55
#define UI_LINE_BUTTON_PRESSED_PERCENT 25

// Next line mirrors Previous line: text first, then the arrow.
#define UI_LINE_BUTTON_ICON_LEFT 10
#define UI_LINE_BUTTON_ICON_SPACE 36
#define UI_LINE_BUTTON_TEXT_LEFT(previous) ((previous) ? 32 : 17)

// Prepare button while the models are loading
#define UI_PREPARE_PADDING 13
#define UI_PREPARE_TEXT_TOP 3
#define UI_PREPARE_TEXT_RIGHT 7
#define UI_PREPARE_TEXT_HEIGHT 25
#define UI_PREPARE_BAR_TOP 32
#define UI_PREPARE_BAR_HEIGHT 6

// ---- Grade and unit cards ---------------------------------------------------
#define UI_CARD_CORNER 15
#define UI_CARD_BORDER_THICKNESS 2
#define UI_CARD_ARROW_RIGHT 42

#define UI_GRADE_CARDS_TOP 126
#define UI_GRADE_CARD_COLUMN_GAP 16
#define UI_GRADE_CARD_ROW_GAP 14
#define UI_GRADE_CARD_ROW_MIN_HEIGHT 128
#define UI_GRADE_CARD_ROW_MAX_HEIGHT 148
#define UI_GRADE_PAGE_HEIGHT_WITHOUT_CARDS 162
#define UI_GRADE_CARD_TEXT_LEFT 22
#define UI_GRADE_CARD_CAPTION_TOP 14
#define UI_GRADE_CARD_TITLE_TOP 40
#define UI_GRADE_CARD_TITLE_HEIGHT 37
#define UI_GRADE_CARD_DETAILS_TOP 83
#define UI_GRADE_CARD_SMALL_TEXT_HEIGHT 25 // caption and details

#define UI_UNIT_CARDS_TOP 118
#define UI_UNIT_CARD_GAP 10
#define UI_UNIT_CARD_ROW_MIN_HEIGHT 72
#define UI_UNIT_CARD_ROW_MAX_HEIGHT 99
#define UI_UNIT_PAGE_HEIGHT_WITHOUT_CARDS 150
#define UI_UNIT_CARD_NUMBER_LEFT 18
#define UI_UNIT_CARD_NUMBER_SIZE 42
#define UI_UNIT_CARD_NUMBER_CORNER 12
#define UI_UNIT_CARD_TEXT_LEFT 78
#define UI_UNIT_CARD_TEXT_RIGHT 64 // keeps the text clear of the arrow
#define UI_UNIT_CARD_TEXT_HEIGHT 56 // title and summary together
#define UI_UNIT_CARD_SUMMARY_OFFSET 30   // from the top of the title
#define UI_UNIT_CARD_TITLE_HEIGHT 29
#define UI_UNIT_CARD_SUMMARY_HEIGHT 24

// ---- Switches (ON / OFF) ----------------------------------------------------
#define UI_SWITCH_WIDTH 62
#define UI_SWITCH_HEIGHT 24
#define UI_SWITCH_BORDER_THICKNESS 2
#define UI_SWITCH_KNOB_SIZE 16
#define UI_SWITCH_KNOB_LEFT(on) ((on) ? 42 : 5)
#define UI_SWITCH_KNOB_TOP 5
#define UI_SWITCH_ON_OFF_TEXT_LEFT(on) ((on) ? 10 : 26)
#define UI_SWITCH_CAPTION_LEFT 70
#define UI_SWITCH_TEXT_HEIGHT 26
#define UI_SWITCH_OFF_COLOR_PERCENT 15

// ---- Dropdowns --------------------------------------------------------------
#define UI_DROPDOWN_TEXT_LEFT 13
#define UI_DROPDOWN_ARROW_SPACE 32
#define UI_DROPDOWN_ARROW_RIGHT 19 // center of the arrow
#define UI_DROPDOWN_ARROW_HALF_WIDTH 5
#define UI_DROPDOWN_DISABLED_PERCENT 8
#define UI_AVATAR_SIZE 28
#define UI_DROPDOWN_AVATAR_LEFT 8
#define UI_DROPDOWN_TEXT_LEFT_AFTER_AVATAR 43
#define UI_THEME_DOT_SIZE 16
#define UI_THEME_DOT_TEXT_OFFSET 24

// Dropdowns in the dark sidebar
#define UI_SIDEBAR_DROPDOWN_BORDER_PERCENT(enabled) ((enabled) ? 26 : 12)
#define UI_SIDEBAR_DROPDOWN_FILL_PERCENT(enabled) ((enabled) ? 10 : 4)
#define UI_SIDEBAR_DROPDOWN_DISABLED_TEXT_PERCENT 52

// ---- Text boxes -------------------------------------------------------------
#define UI_TEXT_BOX_CORNER 10

// ---- White panels -----------------------------------------------------------
#define UI_PANEL_TOP 100
#define UI_PANEL_CORNER 18
#define UI_FOCUS_FRAME 2 // line around the results panel
#define UI_PANEL_PADDING 28

// ---- Settings ---------------------------------------------------------------
// Three equal columns for fields, two for switches.
#define UI_SETTINGS_COLUMN_GAP 12
#define UI_SETTINGS_COLUMNS_MARGIN (2 * UI_PANEL_PADDING - UI_SETTINGS_COLUMN_GAP)
#define UI_SETTINGS_COLUMN_WIDTH(width) (((width) - UI_SETTINGS_COLUMNS_MARGIN) / 3)
#define UI_SECOND_SWITCH_COLUMN_LEFT(width) (UI_PANEL_PADDING + ((width) - UI_SETTINGS_COLUMNS_MARGIN) / 2)
#define UI_SECOND_SWITCH_COLUMN_MIN_LEFT 318 // keeps the longest switch text clear

#define UI_LABEL_HEIGHT 24
#define UI_TEXT_BOX_WIDTH 120
#define UI_TEXT_BOX_HEIGHT 38
#define UI_TEXT_BOX_PADDING_X 10 // text box inside its frame
#define UI_TEXT_BOX_PADDING_Y 9

// Practice panel
#define UI_PRACTICE_PANEL_HEIGHT 286
#define UI_PRACTICE_TITLE_TOP (UI_PANEL_TOP + 14)
#define UI_TIMER_LABEL_TOP 156
#define UI_TIMER_FIELD_TOP 184
#define UI_FIXED_TIME_LONG_LABEL_MIN_WIDTH 215 // narrower columns use the short label

// Voices panel
#define UI_VOICES_PANEL_TOP (UI_PANEL_TOP + UI_PRACTICE_PANEL_HEIGHT + 12)
#define UI_VOICES_PANEL_HEIGHT 314
#define UI_VOICES_TITLE_TOP (UI_VOICES_PANEL_TOP + 12)
#define UI_VOICES_NOTE_LEFT 220
#define UI_VOICES_NOTE_TOP (UI_VOICES_PANEL_TOP + 17)
#define UI_DEFAULT_SPEAKER_LABEL_TOP 453
#define UI_DEFAULT_SPEAKER_LABEL_SPACE 140
#define UI_VOICE_NAME_TOP 499
#define UI_VOICE_MODEL_DROPDOWN_TOP 526
#define UI_VOICE_DROPDOWN_SPACING 46 // from the model dropdown to the voice dropdown
#define UI_VOICE_DROPDOWN_TOP (UI_VOICE_MODEL_DROPDOWN_TOP + UI_VOICE_DROPDOWN_SPACING)
#define UI_VOICE_MODEL_OPEN_LIST_HEIGHT 170 // opened dropdown
#define UI_VOICE_OPEN_LIST_HEIGHT 320
#define UI_SPEED_LABEL_TOP 625
#define UI_SPEED_FIELD_TOP 654

// Your name and Test server
#define UI_NAME_ROW_GAP_ABOVE 14
#define UI_NAME_ROW_BOTTOM 132
#define UI_NAME_ROW_HEIGHT 39
#define UI_NAME_ROW_PADDING_X 12
#define UI_NAME_TEXT_HEIGHT 22
#define UI_NAME_FIELD_LEFT 106
#define UI_NAME_FIELD_WIDTH 170
#define UI_SERVER_LABEL_LEFT 290
#define UI_SERVER_FIELD_LEFT 404

#define UI_SETTINGS_HEADER_HEIGHT 92 // stays at the top with the title, Full screen and Theme
#define UI_SETTINGS_FOOTER_HEIGHT 84 // stays at the bottom with Check devices and Save settings
#define UI_SETTINGS_PAGE_MIN_HEIGHT (UI_VOICES_PANEL_TOP + UI_VOICES_PANEL_HEIGHT + UI_NAME_ROW_GAP_ABOVE + UI_NAME_ROW_BOTTOM)

// ---- Study and Conversation -------------------------------------------------
#define UI_LESSON_PANEL_TOP(study) ((study) ? 352 : 292)
#define UI_SENTENCE_CARD_HEIGHT 168 // the colored card with the sentence
#define UI_SENTENCE_CARD_CORNER 20
#define UI_SENTENCE_CARD_DARKEN_PERCENT 23
#define UI_SENTENCE_CARD_PADDING 26
#define UI_PROGRESS_BAR_TOP 238
#define UI_PROGRESS_BAR_HEIGHT 5
#define UI_PROGRESS_BAR_GAP 5
#define UI_PROGRESS_BAR_DONE_COLOR RGB(255, 218, 122)
#define UI_STATUS_TEXT_BOTTOM 115
#define UI_STATUS_TEXT_HEIGHT 44
#define UI_LESSON_CONTENT_OFFSET 53 // list, text or result below the panel title
#define UI_SENTENCE_ROW_HEIGHT(hidden) ((hidden) ? 38 : 50) // without / with pronunciation

// ---- Test room --------------------------------------------------------------
#define UI_ROOM_CAPTION_TOP 20
#define UI_ROOM_CAPTION_HEIGHT 22
#define UI_ROOM_TITLE_TOP 44
#define UI_ROOM_TITLE_HEIGHT 38
#define UI_ROOM_TITLE_BUTTON_SPACE 144 // kept free for Sign out / Leave test
#define UI_ROOM_PANEL_TOP 103
#define UI_ROOM_PANEL_BOTTOM 143
#define UI_ROOM_MESSAGE_BOTTOM 128 // status text below the panel
#define UI_ROOM_MESSAGE_HEIGHT 54

// Sign in
#define UI_ROOM_SERVER_TOP 119
#define UI_ROOM_SERVER_HEIGHT 29
#define UI_ROOM_USERNAME_FIELD_TOP 198
#define UI_ROOM_PASSWORD_FIELD_TOP 288
#define UI_ROOM_LOGIN_LABEL_ABOVE_FIELD 37
#define UI_ROOM_LOGIN_LABEL_HEIGHT 27
#define UI_ROOM_LOGIN_FIELD_HEIGHT 43
#define UI_ROOM_LOGIN_PADDING_X 13 // text box inside its frame
#define UI_ROOM_LOGIN_PADDING_Y 10
#define UI_ROOM_LOGIN_HELP_TOP 365
#define UI_ROOM_LOGIN_HELP_HEIGHT 76

// Entering again after a lost connection
#define UI_ROOM_RECONNECT_TITLE_TOP 143
#define UI_ROOM_RECONNECT_TITLE_HEIGHT 60
#define UI_ROOM_RECONNECT_HELP_TOP 209
#define UI_ROOM_RECONNECT_HELP_HEIGHT 105

// List of tests and study materials
#define UI_ROOM_LIST_HEADING_TOP 129
#define UI_ROOM_LIST_HEADING_HEIGHT 40
#define UI_ROOM_EMPTY_LIST_TOP 191
#define UI_ROOM_EMPTY_LIST_HEIGHT 42
#define UI_ROOM_LIST_TOP 192
#define UI_ROOM_OPEN_LIST_HEIGHT 316
#define UI_ROOM_SCHEDULE_TOP 334
#define UI_ROOM_SCHEDULE_HEIGHT 42
#define UI_ROOM_TEST_HELP_TOP 380
#define UI_ROOM_TEST_HELP_HEIGHT 94
#define UI_ROOM_MATERIAL_AVATAR_TOP 336
#define UI_ROOM_MATERIAL_AVATAR_SIZE 42
#define UI_ROOM_MATERIAL_TEXT_TOP 332
#define UI_ROOM_MATERIAL_TEXT_HEIGHT 93
#define UI_ROOM_MATERIAL_TEXT_LEFT 82
#define UI_ROOM_MATERIAL_NOTES_TOP 430
#define UI_ROOM_MATERIAL_NOTES_BOTTOM 153

// Running test
#define UI_ROOM_TEST_SCHEDULE_TOP 113
#define UI_ROOM_TEST_LINE_HEIGHT 27
#define UI_ROOM_TEST_CLOCK_TOP 143
#define UI_ROOM_TIMER_TOP 174
#define UI_ROOM_TIMER_HEIGHT 32
#define UI_ROOM_TIMER_RIGHT 174 // keeps the timer clear of the speaker
#define UI_ROOM_SPEAKER_AVATAR_TOP 170
#define UI_ROOM_SPEAKER_AVATAR_RIGHT 158
#define UI_ROOM_SPEAKER_AVATAR_SIZE 40
#define UI_ROOM_SPEAKER_NAME_RIGHT 108
#define UI_ROOM_SPEAKER_NAME_WIDTH 90
#define UI_ROOM_SENTENCE_TOP 214
#define UI_ROOM_SENTENCE_HEIGHT 158
#define UI_ROOM_LONG_SENTENCE_LETTERS 140 // longer sentences use the smaller font
#define UI_ROOM_LAST_RESPONSE_TOP 377
#define UI_ROOM_LAST_RESPONSE_BOTTOM 234
#define UI_ROOM_LAST_RESPONSE_MIN_HEIGHT 28
#define UI_ROOM_CONNECTION_NOTICE_BOTTOM 216
#define UI_ROOM_CONNECTION_NOTICE_HEIGHT 31
#define UI_ROOM_ALERT_BOTTOM 181
#define UI_ROOM_ALERT_HEIGHT 30

// Submitted test
#define UI_ROOM_RESULT_PADDING 26
#define UI_ROOM_RESULT_CAPTION_TOP 114
#define UI_ROOM_RESULT_CAPTION_HEIGHT 22
#define UI_ROOM_RESULT_SCORE_TOP 137
#define UI_ROOM_RESULT_SCORE_HEIGHT 35
#define UI_ROOM_DETAILS_BUTTON_SPACE 172  // kept free for Show details
#define UI_ROOM_PREVIOUS_NEXT_SPACE 242   // kept free for Previous and Next
#define UI_ROOM_ANSWER_NUMBER_TOP 184
#define UI_ROOM_ANSWER_NUMBER_HEIGHT 36
#define UI_ROOM_SAVED_ANSWERS_TOP 195
#define UI_ROOM_SAVED_ANSWERS_HEIGHT 30
#define UI_ROOM_RESULT_HELP_TOP 242
#define UI_ROOM_RESULT_HELP_HEIGHT 120
#define UI_ROOM_PRONUNCIATION_NOTE_TOP 371
#define UI_ROOM_PRONUNCIATION_NOTE_HEIGHT 90
#define UI_ROOM_REPORT_TOP 237
#define UI_ROOM_REPORT_BOTTOM 163

// ---- Conversation and reading review -----------------------------------------
#define UI_REVIEW_PANE_GAP 14
#define UI_REVIEW_CHAT_WIDTH_PERCENT 52
#define UI_REVIEW_PANE_PADDING 10
#define UI_REVIEW_PANE_TOP 110
#define UI_REVIEW_PANE_HEIGHT_MARGIN 248 // page height outside the review
#define UI_REVIEW_TEXT_MIN_HEIGHT 22
#define UI_REVIEW_TEXT_EXTRA_HEIGHT 4
#define UI_REVIEW_TEXT_GAP 4
#define UI_REVIEW_DETAIL_MARGIN 8
#define UI_REVIEW_TITLE_HEIGHT 32
#define UI_READING_TITLE_SPACING 40
#define UI_REVIEW_BUBBLE_MARGIN 5
#define UI_NO_SPEECH_BOX_HEIGHT 74
#define UI_NO_SPEECH_BOX_CORNER 14
#define UI_REVIEW_BUBBLE_TEXT_LEFT 18
#define UI_NO_SPEECH_CAPTION_OFFSET 9
#define UI_REVIEW_CAPTION_HEIGHT 22
#define UI_NO_SPEECH_MESSAGE_OFFSET 32
#define UI_REVIEW_LINE_HEIGHT 30
#define UI_NO_SPEECH_BOX_SPACING 90
#define UI_REVIEW_ORIGINAL_HEIGHT 24
#define UI_REVIEW_ORIGINAL_SPACING 30
#define UI_REVIEW_NUMBER_WIDTH 32
#define UI_REVIEW_SPEAKER_HEIGHT 34
#define UI_READING_AVATAR_LEFT 40
#define UI_READING_NAME_LEFT 84
#define UI_READING_NAME_SPACING 40
#define UI_REVIEW_BUBBLE_PADDING 10
#define UI_READING_BUBBLE_CORNER 12
#define UI_READING_BUBBLE_SPACING 18
#define UI_REVIEW_MARGIN 6
#define UI_CHAT_TITLE_RIGHT 108
#define UI_COMPLETE_BADGE_RIGHT 96
#define UI_COMPLETE_BADGE_OFFSET 2
#define UI_COMPLETE_BADGE_WIDTH 91
#define UI_COMPLETE_BADGE_HEIGHT 28
#define UI_COMPLETE_BADGE_CORNER 14
#define UI_COMPLETE_TEXT_RIGHT 84
#define UI_COMPLETE_TEXT_WIDTH 76
#define UI_CHAT_TITLE_SPACING 46
#define UI_JUMP_CAPTION_SPACING 26
#define UI_JUMP_BUTTON_MIN_SPACE 48
#define UI_JUMP_ROW_SPACING 36
#define UI_JUMP_BUTTON_WIDTH 44
#define UI_JUMP_BUTTON_HEIGHT 30
#define UI_JUMP_BUTTON_CORNER 9
#define UI_JUMP_NUMBER_LEFT(number) ((number) < 10 ? 17 : 12)
#define UI_JUMP_NUMBER_WIDTH 30
#define UI_JUMP_BUTTON_SPACING 52
#define UI_JUMP_LIST_SPACING 44
#define UI_CHAT_SPEAKER_MIN_WIDTH 190
#define UI_CHAT_SPEAKER_SPACE 84
#define UI_CHAT_NAME_LEFT 74
#define UI_CHAT_SPEAKER_SPACING 41
#define UI_CHAT_BUBBLE_MAX_INDENT 56
#define UI_CHAT_BUBBLE_INDENT_PART 8 // or 1/8 of the chat width if that is smaller
#define UI_CHAT_BUBBLE_SIDE_SPACE 30
#define UI_CHAT_BUBBLE_LEARNER_LEFT 14
#define UI_CHAT_BUBBLE_LEFT 16
#define UI_CHAT_BUBBLE_EXTRA_HEIGHT 24
#define UI_CHAT_RECOGNIZED_HEIGHT 82 // caption, reply line and gaps
#define UI_CHAT_REPLY_SPACING 34
#define UI_CHAT_BUBBLE_PADDING_X 12
#define UI_CHAT_BUBBLE_CORNER 13
#define UI_CHAT_CAPTION_HEIGHT 21
#define UI_CHAT_CAPTION_SPACING 22
#define UI_CHAT_BUBBLE_SPACING 31
#define UI_CHAT_PLAY_ICON_OFFSET 5
#define UI_CHAT_PLAY_TEXT_LEFT 24
#define UI_CHAT_REPLY_SCORE_SPACE 83
#define UI_CHAT_REPLY_SCORE_WIDTH 80
#define UI_SCORE_ROW_TITLE_RIGHT 104
#define UI_SCORE_ROW_HEIGHT 24
#define UI_SCORE_ROW_VALUE_RIGHT 98
#define UI_SCORE_ROW_VALUE_WIDTH 96
#define UI_SCORE_BAR_OFFSET 27
#define UI_SCORE_BAR_SIDE_SPACE 14
#define UI_SCORE_BAR_HEIGHT 6
#define UI_SCORE_ROW_SPACING 16
#define UI_SCORE_CIRCLE_THICKNESS 6
#define UI_SCORE_CIRCLE_LEFT 10
#define UI_SCORE_CIRCLE_OFFSET 6
#define UI_SCORE_CIRCLE_SIZE 76
#define UI_SCORE_CIRCLE_START -90.f // degrees, the top
#define DEGREES_PER_PERCENT 3.6f
#define UI_SCORE_NUMBER_LEFT 25
#define UI_SCORE_NUMBER_OFFSET 15
#define UI_SCORE_NUMBER_WIDTH 54
#define UI_SCORE_NUMBER_HEIGHT 34
#define UI_SCORE_OUT_OF_LEFT 22
#define UI_SCORE_OUT_OF_OFFSET 45
#define UI_SCORE_OUT_OF_WIDTH 60
#define UI_SCORE_TEXT_LEFT 102
#define UI_SCORE_TEXT_RIGHT 3
#define UI_NO_SCORE_TITLE_OFFSET 10
#define UI_NO_SCORE_MESSAGE_OFFSET 42
#define UI_SCORE_HEADER_SPACING 100
#define UI_REVIEW_SECTION_GAP 12
#define UI_NO_SCORE_MISTAKES_SPACING 36
#define UI_SCORE_NAME_OFFSET 6
#define UI_SCORE_NAME_HEIGHT 28
#define UI_SCORE_REPLIES_OFFSET 34
#define UI_SCORE_FEEDBACK_OFFSET 56
#define UI_REVIEW_MISTAKES_TITLE_HEIGHT 34
#define UI_REVIEW_MISTAKES_TITLE_SPACING 39
#define UI_MISTAKE_ROW_GAP 10
#define UI_MISTAKE_ROW_MARGIN 4
#define UI_MISTAKE_ROW_HEIGHT 34
#define UI_MISTAKE_ROW_CORNER 9
#define UI_MISTAKE_ROW_TEXT_LEFT 14
#define UI_MISTAKE_ROW_TEXT_SPACE 115
#define UI_MISTAKE_ROW_SCORE_RIGHT 94
#define UI_MISTAKE_ROW_SCORE_WIDTH 86
#define UI_MISTAKE_ROW_SPACING 42
#define UI_SOUND_TILE_MIN_WIDTH 58
#define UI_SOUND_TILE_ROW_SPACING 56
#define UI_SOUND_TILE_GAP 4
#define UI_SOUND_TILE_HEIGHT 51
#define UI_SOUND_TILE_CORNER 8
#define UI_SOUND_TILE_WARNING_PERCENT 16
#define UI_SOUND_TILE_IPA_LEFT 6
#define UI_SOUND_TILE_IPA_OFFSET 2
#define UI_SOUND_TILE_TEXT_HEIGHT 23
#define UI_SOUND_TILE_SCORE_LEFT 9
#define UI_SOUND_TILE_SCORE_OFFSET 24
#define UI_SOUND_TILES_SPACING 58
#define UI_REVIEW_WHEEL_STEP 66 // distance for one step of the mouse wheel
#define UI_REVIEW_ARROW_STEP 30 // distance for one click on a scrollbar arrow

// ---- Fonts ------------------------------------------------------------------
#define UI_FONT_FAMILY L"Segoe UI"
// The first installed font of this list shows Chinese text.
#define UI_FONT_CHINESE_FAMILIES                                                                   \
    L"Microsoft YaHei UI", L"Microsoft YaHei", L"SimSun", L"Noto Sans CJK SC", L"WenQuanYi Micro Hei"
// Captions above titles, notes and small numbers
#define UI_FONT_SMALL_SIZE 12
#define UI_FONT_SMALL_WEIGHT FW_SEMIBOLD
// Normal text, and the same size for labels and buttons
#define UI_FONT_NORMAL_SIZE 15
#define UI_FONT_NORMAL_WEIGHT FW_NORMAL
#define UI_FONT_BOLD_SIZE UI_FONT_NORMAL_SIZE
#define UI_FONT_BOLD_WEIGHT FW_SEMIBOLD
// Card titles and main buttons
#define UI_FONT_HEADING_SIZE 17
#define UI_FONT_HEADING_WEIGHT FW_SEMIBOLD
// Sentences and panel titles
#define UI_FONT_LARGE_SIZE 23
#define UI_FONT_LARGE_WEIGHT FW_SEMIBOLD
// Page titles
#define UI_FONT_TITLE_SIZE 27
#define UI_FONT_TITLE_WEIGHT FW_SEMIBOLD

// ---- Dropdown lists ---------------------------------------------------------
#define UI_DROPDOWN_LIST_ROW_HEIGHT 34
#define UI_DROPDOWN_CLOSED_ROW_HEIGHT 36
#define UI_LINE_LIST_WIDTH 510
#define UI_WORD_LIST_WIDTH 210
#define UI_VOICE_MODEL_LIST_WIDTH 340

// ---- Dialogs of EnglishPractice.rc -------------------------------------------
#define DIALOG_MEASURE_WIDTH 400 // dialog units used to measure the scale
#define DIALOG_MEASURE_HEIGHT 800
#define DIALOG_UNIT_SIZE 2 // logical pixels in one dialog unit
#define UI_REFERENCE_AUDIO_OPEN_LIST_HEIGHT 165
#define UI_PROGRESSION_OPEN_LIST_HEIGHT 165
#define UI_STUDY_DELAY_OPEN_LIST_HEIGHT 210
#define UI_STUDY_GOAL_OPEN_LIST_HEIGHT 210
#define UI_THEME_OPEN_LIST_HEIGHT 222
#define UI_REPLY_TIMER_OPEN_LIST_HEIGHT 170
#define UI_PRONUNCIATION_GUIDE_OPEN_LIST_HEIGHT 135
#define UI_DEFAULT_SPEAKER_OPEN_LIST_HEIGHT 160
#define UI_LINE_OPEN_LIST_HEIGHT 378
#define UI_EVALUATION_OPEN_LIST_HEIGHT 180

// ---- Colored cards -----------------------------------------------------------
#define UI_CARD_GLOW_COLOR 17, 255, 255, 255 // opacity, red, green, blue
#define UI_TOP_GLOW_RIGHT 183
#define UI_TOP_GLOW_ABOVE 163
#define UI_TOP_GLOW_SIZE 310
#define UI_BOTTOM_GLOW_RIGHT 128
#define UI_BOTTOM_GLOW_TOP 68
#define UI_BOTTOM_GLOW_SIZE 230

// ---- Language page -----------------------------------------------------------
#define UI_LANGUAGE_PAGE_MAX_WIDTH 736
#define UI_LANGUAGE_PAGE_SIDE_SPACE 80
#define UI_LANGUAGE_PAGE_MIN_TOP 14
#define UI_LANGUAGE_PAGE_CONTENT_HEIGHT 588
#define UI_LANGUAGE_BANNER_HEIGHT 145
#define UI_LANGUAGE_BANNER_CORNER 22
#define UI_LANGUAGE_BANNER_DARKEN_PERCENT 27
#define UI_LANGUAGE_BANNER_PADDING 30
#define UI_LANGUAGE_BANNER_CAPTION_TOP 19
#define UI_LANGUAGE_BANNER_CAPTION_HEIGHT 24
#define UI_LANGUAGE_BANNER_TITLE_TOP 48
#define UI_LANGUAGE_BANNER_TITLE_HEIGHT 40
#define UI_LANGUAGE_BANNER_HELP_TOP 92
#define UI_LANGUAGE_BANNER_HELP_HEIGHT 30
#define UI_LANGUAGE_STATUS_LEFT 4
#define UI_LANGUAGE_LICENSE_TOP 471
#define UI_LANGUAGE_LICENSE_SIDE_SPACE 206 // keeps the text clear of Manage license
#define UI_LANGUAGE_LICENSE_HEIGHT 44
#define UI_LANGUAGE_MESSAGE_TOP 539
#define UI_LANGUAGE_MESSAGE_HEIGHT 46
#define UI_LANGUAGE_CARD_CORNER 16
#define UI_LANGUAGE_CARD_HOVER_PERCENT 7
#define UI_LANGUAGE_CODE_LEFT 21
#define UI_LANGUAGE_CODE_TOP 17
#define UI_LANGUAGE_CODE_SIZE 54
#define UI_LANGUAGE_CODE_CORNER 15
#define UI_LANGUAGE_CODE_PERCENT 13
#define UI_LANGUAGE_CODE_TEXT_LEFT 36
#define UI_LANGUAGE_CODE_TEXT_WIDTH 40
#define UI_LANGUAGE_NAME_LEFT 95
#define UI_LANGUAGE_NAME_TOP 11
#define UI_LANGUAGE_NAME_SIDE_SPACE 270
#define UI_LANGUAGE_NAME_HEIGHT 34
#define UI_LANGUAGE_DETAILS_TOP 46
#define UI_LANGUAGE_DETAILS_SIDE_SPACE 258
#define UI_LANGUAGE_DETAILS_HEIGHT 26
#define UI_OPEN_BADGE_RIGHT 144
#define UI_OPEN_BADGE_TOP 25
#define UI_OPEN_BADGE_WIDTH 121
#define UI_OPEN_BADGE_HEIGHT 38
#define UI_OPEN_BADGE_CORNER 12
#define UI_LOCKED_BADGE_PERCENT 12
#define UI_OPEN_BADGE_TEXT_RIGHT 125
#define UI_OPEN_BADGE_TEXT_WIDTH 62
#define UI_OPEN_BADGE_ICON_RIGHT 59
#define UI_OPEN_BADGE_ICON_TOP 34

// ---- Lesson controls ---------------------------------------------------------
#define UI_SENTENCE_LIST_BOTTOM_SPACE 192
#define UI_SENTENCE_LIST_MARGIN 15
#define UI_PANEL_BUTTON_OFFSET 8 // buttons in the title row of the lesson panel
#define UI_LICENSE_ID_TEXT_LEFT 41
#define UI_LICENSE_ID_TEXT_TOP 260
#define UI_LICENSE_ID_TEXT_SIDE_SPACE 212
#define UI_LICENSE_ID_TEXT_HEIGHT 22
#define UI_WORD_LIST_TOP 288
#define UI_WORD_LIST_LEFT 425
#define UI_WORD_LIST_SIDE_SPACE 535
#define UI_WORD_OPEN_LIST_HEIGHT 250
#define UI_WORD_PLAY_BUTTON_RIGHT 135
#define UI_WORD_PLAY_BUTTON_WIDTH 103
#define UI_WORD_PLAY_BUTTON_HEIGHT 42
#define UI_MY_SENTENCE_BUTTON_WIDTH 165
#define UI_MY_SENTENCE_BUTTON_TOP 36
#define UI_MY_SENTENCE_BUTTON_HEIGHT 42
#define UI_MY_SENTENCE_MARGIN 20
#define UI_LESSON_CONTENT_BOTTOM_SPACE 197
#define UI_TRANSCRIPT_OFFSET 12
#define UI_TRANSCRIPT_BOTTOM_SPACE 152
#define UI_RESULT_MARGIN 16
#define UI_RUNNING_SCORE_SIDE_SPACE 26
#define UI_CHECK_MIC_BUTTON_SPACE 204
#define UI_CHECK_MIC_BUTTON_WIDTH 192
#define UI_PREPARE_BUTTON_SPACE 178
#define UI_SESSION_BUTTONS_SPACE 293 // Pause, Skip turn and End

// ---- Lesson page -------------------------------------------------------------
#define UI_CATALOG_CAPTION_TOP 23
#define UI_CATALOG_CAPTION_HEIGHT 24
#define UI_CATALOG_TITLE_TOP 47
#define UI_CATALOG_TITLE_HEIGHT 40
#define UI_CATALOG_HELP_TOP 87
#define UI_CATALOG_HELP_HEIGHT 25
#define UI_LESSON_CAPTION_TOP 19
#define UI_LESSON_CAPTION_HEIGHT 23
#define UI_LESSON_TITLE_TOP 42
#define UI_REVIEW_TITLE_SIDE_SPACE 310 // title width left for the buttons beside it
#define UI_STUDY_TITLE_SIDE_SPACE 263
#define UI_FINISHED_TITLE_SIDE_SPACE 344
#define UI_RUNNING_TITLE_SIDE_SPACE 194
#define UI_LESSON_TITLE_HEIGHT 40
#define UI_REVIEW_PANEL_HEIGHT_MARGIN 228 // page height outside the panel
#define UI_SENTENCE_CARD_NUMBER_LEFT 20
#define UI_SENTENCE_CARD_HEADING_TOP 111
#define UI_SENTENCE_CARD_NUMBER_WIDTH 42
#define UI_SENTENCE_CARD_NUMBER_HEIGHT 30
#define UI_SENTENCE_CARD_LEFT_AFTER_NUMBER 64
#define UI_SENTENCE_CARD_AVATAR_TOP 106
#define UI_SENTENCE_CARD_AVATAR_SIZE 37
#define UI_SENTENCE_CARD_AVATAR_SPACE 47
#define UI_SENTENCE_CARD_LINE_BUTTONS_SPACE 290
#define UI_SENTENCE_CARD_RIGHT_SPACE 30
#define UI_SENTENCE_CARD_HEADING_HEIGHT 28
#define UI_SENTENCE_CARD_HEADING_PERCENT 16
#define UI_SENTENCE_TEXT_TOP 144
#define UI_SENTENCE_TEXT_SIDE_SPACE 182
#define UI_SENTENCE_TEXT_HEIGHT 52
#define UI_LARGE_SENTENCE_MIN_WIDTH 749 // narrower pages use the smaller font
#define UI_SENTENCE_GUIDE_TOP 196
#define UI_SENTENCE_GUIDE_HEIGHT 41
#define UI_PROMPT_TEXT_TOP 155
#define UI_PROMPT_TEXT_SIDE_SPACE 200
#define UI_PROMPT_TEXT_HEIGHT 76
#define UI_SOUND_WAVE_MIN_HALF_HEIGHT 4
#define UI_SOUND_WAVE_LEFT 30
#define UI_SOUND_WAVE_RIGHT 159
#define UI_SOUND_WAVE_BAR_SPACING 7
#define UI_SOUND_WAVE_CENTER_TOP 181
#define UI_SOUND_WAVE_BAR_WIDTH 4
#define UI_SOUND_WAVE_COLOR_PERCENT 24
#define UI_PROGRESS_BAR_SIDE_SPACE 48
#define UI_PROGRESS_BAR_TODO_PERCENT 38
#define UI_LESSON_PANEL_BOTTOM_SPACE 128
#define UI_STUDY_PANEL_TITLE_LEFT 22
#define UI_STUDY_PANEL_TITLE_OFFSET 9
#define UI_SCORES_TITLE_SIDE_SPACE 330
#define UI_STUDY_PANEL_TITLE_SIDE_SPACE 180
#define UI_STUDY_PANEL_TITLE_HEIGHT 34
#define UI_SETUP_LEFT 26
#define UI_SETUP_TITLE_OFFSET 15
#define UI_SETUP_TITLE_SIDE_SPACE 56
#define UI_SETUP_TITLE_HEIGHT 35
#define UI_SETUP_LABEL_OFFSET 65
#define UI_SETUP_ROLE_LABEL_WIDTH 190
#define UI_SETUP_LABEL_HEIGHT 25
#define UI_SETUP_EVALUATION_LEFT 334
#define UI_SETUP_EVALUATION_RIGHT 20
#define UI_SETUP_EVALUATION_LABEL_WIDTH 235
#define UI_SETUP_EVALUATION_OFFSET 94
#define UI_SETUP_EVALUATION_HEIGHT 40
#define UI_SETUP_HELP_OFFSET 149
#define UI_SETUP_HELP_SIDE_SPACE 54
#define UI_SETUP_HELP_HEIGHT 60
#define UI_SETUP_NOTE_MIN_PAGE_HEIGHT 702 // lower pages hide the note about 15 seconds
#define UI_SETUP_NOTE_OFFSET 213
#define UI_SETUP_NOTE_HEIGHT 48

// ---- Sidebar header and labels -----------------------------------------------
#define UI_TEXT_BOX_COLOR_PERCENT 7
#define UI_PRODUCT_NAME_LEFT 72
#define UI_PRODUCT_NAME_TOP 23
#define UI_PRODUCT_NAME_WIDTH 130
#define UI_PRODUCT_NAME_HEIGHT 26
#define UI_STATUS_DOT_LEFT 78
#define UI_STATUS_DOT_TOP 57
#define UI_STATUS_DOT_SIZE 8
#define UI_ONLINE_TEXT_LEFT 94
#define UI_ONLINE_TEXT_TOP 50
#define UI_ONLINE_TEXT_WIDTH 146
#define UI_ONLINE_TEXT_HEIGHT 22
#define UI_SIDEBAR_CONTENT_LEFT 22
#define UI_SIDEBAR_CONTENT_WIDTH 202
#define UI_SIDEBAR_OPTION_LABEL_HEIGHT 26
#define UI_UNIT_LIST_TITLE_LEFT 27
#define UI_UNIT_LIST_TITLE_TOP 253
#define UI_UNIT_LIST_TITLE_WIDTH 210
#define UI_UNIT_LIST_TITLE_HEIGHT 30
#define UI_SIDEBAR_DIVIDER_PERCENT 15

// ---- Page scrolling ----------------------------------------------------------
#define UI_SCROLL_INTO_VIEW_MARGIN 12 // space kept around a control that gets the focus
#define UI_SCROLL_TO_TOP_BELOW 130 // controls above this line show the whole page top
#define UI_PAGE_ARROW_STEP 40 // distance for one click on a scrollbar arrow

// ---- Voices ------------------------------------------------------------------
#define UI_VOICE_LIST_WIDTH 420
#define UI_ENGLISH_VOICE_LIST_WIDTH 520

// ---- Result text -------------------------------------------------------------
#define UI_RESULT_FONT_POINTS 11
#define UI_RESULT_PARAGRAPH_SPACING 80 // twentieths of a point
#define UI_RESULT_SMALL_FONT_POINTS 10
#define UI_RESULT_HEADING_FONT_POINTS 12

// ---- Drawing of scrollbars ---------------------------------------------------
#define UI_SCROLLBAR_MIN_SIZE 4
#define UI_SIDEBAR_SCROLLBAR_TRACK_PERCENT 8
#define UI_SCROLLBAR_TRACK_PERCENT 7
#define UI_SCROLLBAR_THUMB_PERCENT 30
#define UI_SCROLLBAR_ARROW_DIVISOR 5 // a smaller number draws larger arrows
#define UI_SCROLLBAR_DISABLED_ARROW_PERCENT 35
#define UI_SCROLLBAR_ARROW_THICKNESS_DIVISOR 60
#define UI_SCROLLBAR_THUMB_MIN_WIDTH 3
#define UI_SCROLLBAR_THUMB_WIDTH_PERCENT 60

// ---- Rows of an open dropdown ------------------------------------------------
#define UI_SIDEBAR_LIST_SELECTED_PERCENT 65
#define UI_SIDEBAR_LIST_ROW_PERCENT 8
#define UI_LIST_ROW_PADDING_LEFT 12
#define UI_LIST_ROW_PADDING_RIGHT 6
#define UI_LIST_ROW_AVATAR_SPACE 38
#define UI_LIST_ROW_THEME_DOT_SIZE 14
#define UI_SWITCH_ON_OFF_TEXT_WIDTH 33
#define UI_SWITCH_DISABLED_TEXT_LEFT 7
#define UI_SWITCH_DISABLED_TEXT_WIDTH 53

// ---- My sentence dialog ------------------------------------------------------
#define UI_SENTENCE_DIALOG_WIDTH 536
#define UI_SENTENCE_DIALOG_HEIGHT 348
#define UI_SENTENCE_DIALOG_CORNER 16
#define UI_SENTENCE_INPUT_LEFT 42
#define UI_SENTENCE_INPUT_TOP 129
#define UI_SENTENCE_INPUT_WIDTH 452
#define UI_SENTENCE_INPUT_HEIGHT 98
#define UI_SENTENCE_CANCEL_LEFT 234
#define UI_SENTENCE_BUTTON_TOP 280
#define UI_SENTENCE_CANCEL_WIDTH 118
#define UI_SENTENCE_BUTTON_HEIGHT 44
#define UI_SENTENCE_OK_LEFT 364
#define UI_SENTENCE_OK_WIDTH 144
#define UI_SENTENCE_DIALOG_PADDING 28
#define UI_SENTENCE_BADGE_TOP 24
#define UI_SENTENCE_BADGE_SIZE 46
#define UI_SENTENCE_BADGE_CORNER 13
#define UI_SENTENCE_HEADING_LEFT 88
#define UI_SENTENCE_CAPTION_TOP 20
#define UI_SENTENCE_HEADING_WIDTH 400
#define UI_SENTENCE_CAPTION_HEIGHT 20
#define UI_SENTENCE_TITLE_TOP 39
#define UI_SENTENCE_TITLE_HEIGHT 34
#define UI_SENTENCE_HELP_TOP 78
#define UI_SENTENCE_FRAME_WIDTH 480
#define UI_SENTENCE_HELP_HEIGHT 26
#define UI_SENTENCE_FRAME_TOP 116
#define UI_SENTENCE_FRAME_HEIGHT 124
#define UI_SENTENCE_ERROR_LEFT 30
#define UI_SENTENCE_COUNTER_TOP 244
#define UI_SENTENCE_ERROR_WIDTH 360
#define UI_SENTENCE_COUNTER_HEIGHT 24
#define UI_SENTENCE_COUNTER_LEFT 435
#define UI_SENTENCE_COUNTER_WIDTH 76
#define UI_SENTENCE_REDRAW_LEFT 5 // redrawn space beside the counter
#define UI_SENTENCE_REDRAW_RIGHT 3
#define UI_SENTENCE_DRAG_HEIGHT 76 // the dialog can be moved by this top part
#define UI_SENTENCE_REDRAW_BOTTOM 270

// ---- Rows of the sentence list -----------------------------------------------
#define UI_SENTENCE_ROW_PADDING_LEFT 12
#define UI_SENTENCE_ROW_PADDING_RIGHT 8
#define UI_SENTENCE_ROW_AVATAR_MAX_SIZE 32
#define UI_SENTENCE_ROW_AVATAR_MARGIN 3
#define UI_SENTENCE_ROW_AVATAR_GAP 8
#define UI_SENTENCE_ROW_TEXT_HEIGHT 25

// ---- License page and page headings ------------------------------------------
#define UI_PAGE_CAPTION_TOP 20
#define UI_PAGE_CAPTION_HEIGHT 22
#define UI_PAGE_TITLE_TOP 43
#define UI_PAGE_TITLE_HEIGHT 40
#define UI_LICENSE_PANEL_HEIGHT 305
#define UI_LICENSE_STATUS_TOP 121
#define UI_LICENSE_STATUS_HEIGHT 34
#define UI_LICENSE_DETAILS_TOP 165
#define UI_LICENSE_DETAILS_HEIGHT 29
#define UI_LICENSE_ID_LABEL_TOP 211
#define UI_LICENSE_ID_LABEL_HEIGHT 28
#define UI_LICENSE_ID_FIELD_TOP 249
#define UI_LICENSE_ID_FIELD_SIDE_SPACE 181
#define UI_LICENSE_ID_FIELD_HEIGHT 43
#define UI_LICENSE_HELP_TOP 317
#define UI_LICENSE_HELP_HEIGHT 72
#define UI_LICENSE_MESSAGE_TOP 515
#define UI_LICENSE_MESSAGE_HEIGHT 55
#define UI_THEME_LABEL_RIGHT 306
#define UI_THEME_LABEL_TOP 42
#define UI_THEME_LABEL_WIDTH 70
#define UI_THEME_LABEL_HEIGHT 42
#define UI_SETTINGS_TITLE_HEIGHT 32
#define UI_VOICES_TITLE_GAP 5
#define UI_VOICES_NOTE_HEIGHT 25
#define UI_DEFAULT_SPEAKER_LABEL_GAP 6
#define UI_SINGLE_SPEAKER_OFFSET 5
#define UI_SINGLE_SPEAKER_TEXT_LEFT 35
#define UI_SINGLE_SPEAKER_SIDE_SPACE 48
#define UI_SPEED_LABEL_HEIGHT 25
#define UI_NAME_LABEL_OFFSET 3
#define UI_NAME_LABEL_WIDTH 104
#define UI_NAME_LABEL_HEIGHT 34
#define UI_SERVER_LABEL_WIDTH 112

// ---- Startup window ----------------------------------------------------------
#define UI_SPLASH_TITLE_FONT 26
#define UI_SPLASH_FONT 15
#define UI_SPLASH_ICON_LEFT 30
#define UI_SPLASH_ICON_TOP 30
#define UI_SPLASH_ICON_SIZE 48
#define UI_SPLASH_TITLE_LEFT 94
#define UI_SPLASH_TITLE_TOP 37
#define UI_SPLASH_PADDING 32
#define UI_SPLASH_TEXT_TOP 108
#define UI_SPLASH_PERCENT_LEFT 404
#define UI_SPLASH_BAR_TOP 141
#define UI_SPLASH_WIDTH 480
#define UI_SPLASH_BAR_HEIGHT 7
#define UI_SPLASH_BAR_COLOR_PERCENT 18
#define UI_SPLASH_HEIGHT 184

// ---- Theme mixes -------------------------------------------------------------
#define UI_TOOLTIP_MAX_WIDTH 320 // longer texts continue on the next line
#define UI_TOOLTIP_PADDING 4
#define UI_THEME_TINT_PERCENT 15 // highlighted rows and buttons
#define UI_THEME_OUTLINE_PERCENT 36
#define UI_THEME_SIDEBAR_TEXT_PERCENT 77

// ---- Windows and dialogs -----------------------------------------------------
#define UI_LIST_ROW_START_HEIGHT 40

// ---- Angles of arcs in degrees ----------------------------------------------
#define ANGLE_RIGHT 0
#define ANGLE_BOTTOM 90
#define ANGLE_LEFT 180
#define ANGLE_TOP 270
#define ANGLE_QUARTER_TURN 90

// ---- Placement helpers ------------------------------------------------------
// Place a control designed in EnglishPractice.rc. The name tells which page edge it
// follows; WIDE also stretches it. These use x, w and height of the calling function.
#define PLACE_LEFT(id) placeDesigned(id, x)
#define PLACE_RIGHT(id) placeDesigned(id, x + w - UI_DESIGNER_PAGE_WIDTH, 0)
#define PLACE_WIDE(id) placeDesigned(id, x, 0, w - UI_DESIGNER_PAGE_WIDTH)
#define PLACE_BOTTOM_LEFT(id) placeDesigned(id, x, height - UI_DESIGNER_PAGE_HEIGHT)
#define PLACE_BOTTOM_RIGHT(id) placeDesigned(id, x + w - UI_DESIGNER_PAGE_WIDTH, height - UI_DESIGNER_PAGE_HEIGHT)
#define PLACE_BOTTOM_WIDE(id) placeDesigned(id, x, height - UI_DESIGNER_PAGE_HEIGHT, w - UI_DESIGNER_PAGE_WIDTH)
