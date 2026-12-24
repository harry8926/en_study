#pragma once
#include "speech/speech_values.h"

// Limits, counts, times and defaults used by the app. Positions and sizes on the
// screen are in ui/ui_metrics.h, names used by the test room in
// classroom/room_names.h.
//
//  * _MS is a time in milliseconds, _SECONDS in seconds.
//  * _LETTERS counts characters, _BYTES counts bytes, _PERCENT is 0 to 100.
//  * STARTUP_PERCENT_ and PREPARE_PERCENT_ are positions of the progress bars.

// ---- Progress while the app starts -------------------------------------------
#define STARTUP_PERCENT_FILES 10
#define STARTUP_PERCENT_WINDOW 22
#define STARTUP_PERCENT_LESSONS 35
#define STARTUP_PERCENT_LICENSE 48
#define STARTUP_PERCENT_CONTROLS 62
#define STARTUP_PERCENT_PREFERENCES 85
#define STARTUP_PERCENT_READY 100
#define PERCENT_BUFFER_LETTERS 12

// ---- Length of typed text ----------------------------------------------------
#define USERNAME_MAX_LETTERS 40
#define LEARNER_NAME_MAX_LETTERS 40
#define PASSWORD_MIN_LETTERS 10
#define PASSWORD_MAX_LETTERS 128
#define SERVER_URL_MAX_LETTERS 500
#define SENTENCE_MAX_LETTERS 500
#define NUMBER_FIELD_MAX_DIGITS 4
#define RESULT_TEXT_MAX_LETTERS 1000000

// ---- Conversation and reading review -----------------------------------------
#define SCORE_ANIMATION_MS 900 // the score circle fills up in this time
#define MARKS_PER_POINT 10 // marks are 0 to 100, shown as 0 to 10
#define SOUND_PASS_SCORE 60 // lower sounds are flagged for practice

// ---- Study and screen --------------------------------------------------------
#define STUDY_DELAY_MAX_SECONDS 30
#define STUDY_GOAL_MAX_POINTS 10
#define SCREEN_TIMER_MS 50 // how often the app checks its running work

// ---- Dialogs of EnglishPractice.rc -------------------------------------------
#define CAPTION_BUFFER_LETTERS 128

// ---- Lesson controls ---------------------------------------------------------
#define GRADE_CARD_COLUMNS 2
// Grade 6 keeps its scores and recordings from the time when only it had complete stories.
#define GRADE_WITH_OLD_NAMES 6

// ---- Lesson page -------------------------------------------------------------
#define SOUND_WAVE_BAR_COUNT 36
#define SOUND_WAVE_BARS_BESIDE_TEXT 19
#define SOUND_WAVE_LEVEL_DIVISOR 4

// ---- Sidebar header and labels -----------------------------------------------
#define PRODUCT_NAME_BUFFER_LETTERS 64

// ---- Lesson buttons ----------------------------------------------------------
#define SCORE_BUTTON_NAME_MAX_LETTERS 9

// ---- Preparing models and audio ----------------------------------------------
#define SPEED_MIN_PERCENT 50
#define SPEED_MAX_PERCENT 150
#define PREPARE_PERCENT_STARTED 5
#define PREPARE_PERCENT_ENGLISH_RECOGNITION 35
#define PREPARE_PERCENT_OTHER_RECOGNITION 50
#define PREPARE_PERCENT_VOICE 65
#define PREPARE_PERCENT_PRONUNCIATION 90
#define PREPARE_PERCENT_DONE 100
#define MICROPHONE_TEST_SECONDS 3
#define SCORE_REDRAW_MS 1100 // a little longer than the score animation

// ---- Settings values ---------------------------------------------------------
#define NAME_CODE_DIGITS 4 // hexadecimal digits for one saved letter
#define HEXADECIMAL 16
#define STUDY_GOAL_DEFAULT_POINTS 7
#define BEN_DEFAULT_VOICE 66
#define CLARA_DEFAULT_VOICE 4
#define REPLY_TIME_DEFAULT_SECONDS 60
#define SPEED_AND_VOLUME_DEFAULT_PERCENT 100

