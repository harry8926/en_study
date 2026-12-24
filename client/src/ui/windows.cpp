#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#define NOMINMAX
#include <windows.h>
#ifndef LOAD_LIBRARY_SEARCH_SYSTEM32
#define LOAD_LIBRARY_SEARCH_SYSTEM32 0x00000800
#endif
#include <richedit.h>
#include <commctrl.h>
#include <uxtheme.h>
#include "themes.h"
#include "ui_metrics.h"
#include "window_mode.h"
#include <algorithm>
// Older Windows SDK GDI+ headers call min and max without qualification.
using std::max;
using std::min;
#include <gdiplus.h>
#include "images.h"
#include "../../resource.h"
#include <commdlg.h>
#include <shlobj.h>
#include "../speech/audio_win.h"
#include "worker.h"
#include "../licensing/license.h"
#include "../classroom/classroom.h"

#include <map>
#include <memory>
#include <fstream>
#include <ctime>
#include <numeric>
#include <sstream>
#include <iomanip>
#include <utility>
#include <cmath>

using namespace std;
using namespace practice;
int connectedTestDevices();
bool captureFace(HWND parent, std::string &jpeg);
bool checkDevices(HWND parent, bool beforeTest);

static INT_PTR CALLBACK passwordDialog(HWND dialog, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_INITDIALOG) {
        SetWindowLongPtrW(dialog, DWLP_USER, lp);
        for (int id = IDC_CURRENT_PASS; id <= IDC_CONFIRM_PASS; ++id)
            SendDlgItemMessageW(dialog, id, EM_SETLIMITTEXT, PASSWORD_MAX_LETTERS, 0);
        return TRUE;
    }
    if (msg == WM_COMMAND && LOWORD(wp) == IDCANCEL) {
        EndDialog(dialog, IDCANCEL);
        return TRUE;
    }
    if (msg != WM_COMMAND || LOWORD(wp) != IDOK)
        return FALSE;
    wchar_t current[PASSWORD_MAX_LETTERS + 1] = {}, next[PASSWORD_MAX_LETTERS + 1] = {},
        confirm[PASSWORD_MAX_LETTERS + 1] = {};
    GetDlgItemTextW(dialog, IDC_CURRENT_PASS, current, PASSWORD_MAX_LETTERS + 1);
    GetDlgItemTextW(dialog, IDC_NEW_PASS, next, PASSWORD_MAX_LETTERS + 1);
    GetDlgItemTextW(dialog, IDC_CONFIRM_PASS, confirm, PASSWORD_MAX_LETTERS + 1);
    const wchar_t *error = NULL;
    if (!current[0] || wcslen(next) < PASSWORD_MIN_LETTERS)
        error = uiText(IDS_PASSWORD_HINT);
    else if (wcscmp(next, confirm))
        error = uiText(IDS_PASSWORDS_DO_NOT_MATCH);
    else if (!wcscmp(next, current))
        error = uiText(IDS_CHOOSE_A_DIFFERENT_PASSWORD);
    else
        try {
            classroom::Object &body =
                *reinterpret_cast<classroom::Object *>(GetWindowLongPtrW(dialog, DWLP_USER));
            body["currentPassword"] = classroom::Json(classroom::utf8(current));
            body["newPassword"] = classroom::Json(classroom::utf8(next));
        } catch (...) {
            error = uiText(IDS_UNABLE_TO_READ_THE_PASSWORD);
        }
    SecureZeroMemory(current, sizeof current);
    SecureZeroMemory(next, sizeof next);
    SecureZeroMemory(confirm, sizeof confirm);
    if (error)
        MessageBoxW(dialog, error, uiText(IDS_CHANGE_PASSWORD), MB_OK | MB_ICONWARNING);
    else
        EndDialog(dialog, IDOK);
    return TRUE;
}

