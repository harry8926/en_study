#pragma once
// Names for the numbers and files of the speech code. This header has no Windows
// parts because the core tests also use it on Linux.
//
//  * _SAMPLES counts sound samples. 16 samples are one millisecond.
//  * _LEVEL is the size of a 16-bit sample, 0 to 32768.
//  * Values marked "fixed" belong to a model or a file format. Changing them
//    breaks scoring or reading.

// ---- Sound format (fixed) ---------------------------------------------------
#define AUDIO_SAMPLES_PER_SECOND 16000
#define AUDIO_SAMPLES_PER_MS (AUDIO_SAMPLES_PER_SECOND / 1000)
#define AUDIO_BITS_PER_SAMPLE 16
#define AUDIO_BYTES_PER_SAMPLE (AUDIO_BITS_PER_SAMPLE / 8)
#define AUDIO_CHANNELS 1
#define SAMPLE_LIMIT 32768 // 16-bit samples are -32768 to 32767
#define SAMPLES_OF_MS(ms) ((ms) * AUDIO_SAMPLES_PER_MS)
#define SAMPLES_OF_SECONDS(seconds) ((seconds) * AUDIO_SAMPLES_PER_SECOND)
#define MS_PER_SECOND 1000

// ---- Length of recordings ---------------------------------------------------
#define RECORDING_MAX_SECONDS 15 // longest recording of one sentence, fixed by the sound model
#define RECORDING_MAX_SAMPLES SAMPLES_OF_SECONDS(RECORDING_MAX_SECONDS)
#define REPLY_TIME_MAX_SECONDS 3600
#define REPLY_MIN_SAMPLES SAMPLES_OF_MS(200)   // shorter replies count as no speech
#define SCORING_MIN_SAMPLES SAMPLES_OF_MS(300) // sounds are not scored in shorter replies
#define AUTO_REPLY_MIN_SECONDS 5
#define AUTO_REPLY_EXTRA_SECONDS 3 // added to one second for every word

// ---- Microphone -------------------------------------------------------------
#define MICROPHONE_BUFFER_COUNT 4
#define MICROPHONE_BUFFER_SAMPLES SAMPLES_OF_MS(50)
#define MICROPHONE_LOST_MS 3000   // no sound data for this time is an error
#define MICROPHONE_QUIET_LEVEL 115 // average level of silence
#define MICROPHONE_KEPT_SILENCE_SAMPLES SAMPLES_OF_MS(200)
#define MICROPHONE_EXTRA_SAMPLES SAMPLES_OF_MS(400) // allowed above the longest recording
#define SPEECH_START_LEVEL 300 // the first and last louder samples limit the reply
#define SPEECH_MIN_SAMPLES 1800
#define SPEECH_MARGIN_SAMPLES SAMPLES_OF_MS(200) // kept before and after the speech
#define SOUND_WAIT_MS 30

// ---- Level bars -------------------------------------------------------------
#define LEVEL_MAX 100
#define MICROPHONE_LEVEL_DIVISOR 16 // smaller numbers give higher bars
#define PLAYBACK_LEVEL_DIVISOR 180
#define PLAYBACK_LEVEL_SAMPLES SAMPLES_OF_MS(40)
#define PLAYBACK_LATE_SAMPLES SAMPLES_OF_SECONDS(3) // the speaker failed if it is later
#define VOLUME_MAX_PERCENT 100

// ---- Silent recordings ------------------------------------------------------
#define SILENCE_LEVEL 100
#define SILENCE_BLOCK_SAMPLES SAMPLES_OF_MS(20)

// ---- WAV files --------------------------------------------------------------
#define WAV_HEADER_BYTES 44 // fixed
#define WAV_MAX_BYTES_PER_SECOND 192000
#define WAV_EXTRA_BYTES 1048576 // for other data in the file
#define WAV_MIN_SAMPLE_RATE 8000
#define WAV_MAX_SAMPLE_RATE 96000

// ---- Voices -----------------------------------------------------------------
#define ENGLISH_VOICE_COUNT 904 // LibriTTS voices 0 to 903
#define ENGLISH_VOICE_MAX_DIGITS 3
#define MANDARIN_VOICE_COUNT 174
#define SPEAKER_COUNT 3 // Anna, Ben and Clara

// ---- Generated examples kept in memory --------------------------------------
#define EXAMPLE_CACHE_COUNT 3
#define EXAMPLE_CACHE_MAX_SECONDS 30

// ---- Speech recognition -----------------------------------------------------
#define SPEECH_THREADS 2
#define RECOGNITION_PART_SECONDS 24 // long recordings are recognized in parts

// ---- Sound model, HuBERT (fixed) --------------------------------------------
#define PHONE_COUNT 39
#define PHONE_BLANK 40 // "no sound" output
#define PHONE_MODEL_OUTPUTS 43
#define PHONE_FRAME_MS 20
#define PHONE_FRAME_SAMPLES SAMPLES_OF_MS(PHONE_FRAME_MS)
#define PHONE_MODEL_MAX_FRAMES (RECORDING_MAX_SAMPLES / PHONE_FRAME_SAMPLES)
#define TOO_QUIET_VARIANCE 1e-6
#define VARIANCE_OFFSET 1e-7

