#pragma once
// Shapes of the icons. Change the numbers here to change how an icon looks.
//
// Every icon is drawn on a 20 x 20 grid: 0, 0 is the top left corner and
// 10, 10 is the middle. Icons grow with the Windows display scale.
//
//  * _LINES    {x1, y1, x2, y2}                     lines from point to point
//  * _BOXES    {left, top, width, height}           rectangles
//  * _CIRCLES  {left, top, width, height}           circles and ovals
//  * _ARCS     {left, top, width, height, start, length}
//              part of a circle in degrees: 0 is right, 90 bottom, 180 left, 270 top
//  * _POINTS   Point(x, y)                          corners of a filled shape

#define ICON_LINE_WIDTH 1.8f

// Angles of arcs in degrees
#define ANGLE_RIGHT 0
#define ANGLE_BOTTOM 90
#define ANGLE_LEFT 180
#define ANGLE_TOP 270
#define ANGLE_QUARTER_TURN 90

// ---- Moving between pages and sentences -------------------------------------
#define ICON_PREVIOUS_LINES {14, 3, 6, 10}, {6, 10, 14, 17}
#define ICON_NEXT_LINES {6, 3, 14, 10}, {14, 10, 6, 17}

// Back: an arrow that turns to the left
#define ICON_BACK_LINES {8, 2, 2, 8}, {2, 8, 8, 14}, {2, 8, 10, 8}, {18, 16, 18, 18}
#define ICON_BACK_ARCS {2, 8, 16, 16, 270, 90}

// ---- Sidebar pages ----------------------------------------------------------
// Home: roof, walls and door
#define ICON_HOME_LINES                                                                            \
    {1, 9, 10, 1}, {10, 1, 19, 9}, {4, 7, 4, 18}, {4, 18, 16, 18}, {16, 18, 16, 7}, {8, 18, 8, 12}, \
        {8, 12, 12, 12}, {12, 12, 12, 18}

// Reading study: an open book
#define ICON_BOOK_BOXES {1, 3, 9, 14}, {10, 3, 9, 14}
#define ICON_BOOK_LINES {10, 17, 10, 19}

// Conversation: a message bubble with one line of text
#define ICON_TALK_LINES                                                                            \
    {2, 3, 18, 3}, {18, 3, 18, 15}, {18, 15, 9, 15}, {9, 15, 4, 19}, {4, 19, 4, 15}, {4, 15, 2, 15}, \
        {2, 15, 2, 3}, {6, 9, 14, 9}

// Test room: a list on a sheet of paper
#define ICON_TEST_BOXES {2, 1, 16, 18}

// Settings: two sliders
#define ICON_SETTINGS_LINES {2, 5, 11, 5}, {17, 5, 18, 5}, {2, 14, 2, 14}, {8, 14, 18, 14}
#define ICON_SETTINGS_CIRCLES {12, 3, 4, 4}, {3, 12, 4, 4}

// ---- Playing and recording --------------------------------------------------
#define ICON_PLAY_POINTS Point(5, 3), Point(17, 10), Point(5, 17)
#define ICON_SKIP_POINTS Point(2, 3), Point(14, 10), Point(2, 17)
#define ICON_SKIP_LINES {17, 3, 17, 17}
#define ICON_PAUSE_BOXES {4, 3, 4, 14}, {12, 3, 4, 14}
#define ICON_STOP_BOXES {4, 4, 12, 12}

#define ICON_MICROPHONE_LINES {7, 4, 7, 9}, {13, 4, 13, 9}, {10, 15, 10, 19}, {7, 19, 13, 19}
#define ICON_MICROPHONE_ARCS {7, 1, 6, 6, 180, 180}, {7, 6, 6, 6, 0, 180}, {4, 3, 12, 12, 0, 180}

// Example and sound devices: headphones
#define ICON_HEADPHONES_ARCS {2, 2, 16, 16, 180, 180}
#define ICON_HEADPHONES_BOXES {2, 10, 4, 7}, {14, 10, 4, 7}

// My voice: five sound bars
#define ICON_SOUND_LINES                                                                           \
    {2, 7, 2, 13}, {6, 4, 6, 16}, {10, 1, 10, 19}, {14, 5, 14, 15}, {18, 2, 18, 18}