namespace {
enum Id {
    Study = 101,
    Talk,
    UnitBox,
    LineBox,
    Role,
    Evaluation,
    Timer,
    Seconds,
    HideBots,
    HideMine,
    VoiceA,
    VoiceB,
    VoiceC,
    Speed,
    Volume,
    Prev,
    Next,
    Example,
    Replay,
    WordBox,
    WordPlay,
    MainAction,
    Pause,
    Skip,
    End,
    Results,
    OpenWave,
    Options,
    Done,
    Devices,
    ThemeBox,
    Anna,
    Ben,
    Clara,
    LanguageBox,
    LicensePage,
    InstallId,
    CopyId,
    ModelRequest,
    Activate,
    ContinuePractice,
    TestRoom,
    ServerUrl,
    StudentName,
    StudentPass,
    RoomList,
    RoomAction,
    RoomBack,
    RoomLibrary,
    RoomRefresh,
    RoomPassword,
    PickEnglish,
    PickRussian,
    PickChinese,
    PickLicense,
    SentenceList,
    ReviewSwitch,
    Home,
    StudyBack,
    HideStudy,
    ScoreDetails,
    DefaultRole,
    UseMyVoices,
    IpaSource,
    CustomSentence,
    CustomText,
    StudyProgress,
    StudyDelay,
    StudyGoal,
    AudioSource,
    PickMP3,
    ModelA,
    ModelB,
    ModelC,
    PersonScore,
    RoomDetails,
    RoomPrevious,
    RoomNext,
    RoomReport,
    CueBack,
    CueNext,
    ReviewChat,
    ReviewScores,
    CheckMic,
    BotFirst,
    MineFirst,
    EnablePrepare,
    Prepare,
    FullScreen,
    GenerateAhead,
    SidebarToggle,
    UserName,
    PageScroll,
    UnitScroll,
    FirstGrade = 300,
    FirstCard = 400,
    FirstUnit = 500
};

struct Task {
    enum Value { None, Sample, Playback, Record, Bot, Probe, PrepareModels };
};

struct Outcome {
    Audio audio;
    Report report;
};

wstring wide(const string &s) {
    if (s.empty())
        return wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
    wstring w(n, L' ');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), &w[0], n);
    return w;
}

wstring num(int n) {
    wostringstream out;
    out << n;
    return out.str();
}

RECT bounds(int x, int y, int r, int b) {
    RECT rect = {x, y, r, b};
    return rect;
}

void fill(HDC dc, RECT r, COLORREF color) {
    auto b = CreateSolidBrush(color);
    FillRect(dc, &r, b);
    DeleteObject(b);
}

#include "startup.h"

struct App : Palette {
    StartupSplash &startup;
    WindowMode display;

    explicit App(StartupSplash &splash)
        : Palette(themes[0]), startup(splash), onLicense(false), picking(true),
          currentLanguage(Language::English), nextCheck(0), window(NULL), normal(NULL), bold(NULL),
          large(NULL), title(NULL), surfaceBrush(CreateSolidBrush(surface)),
          editBrush(NULL), editColor(surface), dpi(UI_STANDARD_DPI), width(0), height(0),
          viewHeight(0), pageTop(0), railTop(0), pageKey(-1), railKey(-1), wheelRest(0), grade(0), catalog(true),
          review(false), silent(false), detailRun(0), summaryStart(0), study(true), running(false),
          paused(false), finished(false), showingScore(false), followChat(false), turnStage(Waiting), turn(0),
          mark(-1), personal(-1), advanceAt(0), scoredAt(0), studyNextAt(0), job(Task::None), smallFont(NULL),
          brand(NULL), tooltip(NULL), editing(false), hot(NULL), after(After::None) {
        std::fill(bars.begin(), bars.end(), 0);
    }

#include "avatars.inl"

    licensing::License entitlement;
    bool onLicense, picking;
    Language::Value currentLanguage;
    wstring pickerMessage, licenseError, pendingWave;
    ULONGLONG nextCheck;
    wstring licenseMessage;
    HWND window;
    map<int, HWND> controls;
    HFONT normal, bold, large, title;
    map<HFONT, HFONT> hanFonts;
    wstring hanFamily;
    HBRUSH surfaceBrush, editBrush;
    COLORREF editColor;
    Lessons lessons; // grades, units and sentences of the current language
    unique_ptr<Speech> speech;
    wstring ini;
    int dpi, width, height;
    int grade;
    bool catalog, review, silent;

    bool silentReview() const { return study && !catalog && review && silent; }

    size_t detailRun;
    int summaryStart;
    bool study, running, paused, finished;
    bool showingScore;
    static const int UnitSlots = UNITS_MAX;
    bool followChat;