// A complete unit is cut into parts at the quietest place between these times.
#define PART_CUT_FROM_SAMPLES SAMPLES_OF_SECONDS(10)
#define PART_CUT_UNTIL_SAMPLES SAMPLES_OF_MS(14600)
#define PART_CUT_HALF_WINDOW_SAMPLES SAMPLES_OF_MS(50)

// Speech is not aligned if fewer sounds are found or more of them are wrong.
#define ALIGN_MIN_PHONES 3
#define ALIGN_MAX_DIFFERENCE 0.65 // part of all sounds

// ---- Scores -----------------------------------------------------------------
#define SCORE_MAX 100
#define BASIC_SOUND_WEIGHT .7 // Basic pronunciation: sound and word match
#define BASIC_WORDS_WEIGHT .3
#define SIMILARITY_MAX_SECONDS 180 // longer recordings are not compared
// Points out of 10 for each message
#define FEEDBACK_EXCELLENT_POINTS 10
#define FEEDBACK_CONGRATULATIONS_POINTS 8
#define FEEDBACK_GOOD_POINTS 6
#define FEEDBACK_NORMAL_POINTS 4

// ---- Sound similarity (basic.cpp) -------------------------------------------
#define SIMILARITY_WINDOW_SAMPLES SAMPLES_OF_MS(25)
#define SIMILARITY_STEP_SAMPLES SAMPLES_OF_MS(20)
#define SIMILARITY_FFT_SIZE 512 // a power of two, not smaller than the window
#define SIMILARITY_BANDS 26
#define SIMILARITY_FEATURES 12 // values that describe one step
#define SIMILARITY_MIN_STEPS 8 // shorter sounds get 0
#define HAMMING_BASE .54       // shape of the window, fixed
#define HAMMING_WAVE .46
#define PRE_EMPHASIS .97 // makes high tones stronger
// Mel scale: 700 Hz base, bands from 100 to 7200 Hz
#define MEL_BASE_HZ 700.
#define MEL_LOWEST_HZ 100.
#define MEL_HIGHEST_HZ 7200.
#define ACTIVE_MIN_POWER .0004 // quieter steps are left out
#define ACTIVE_POWER_PART .0005 // of the loudest step
#define MIN_BAND_ENERGY 1e-12
#define MIN_FEATURE_LENGTH .0001
#define STRETCH_COST .06 // for speaking faster or slower than the example
#define COVERAGE_FACTOR 1.5 // no loss until one recording is this much longer

// ---- Lessons ----------------------------------------------------------------
// Limits of study.json and conversation.json. The window has a button for each possible grade and unit.
#define GRADES_MAX 20
#define UNITS_MAX 40 // in one grade
#define SENTENCES_MAX 100 // in one unit
#define MP3_NAME_MIN_LETTERS 5 // one letter and .mp3
#define MP3_NAME_MAX_LETTERS 128
#define MP3_NUMBER_DIGITS 3 // 001.mp3

// ---- Dictionaries (fixed) ---------------------------------------------------
#define HASH_FACTOR 31
#define READING_BUCKETS 65536
#define READING_OFFSET_BYTES 4
#define READING_MAX_BYTES 65536
#define CHINESE_WORD_MAX_LETTERS 10
#define CMU_BUCKETS 4096

// ---- Letters ----------------------------------------------------------------
#define IS_CHINESE_CHARACTER(letter) ((letter) >= 0x3400 && (letter) <= 0x9fff)
#define IS_RUSSIAN_LETTER(letter) ((letter) >= 0x400 && (letter) <= 0x4ff)
#define IS_RUSSIAN_CAPITAL(letter) ((letter) >= 0x410 && (letter) <= 0x42f) // without capital Yo
#define IS_RUSSIAN_SMALL(letter) ((letter) >= 0x430 && (letter) <= 0x44f)   // without small yo
#define RUSSIAN_CAPITAL_YO 0x401
#define RUSSIAN_SMALL_YO 0x451
#define RUSSIAN_SMALL_YE 0x435
#define CAPITAL_TO_SMALL 32 // for English and Russian letters
#define LEFT_QUOTE 0x2018
#define RIGHT_QUOTE 0x2019