// Open a sound file: two music notes
#define ICON_MUSIC_LINES {7, 15, 7, 5}, {7, 5, 17, 2}, {17, 2, 17, 12}
#define ICON_MUSIC_CIRCLES {1, 13, 7, 6}, {11, 10, 7, 6}

// ---- Actions ----------------------------------------------------------------
// Send: a paper plane
#define ICON_SEND_LINES                                                                            \
    {1, 8, 19, 1}, {19, 1, 12, 19}, {12, 19, 8, 12}, {8, 12, 1, 8}, {8, 12, 18, 2}

// Save: a floppy disk
#define ICON_SAVE_BOXES {2, 2, 16, 16}, {6, 2, 8, 5}, {6, 12, 8, 6}

#define ICON_LOCK_BOXES {3, 8, 14, 10}
#define ICON_LOCK_ARCS {6, 1, 8, 12, 180, 180}
#define ICON_LOCK_LINES {10, 12, 10, 14}

#define ICON_REFRESH_ARCS {3, 3, 14, 14, 0, 320}
#define ICON_REFRESH_LINES {16, 1, 16, 6}, {16, 6, 11, 6}

// Copy: two sheets
#define ICON_COPY_BOXES {7, 7, 11, 11}
#define ICON_COPY_LINES {13, 4, 13, 2}, {13, 2, 2, 2}, {2, 2, 2, 13}, {2, 13, 4, 13}

// Own sentence: a pencil
#define ICON_PENCIL_LINES                                                                          \
    {2, 18, 3, 13}, {3, 13, 15, 1}, {15, 1, 19, 5}, {19, 5, 7, 17}, {7, 17, 2, 18}, {12, 4, 16, 8}

#define ICON_LIST_LINES                                                                            \
    {5, 5, 6, 5}, {10, 5, 15, 5}, {5, 10, 6, 10}, {10, 10, 15, 10}, {5, 15, 6, 15}, {10, 15, 15, 15}

// Scores: three bars on a line
#define ICON_SCORE_LINES {2, 18, 18, 18}, {5, 14, 5, 10}, {10, 14, 10, 3}, {15, 14, 15, 7}

// Prepare models: a lightning bolt
#define ICON_PREPARE_LINES                                                                         \
    {12, 1, 3, 11}, {3, 11, 9, 11}, {9, 11, 8, 19}, {8, 19, 17, 9}, {17, 9, 11, 9}, {11, 9, 12, 1}

// Language: a globe
#define ICON_GLOBE_CIRCLES {1, 1, 18, 18}, {6, 1, 8, 18}
#define ICON_GLOBE_LINES {1, 10, 19, 10}

// Any other button: a check mark in a circle
#define ICON_CHECK_CIRCLES {1, 1, 18, 18}
#define ICON_CHECK_LINES {5, 10, 9, 14}, {9, 14, 15, 7}

// ---- Sidebar open and close -------------------------------------------------
// A window with a side panel. The arrow points to where the panel will move.
#define ICON_PANEL_LINE_WIDTH 1.6f
#define ICON_PANEL_FRAME 1.f, 2.f, 18.f, 16.f, 4.f // left, top, width, height, corner radius
// Filled panel while the sidebar is open
#define ICON_PANEL_FILL_LEFT 3.5f
#define ICON_PANEL_FILL_TOP 4.5f
#define ICON_PANEL_FILL_RIGHT 8.f
#define ICON_PANEL_FILL_BOTTOM 15.5f
#define ICON_PANEL_FILL_RADIUS 2.f
#define ICON_PANEL_SHADE_FROM 3.f, 4.f // the color changes between these two points
#define ICON_PANEL_SHADE_TO 8.f, 16.f
// Thin line while the sidebar is closed
#define ICON_PANEL_CLOSED_LINE 6.5f, 6.5f, 6.5f, 13.5f
#define ICON_PANEL_CLOSE_ARROW PointF(14.2f, 7.3f), PointF(11.5f, 10.f), PointF(14.2f, 12.7f)
#define ICON_PANEL_OPEN_ARROW PointF(11.8f, 7.3f), PointF(14.5f, 10.f), PointF(11.8f, 12.7f)