    enum TurnStage { Waiting, Announced, Revealed } turnStage;

    int turn, mark, personal;
    ULONGLONG advanceAt, scoredAt, studyNextAt;
    vector<double> scores, textScores, soundScores;

    struct Attempt {
        int index;
        bool skipped;
        Report report;
        Audio audio;
    };

    vector<Attempt> reviews;
    wstring status;
    Task::Value job;
    Control control;
    Worker<Outcome> work;
    // The speech worker publishes this once before synthesizing reference audio.
    SharedValue scoreReady, preparePercent;
    Outcome preview;

    void publishScore(const Report &result) {
        preview.report = result;
        scoreReady = true;
    }

    Audio take;
    Report last;
    array<int, SOUND_WAVE_BAR_COUNT> bars;

    int px(int v) const { return MulDiv(v, dpi, UI_STANDARD_DPI); }

    HWND get(int id) const { return controls.at(id); }

    int selected(int id) const { return int(SendMessageW(get(id), CB_GETCURSEL, 0, 0)); }

    bool checked(int id) const { return SendMessageW(get(id), BM_GETCHECK, 0, 0) == BST_CHECKED; }

    int number(int id, int low, int high) const {
        BOOL ok = FALSE;
        int n = int(GetDlgItemInt(window, id, &ok, FALSE));
        return ok ? bounded(n, low, high) : low;
    }

    Unit personalUnit;
    wstring ipaGuide;
    vector<wstring> passageGuides;

    void cueLine(int index) {
        turn = bounded(index, 0, lineCount() - 1);
        if (turn < int(passageGuides.size()))
            ipaGuide = passageGuides[turn];
        HWND list = get(SentenceList);
        RECT row = {}, viewport = {};
        GetClientRect(list, &viewport);
        SendMessageW(list, LB_GETITEMRECT, turn + 1, reinterpret_cast<LPARAM>(&row));
        if (row.top < 0 || row.bottom > viewport.bottom)
            SendMessageW(list, LB_SETTOPINDEX, turn + 1, 0);
        InvalidateRect(list, NULL, FALSE);
        InvalidateRect(window, NULL, FALSE);
    }

    bool customStudy() const { return study && !catalog && grade == 0; }

    const Unit &unit() const { 
        if (customStudy())
            return personalUnit;
        // A grade can have fewer units than the previous one.
        int index = selected(UnitBox);
        return stories().at(index >= 0 && index < int(stories().size()) ? index : 0);
    }

    // Study and Conversation have separate lists of grades.
    const vector<Grade> &grades() const { return study ? lessons.study : lessons.conversation; }

    int gradeCount() const { return int(grades().size()); }

    int gradeRows() const { return (gradeCount() + GRADE_CARD_COLUMNS - 1) / GRADE_CARD_COLUMNS; }

    wstring gradeName(int level) const { return wide(grades().at(level - 1).name); }

    static wstring capitals(wstring text) {
        if (!text.empty())
            CharUpperBuffW(&text[0], DWORD(text.size()));
        return text;
    }

    // Units of a grade. Before one is chosen, those of the first grade.
    const vector<Unit> &gradeUnits(int level) const {
        return grades().at(max(level, 1) - 1).units;
    }

    const vector<Unit> &stories() const { return gradeUnits(grade); }

#include "sentence_dialog.inl"

#include "pronunciation_guides.inl"

    int lineCount() const { return int(unit().lines.size()); }

    bool allLines() const { return study && selected(LineBox) == lineCount(); }

    int studySeconds() const { return allLines() ? RECORDING_MAX_SECONDS * lineCount() : RECORDING_MAX_SECONDS; }

    const Line &line() const { return unit().lines.at(turn); }

    Language::Value language() const { return currentLanguage; }

#include "language_selection.inl"

    bool english() const { return language() == Language::English; }

    Mode::Value mode() const {
        return !english() ? Mode::Words : study ? Mode::Advanced : Mode::Value(selected(Evaluation));
    }

    int defaultRole() const { return bounded(selected(DefaultRole), 0, 2); }

    int roleOf(const Line &entry) const { return entry.speakerRole(defaultRole()); }

    bool hasRole(int role) const {
        for (size_t i = 0; i < unit().lines.size(); ++i)
            if (roleOf(unit().lines[i]) == role)
                return true;
        return false;
    }

