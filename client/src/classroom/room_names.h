#pragma once
// Names used by the test room instead of quoted text. A misspelled macro is a
// compile error, while misspelled text would only fail when the app runs.

// What the client is doing now (room.action). Used only inside the client.
#define ROOM_ACTION_SIGN_IN             "login"    // signing in
#define ROOM_ACTION_SIGN_OUT            "logout"   // signing out
#define ROOM_ACTION_CHANGE_PASSWORD     "password" // changing the password
#define ROOM_ACTION_LIST_TESTS          "tests"    // loading the list of tests
#define ROOM_ACTION_LIST_MATERIALS      "library"  // loading the study materials
#define ROOM_ACTION_CHECK_FACE          "face"     // checking the photo before entry
#define ROOM_ACTION_ENTER               "enter"    // entering a test
#define ROOM_ACTION_RESUME              "resume"   // entering again after a lost connection
#define ROOM_ACTION_START               "start"    // starting the timer
#define ROOM_ACTION_RECORD              "record"   // recording and recognizing an answer
#define ROOM_ACTION_SAVE_ANSWER         "save"     // saving an answer
#define ROOM_ACTION_FINISH              "finish"   // ending and submitting the test
#define ROOM_ACTION_TIME_UP             "timeout"  // submitting after the time ran out
#define ROOM_ACTION_CHECK_PRONUNCIATION "phones"   // checking pronunciation on this computer
#define ROOM_ACTION_PLAY_EXAMPLE        "example"  // playing a study material

// State of a test. The server uses the same text, so change both together.
#define TEST_STAGE_ENTERED    "entered"    // the student opened the test
#define TEST_STAGE_RECEIVED   "received"   // the questions arrived, the timer has not started
#define TEST_STAGE_STARTED    "started"    // the student is answering
#define TEST_STAGE_ENDED      "ended"      // no more answers are accepted
#define TEST_STAGE_EVALUATING "evaluating" // the server is scoring
#define TEST_STAGE_SUBMITTED  "submitted"  // the score is ready

// Events reported to the teacher. The server uses the same text.
#define INCIDENT_CONNECTION_LOST     "connection_lost"
#define INCIDENT_CONNECTION_RESTORED "connection_restored"
#define INCIDENT_MICROPHONE_LOST     "microphone_lost"
#define INCIDENT_HEADPHONES_LOST     "headphones_lost"
#define INCIDENT_CAMERA_LOST         "camera_lost"
#define INCIDENT_DEVICE_CHECK_ERROR  "device_check_error"
#define INCIDENT_REQUEST_ERROR       "request_error"
#define INCIDENT_SAVE_ERROR          "save_error"
#define INCIDENT_RECORD_ERROR        "record_error"
#define INCIDENT_SUBMIT_ERROR        "submit_error"
#define INCIDENT_CLIENT_EXIT         "client_exit"
#define INCIDENT_STUDENT_LEFT        "left"