// UTF-8 text uses one byte for English, two for Russian and three for Chinese.
#define UTF8_CHINESE_BYTES 3
#define UTF8_RUSSIAN_BYTES 2
#define UTF8_IS_ONE_BYTE(first) ((first) < 128)
#define UTF8_STARTS_TWO(first) (((first) & 224) == 192)
#define UTF8_STARTS_THREE(first) (((first) & 240) == 224)
#define UTF8_CONTINUES(byte) (((byte) & 192) == 128)
#define UTF8_LETTER_OF_TWO(a, b) ((((a) & 31) << 6) | ((b) & 63))
#define UTF8_LETTER_OF_THREE(a, b, c) ((((a) & 15) << 12) | (((b) & 63) << 6) | ((c) & 63))
#define UTF8_FIRST_BYTE(letter) char(192 | ((letter) >> 6)) // of a two-byte letter
#define UTF8_SECOND_BYTE(letter) char(128 | ((letter) & 63))
#define UTF8_STARTS_CHINESE(a, b) ((a) >= 0xe3 && (a) <= 0xe9 && ((a) != 0xe3 || (b) >= 0x90))
#define UTF8_STARTS_RUSSIAN(a) ((a) == 0xd0 || (a) == 0xd1)
#define UTF8_FILE_MARK "\xef\xbb\xbf"
#define UTF8_FILE_MARK_BYTES 3
#define UTF8_SMALL_YO "\xd1\x91"
#define UTF8_STRESS_MARK "\xcc\x81"

// ---- eSpeak NG interface (fixed) --------------------------------------------
#define ESPEAK_SYNCHRONOUS 2
#define ESPEAK_DONT_EXIT 0x8000
#define ESPEAK_TEXT_UTF8 1
#define ESPEAK_IPA 2
#define ESPEAK_PHONE_SEPARATOR '|'
#define ESPEAK_SEPARATED_PHONES (1 | (ESPEAK_PHONE_SEPARATOR << 8))

// ---- Encrypted model files (fixed) ------------------------------------------
// Mark, key number, nonce, check value, then the encrypted model
#define MODEL_FILE_MARK "EPM1"
#define MODEL_MARK_BYTES 4
#define MODEL_AUTH_BYTES (MODEL_MARK_BYTES + 1)
#define MODEL_NONCE_BYTES 12
#define MODEL_TAG_BYTES 16
#define MODEL_NONCE_START MODEL_AUTH_BYTES
#define MODEL_TAG_START (MODEL_NONCE_START + MODEL_NONCE_BYTES)
#define MODEL_HEADER_BYTES (MODEL_TAG_START + MODEL_TAG_BYTES)
#define MODEL_KEY_BYTES 32
#define MODEL_FILE_MAX_BYTES (256 * 1024 * 1024)
#define MODEL_GUID_LETTERS 40
#define UTF8_MAX_BYTES_PER_LETTER 4
// Which key opens which model
#define MODEL_KEY_PRONUNCIATION 0
#define MODEL_KEY_VOICE 1
#define MODEL_KEY_ENCODER 2
#define MODEL_KEY_DECODER 3
#define MODEL_KEY_COUNT 4

// ---- Folders ----------------------------------------------------------------
#define FOLDER_SHARED_DATA "coredata/"
#define FOLDER_INSTALLED_DATA "app/src/main/assets/"
#define FOLDER_INSTALLED_MODELS "models/"
#define FOLDER_PROJECT "encd/"
#define FOLDER_OLD_PROJECT "english/"
#define FOLDER_ENGLISH "en/"
#define FOLDER_RUSSIAN "ru/"
#define FOLDER_MANDARIN "zh/"
#define FOLDER_VOICE "voice/"
#define FOLDER_SEVERAL_VOICES "multi/"
#define FOLDER_RECOGNITION "asr/"
#define FOLDER_MATERIALS "materials/"
#define FOLDER_STUDY "study/"
#define FOLDER_CONVERSATION "conversation/"
#define FOLDER_ESPEAK_DATA "voice/espeak-ng-data"

// ---- Files ------------------------------------------------------------------
#define FILE_PROJECT "EnglishPractice.sln"
#define FILE_PRONUNCIATION_MODEL "study/hubert.onnx"
#define FILE_LESSON_WORDS "study/lexicon.txt"
#define FILE_CMU_DICTIONARY "en/cmudict.dict"
#define FILE_STUDY "study.json" // grades, units and sentences of Study
#define FILE_CONVERSATION "conversation.json" // the same for Conversation
#define FILE_READINGS "readings.idx"
#define FILE_CHINESE_VARIANTS "variants.txt"
#define FILE_TOKENS "tokens.txt"
#define FILE_VOICE_LEXICON "lexicon.txt"
#define FILE_PHONE_RULES "phone.fst"
#define FILE_DATE_RULES "date.fst"
#define FILE_NUMBER_RULES "number.fst"
#define FILE_ENGLISH_VOICE "en_US-libritts-high.onnx"
#define FILE_RUSSIAN_VOICE "ru_RU-irina-medium.onnx"
#define FILE_MANDARIN_VOICE "zh_CN-huayan-medium.onnx"
#define FILE_SINGLE_VOICE_START "en_US-" // then the name of the voice
#define FILE_SINGLE_VOICE_END "-medium.onnx"
#define FILE_OTHER_VOICE "model.onnx"
#define FILE_WHISPER_START "whisper/tiny.en-"
#define FILE_ENCODER "encoder.int8.onnx"
#define FILE_WHISPER_DECODER "decoder.int8.onnx"
#define FILE_DECODER "decoder.onnx"
#define FILE_JOINER "joiner.int8.onnx"
#define FILE_MANDARIN_RECOGNITION "model.int8.onnx"
#define MP3_ENDING ".mp3"