    void ensureRole() {
        if (!study && !hasRole(selected(Role)))
            SendMessageW(get(Role), CB_SETCURSEL, roleOf(unit().lines.front()), 0);
    }

    bool mine() const { return study || roleOf(line()) == selected(Role); }

    bool hidden() const { return !study && checked(mine() ? HideMine : HideBots); }

    int pref(const wstring &key, int fallback) const {
        return int(GetPrivateProfileIntW(SETTINGS_SECTION, key.c_str(), fallback, ini.c_str()));
    }

    void save(const wstring &key, int value) {
        WritePrivateProfileStringW(SETTINGS_SECTION, key.c_str(), num(value).c_str(), ini.c_str());
    }

    wstring bestKey() const {
        wstring level = grade > 0 && grade != GRADE_WITH_OLD_NAMES ? SETTING_GRADE + num(grade) + L"." : wstring();
        return L"Best." + level + num(selected(UnitBox)) + L"." + num(selected(Role)) + L"." +
               num(english() ? selected(Evaluation) : 0) +
               (english() ? wstring() : L".Lang" + num(language()));
    }

#include "voices.inl"

#include "preferences.inl"

#include "fonts.inl"

    void add(int id, const wchar_t *type, const wchar_t *label, DWORD style) {
        auto w =
            CreateWindowExW(0, type, label, WS_CHILD | WS_VISIBLE | WS_TABSTOP | style, 0, 0, 0, 0, window,
                            reinterpret_cast<HMENU>(INT_PTR(id)), GetModuleHandleW(nullptr), nullptr);
        if (!w)
            throw runtime_error("Unable to create a Windows control.");
        controls[id] = w;
        // Buttons, text boxes and lists may paint outside their own area by default.
        // Turn that off, so that Settings can scroll them behind its header and footer.
        SetClassLongPtrW(w, GCL_STYLE, GetClassLongPtrW(w, GCL_STYLE) & ~LONG_PTR(CS_PARENTDC));
        if ((!lstrcmpiW(type, L"BUTTON") || !lstrcmpiW(type, L"COMBOBOX")) &&
            !SetWindowSubclass(w, hoverProc, HOOK_HOVER, reinterpret_cast<DWORD_PTR>(this)))
            throw runtime_error("Unable to initialize control hover.");
        SendMessageW(w, WM_SETFONT, reinterpret_cast<WPARAM>(normal), TRUE);
    }

    void item(int id, const wstring &text) {
        SendMessageW(get(id), CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str()));
    }

    void populateLines() {
        SendMessageW(get(LineBox), CB_RESETCONTENT, 0, 0);
        SendMessageW(get(SentenceList), LB_RESETCONTENT, 0, 0);
        const wchar_t *all = uiText(IDS_ALL_SENTENCES);
        SendMessageW(get(SentenceList), LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(all));
        for (int k = 0; k < lineCount(); ++k) {
            const Line &l = unit().lines[k];
            wstring text = num(k + 1) + L"   " + wide(names[roleOf(l)]);
            text += L"   \u00b7   " + wide(l.text);
            item(LineBox, text);
            SendMessageW(get(SentenceList), LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str()));
        }
        item(LineBox, all);
        SendMessageW(get(LineBox), CB_SETCURSEL, 0, 0);
    }

#include "activation.inl"

#include "create_controls.inl"