// ---- Files and playback ------------------------------------------------------
#define FILE_PATH_MAX_LETTERS 32768
#define WORD_PLAYBACK_MARGIN_MS 70 // sound kept before and after a word

// ---- Conversation timing -----------------------------------------------------
#define AFTER_BOT_LINE_DELAY_MS 1500
#define KEPT_REPLY_MAX_SECONDS 60
#define AFTER_LEARNER_REPLY_DELAY_MS 1200
#define AFTER_HIDDEN_LINE_DELAY_MS 500

// ---- Voices ------------------------------------------------------------------
#define VOICE_PICTURE_COLUMNS 32
#define VOICE_PICTURE_SIZE 64
#define SPEAKER_PICTURE_SIZE 96

#define FONT_MISSING_LETTER 0xffff

// ---- License -----------------------------------------------------------------
#define LANGUAGE_COUNT 3
#define LICENSE_CHECK_INTERVAL_MS 60000

// ---- Result text -------------------------------------------------------------
#define FONT_UNITS_PER_POINT 20

// ---- Drawing of scrollbars ---------------------------------------------------
#define SCROLLBAR_PART_DOWN_ARROW 5
#define SCROLLBAR_PART_UP_ARROW 1
#define SCROLLBAR_PART_THUMB 3
#define CLASS_NAME_BUFFER_LETTERS 16

// ---- Windows and dialogs -----------------------------------------------------
#define PARENT_FOLDERS_TO_SEARCH 8
#define WINDOW_TITLE_BUFFER_LETTERS 100
#define KEY_WAS_ALREADY_DOWN (1L << 30) // bit in the lParam of WM_KEYDOWN

// ---- Devices -----------------------------------------------------------------
#define DEVICE_MICROPHONE 1
#define DEVICE_HEADPHONES 2
#define DEVICE_CAMERA 4
#define DEVICE_ALL (DEVICE_MICROPHONE | DEVICE_HEADPHONES | DEVICE_CAMERA)

// ---- Camera ------------------------------------------------------------------
#define FACE_PICTURE_SIZE 256
#define CAMERA_MIN_SIZE 96
#define CAMERA_MAX_SIZE 4096
#define FACE_FILE_MAX_BYTES 44000
#define CAMERA_REFRESH_MS 80
#define CAMERA_NO_PICTURE_MS 6000
#define CAMERA_BACKGROUND_COLOR 26, 27, 51 // red, green, blue

// ---- Test server connection --------------------------------------------------
#define SERVER_NUMBER_MAX 2147483647
#define MONITOR_CONNECT_TIMEOUT_MS 2000
#define MONITOR_ANSWER_TIMEOUT_MS 3000
#define SERVER_CONNECT_TIMEOUT_MS 5000
#define SERVER_SEND_TIMEOUT_MS 10000
#define SERVER_ANSWER_TIMEOUT_MS 15000
#define SERVER_READ_BUFFER_BYTES 8192
#define SERVER_ANSWER_MAX_BYTES 4194304
#define TEST_MAX_SENTENCES 100

// ---- Test monitoring ---------------------------------------------------------
#define INCIDENT_RETRY_MS 5000
#define DEVICE_CHECK_INTERVAL_MS 2000
#define TEST_STATE_CHECK_INTERVAL_MS 2000

// ---- Test room ---------------------------------------------------------------
#define INPUT_BUFFER_LETTERS 512
#define SECONDS_PER_MINUTE 60
#define SESSION_TOKEN_LETTERS 64

// ---- Saved settings, English.ini ---------------------------------------------
// Users lose the saved value if one of these names changes.
#define SETTINGS_SECTION L"Practice"
#define SETTING_FULL_SCREEN L"FullScreen"
#define SETTING_USER_NAME L"UserName"
#define SETTING_SERVER L"Server"
#define SETTING_SMALL_SIDEBAR L"CompactSidebar"
#define SETTING_THEME L"Theme"
#define SETTING_GRADE L"Grade"

// ---- Window hooks ------------------------------------------------------------
// Numbers of the message handlers added with SetWindowSubclass
#define HOOK_BEHAVIOR 1
#define HOOK_HOVER 2
#define HOOK_SCROLLBARS 3