#include "../classroom/room.h"
#include "modern.h"

    void show(int id, bool visible) { ShowWindow(get(id), visible ? SW_SHOW : SW_HIDE); }

    void enable(int id, bool yes) { EnableWindow(get(id), yes); }

    void caption(int id, const wchar_t *s) {
        wchar_t old[CAPTION_BUFFER_LETTERS] = {};
        GetWindowTextW(get(id), old, CAPTION_BUFFER_LETTERS);
        if (wcscmp(old, s)) {
            SetWindowTextW(get(id), s);
            InvalidateRect(get(id), nullptr, TRUE);
        }
    }

    void sync() {
        bool busy = job != Task::None, idle = !busy && !running;
        if (measurePage())
            layout();
        updatePage(idle);
        updateBars();
        enable(Prev, idle && selected(LineBox) > 0);
        enable(Next, idle && selected(LineBox) < lineCount());
        caption(Example, allLines() ? uiText(IDS_PLAY_ALL) : uiText(IDS_HEAR_EXAMPLE));
        caption(ReviewSwitch, review ? uiText(IDS_SENTENCES) : uiText(IDS_SCORES));
        enable(ReviewSwitch, idle);
        enable(CheckMic, idle);
        enable(Replay, idle && !take.empty());
        enable(WordBox, idle && !last.words.empty());
        enable(WordPlay, idle && !last.words.empty());
        enable(Pause, running && !control.cancel);
        enable(Skip, running && !control.cancel);
        enable(End, running);
        caption(Pause, paused ? uiText(IDS_RESUME) : uiText(IDS_PAUSE));
        bool listening = job == Task::Record && control.phase == Phase::Listening && !control.submit;
        caption(MainAction, listening        ? uiText(IDS_SUBMIT_REPLY)
                            : busy           ? (study ? uiText(IDS_STOP) : uiText(IDS_WORKING))
                            : running        ? (paused ? uiText(IDS_RETRY_TURN) : uiText(IDS_NEXT_TURN))
                            : silentReview() ? uiText(IDS_TRY_AGAIN)
                            : study
                                ? (take.empty() ? (allLines() ? uiText(IDS_RECORD_ALL_SENTENCES)
                                                   : uiText(IDS_RECORD_MY_VOICE))
                                                : uiText(IDS_RECORD_AGAIN))
                            : finished ? uiText(IDS_PRACTICE_AGAIN)
                                       : uiText(IDS_START_CONVERSATION));
        enable(MainAction, job != Task::PrepareModels && !control.cancel &&
                               (listening || (busy && study) || (!busy && (!running || paused))));
        InvalidateRect(window, nullptr, FALSE);
    }

#include "rich_text.inl"

#include "session.inl"

#include "scoring.inl"

#include "conversation_review.h"

#include "study_review.inl"

#include "audio_files.inl"

#include "speech_jobs.inl"

#include "conversation.inl"

#include "playback_events.inl"

#include "commands.inl"

    ~App() {
        control.cancel = true;
        room.work.wait();
        if (work.valid())
            work.wait();
        for (auto it = hanFonts.begin(); it != hanFonts.end(); ++it)
            DeleteObject(it->second);
        HFONT fonts[] = {normal, bold, large, title, smallFont, brand};
        for (size_t q = 0; q < _countof(fonts); ++q) {
            HFONT h = fonts[q];
            DeleteObject(h);
        }
        DeleteObject(surfaceBrush);
        DeleteObject(editBrush);
    }
};

LRESULT CALLBACK procedure(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto app = reinterpret_cast<App *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    try {
        if (msg == WM_CREATE) {
            app = static_cast<App *>(reinterpret_cast<CREATESTRUCTW *>(lp)->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
            app->create(hwnd);
            return 0;
        }
        if (!app)
            return DefWindowProcW(hwnd, msg, wp, lp);
        switch (msg) {
        case WM_GETMINMAXINFO: {
            auto mm = reinterpret_cast<MINMAXINFO *>(lp);
            mm->ptMinTrackSize.x = app->px(UI_WINDOW_MIN_WIDTH);
            mm->ptMinTrackSize.y = app->px(UI_WINDOW_MIN_HEIGHT);
            return 0;
        }
        case WM_ACTIVATEAPP:
            if (!wp)
                app->cancelStudyNext();
            return 0;
        case WM_DISPLAYCHANGE:
            if (app->display.fullScreen())
                app->display.fitMonitor(hwnd);
            return 0;
        case WM_SIZE:
            if (wp != SIZE_MINIMIZED) {
                bool wasCompact = app->compact;
                app->layout();
                if (app->compact != wasCompact) {
                    // The sidebar has other controls and pictures in its narrow form.
                    app->sync();
                    RedrawWindow(hwnd, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN);
                }
                RedrawWindow(hwnd, NULL, NULL, RDW_UPDATENOW | RDW_ALLCHILDREN);
            }
            return 0;
        case WM_MOUSEWHEEL: {
            POINT at = {short(LOWORD(lp)), short(HIWORD(lp))};
            app->scrollWheel(GET_WHEEL_DELTA_WPARAM(wp), at);
            return 0;
        }
        case WM_TIMER:
            if (IsWindowEnabled(hwnd) || app->testActive())
                app->tick();
            return 0;
        case WM_COMMAND:
            app->command(LOWORD(wp), HIWORD(wp));
            // Show the new page at once instead of one control after another.
            if (HIWORD(wp) == BN_CLICKED)
                RedrawWindow(hwnd, NULL, NULL, RDW_UPDATENOW | RDW_ALLCHILDREN);
            return 0;
        case WM_NOTIFY:
            if (app->showHint(reinterpret_cast<NMHDR *>(lp)))
                return 0;
            break;
        case WM_MEASUREITEM: {
            auto d = reinterpret_cast<MEASUREITEMSTRUCT *>(lp);
            if (d->CtlType == ODT_LISTBOX) {
                d->itemHeight = app->px(UI_LIST_ROW_START_HEIGHT);
                return TRUE;
            }
            if (d->CtlType == ODT_COMBOBOX) {
                d->itemHeight = app->px(UI_DROPDOWN_LIST_ROW_HEIGHT);
                return TRUE;
            }
            break;
        }
        case WM_DRAWITEM: {
            auto &d = *reinterpret_cast<DRAWITEMSTRUCT *>(lp);
            if (d.CtlType == ODT_LISTBOX || d.CtlType == ODT_COMBOBOX) {
                if (d.itemID == UINT(-1) || (d.CtlType == ODT_COMBOBOX && (d.itemState & ODS_COMBOBOXEDIT)))
                    return TRUE;
                App::Canvas canvas(d.hDC, d.rcItem);
                DRAWITEMSTRUCT row = d;
                row.hDC = canvas.dc;
                if (canvas.bitmap)
                    OffsetRect(&row.rcItem, -d.rcItem.left, -d.rcItem.top);
                fill(row.hDC, row.rcItem, app->surface);
                if (d.CtlType == ODT_LISTBOX)
                    app->drawSentence(row);
                else
                    app->drawOption(row);
            } else
                app->drawButton(d);
            return TRUE;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT:
            app->paint();
            return 0;
        case WM_CTLCOLORLISTBOX:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORBTN:
        case WM_CTLCOLORSTATIC:
            SetTextColor(reinterpret_cast<HDC>(wp),
                         IsWindowEnabled(reinterpret_cast<HWND>(lp)) ? app->ink : app->muted);
            SetBkColor(reinterpret_cast<HDC>(wp), app->surface);
            if (msg == WM_CTLCOLOREDIT ||
                (msg == WM_CTLCOLORSTATIC && (GetDlgCtrlID(reinterpret_cast<HWND>(lp)) == InstallId ||
                                              GetDlgCtrlID(reinterpret_cast<HWND>(lp)) == Seconds))) {
                SetBkColor(reinterpret_cast<HDC>(wp), app->editColor);
                return reinterpret_cast<LRESULT>(app->editBrush);
            }
            return reinterpret_cast<LRESULT>(app->surfaceBrush);
        case WM_CLOSE:
            if (app->testActive())
                app->incident(INCIDENT_CLIENT_EXIT);
            app->control.cancel = true;
            app->settings(true);
            app->interrupt(App::After::Quit);
            return 0;
        case WM_DESTROY:
            KillTimer(hwnd, 1);
            PostQuitMessage(0);
            return 0;
        }
    } catch (const exception &e) {
        if (app && app->testActive())
            app->incident(INCIDENT_REQUEST_ERROR);
        MessageBoxW(hwnd, wide(e.what()).c_str(), uiText(IDS_MESSAGE_TITLE), MB_ICONERROR);
        if (msg == WM_CREATE)
            return -1;
        app->interrupt(App::After::Stop);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void locateAssets() {
    wchar_t file[FILE_PATH_MAX_LETTERS];
    if (!GetModuleFileNameW(nullptr, file, FILE_PATH_MAX_LETTERS))
        throw runtime_error("Cannot locate EnglishPractice.exe.");
    wstring root(file);
    for (int i = 0; i < PARENT_FOLDERS_TO_SEARCH; i++) {
        size_t cut = root.find_last_of(L"\\/");
        if (cut == wstring::npos)
            break;
        root.resize(cut);
        if (GetFileAttributesW((root + L"\\app\\src\\main\\assets\\family.txt").c_str()) !=
                INVALID_FILE_ATTRIBUTES &&
            SetCurrentDirectoryW(root.c_str()))
            return;
    }
    throw runtime_error("Keep EnglishPractice.exe in the stt-dev tree with app/src/main/assets.");
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    try {
        StartupSplash splash(instance);
        Gdiplus::GdiplusStartupInput inputGraphics;
        ULONG_PTR token = 0;
        if (Gdiplus::GdiplusStartup(&token, &inputGraphics, nullptr) != Gdiplus::Ok)
            throw runtime_error("Unable to start Windows graphics.");

        struct GraphicsLifetime {
            ULONG_PTR id;

            ~GraphicsLifetime() { Gdiplus::GdiplusShutdown(id); }
        } graphics = {token};

        int argc = 0;
        auto argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        wstring input;
        if (argv && argc == 2) {
            wchar_t path[FILE_PATH_MAX_LETTERS];
            DWORD length = GetFullPathNameW(argv[1], _countof(path), path, NULL);
            if (length && length < _countof(path))
                input = path;
        }
        if (argv)
            LocalFree(argv);
        splash.step(STARTUP_PERCENT_FILES, uiText(IDS_LOCATING_OFFLINE_FILES));
        locateAssets();
        if (!LoadLibraryExW(L"Msftedit.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32))
            throw runtime_error("Windows Rich Edit is unavailable.");
        WNDCLASSW cls = {};
        cls.lpfnWndProc = procedure;
        cls.hInstance = instance;
        cls.lpszClassName = L"VoiceNotes.EnglishPractice";
        cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        cls.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_ENGLISH));
        if (!RegisterClassW(&cls))
            throw runtime_error("Window setup failed.");
        splash.step(STARTUP_PERCENT_WINDOW, uiText(IDS_SETTING_UP_THE_WINDOW));
        App app(splash);
        HDC screen = GetDC(nullptr);
        app.dpi = GetDeviceCaps(screen, LOGPIXELSY);
        ReleaseDC(nullptr, screen);
        RECT work = {};
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
        wchar_t name[WINDOW_TITLE_BUFFER_LETTERS] = {};
        LoadStringW(instance, IDS_WINDOW_TITLE, name, WINDOW_TITLE_BUFFER_LETTERS);
        auto h = CreateWindowExW(
            WS_EX_CONTROLPARENT, cls.lpszClassName, name, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
            CW_USEDEFAULT, CW_USEDEFAULT, min(app.px(UI_WINDOW_START_WIDTH), int(work.right - work.left)),
            min(app.px(UI_WINDOW_START_HEIGHT), int(work.bottom - work.top)), nullptr, nullptr, instance, &app);
        if (!h)
            return 1;
        auto icon = LoadImageW(instance, MAKEINTRESOURCEW(IDI_ENGLISH), IMAGE_ICON,
                               GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED);
        SendMessageW(h, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(icon));
        app.setFullScreen(app.pref(SETTING_FULL_SCREEN, 1) != 0, false);
        splash.step(STARTUP_PERCENT_READY, uiText(IDS_READY));
        splash.close();
        ShowWindow(h, app.display.fullScreen() && show == SW_SHOWMAXIMIZED ? SW_SHOWNORMAL : show);
        UpdateWindow(h);
        app.pendingWave = input;
        app.openPicker();
        MSG msg = {};
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            if (msg.message == WM_KEYDOWN && msg.wParam == VK_F11) {
                if (!(msg.lParam & KEY_WAS_ALREADY_DOWN))
                    app.setFullScreen(!app.display.fullScreen());
                continue;
            }
            if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE && app.studyNextAt) {
                app.cancelStudyNext();
                continue;
            }
            if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE &&
                (app.running || app.job != Task::None)) {
                app.interrupt(app.running ? App::After::Hold : App::After::Stop);
            } else if (!IsDialogMessageW(h, &msg)) {
                TranslateMessage(&msg);
                DispatchMessageW(&msg);
            }
        }
        return int(msg.wParam);
    } catch (const exception &e) {
        MessageBoxW(nullptr, wide(e.what()).c_str(), uiText(IDS_MESSAGE_TITLE), MB_ICONERROR);
        return 1;
    }
}
