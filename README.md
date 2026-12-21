# English Practice for Windows x64

A native Windows C++ application for English study and three-person Family Album conversations. It reads the same 60 scripted lines, dictionary, Whisper Tiny.en, Piper LibriTTS and HuBERT models as [Voice Notes on Android](../app/README.md). Audio processing runs locally. Study and Conversation work offline. Test room connects to the optional Node.js 12 classroom server.

[Study](tests/home-wine.png) · [Conversation](tests/talk-wine.png) · [Scored recording](tests/study-wine.png) · [MSVC build script](build.cmd) · [Visual Studio 2010 solution](EnglishPractice.sln)

![English Practice study screen](tests/home-wine.png)

## Classroom tests

Teachers can [set up the Node.js 12 and MySQL 5.7 server](server/README.md), manage reading materials and students, assign tests and watch the results in a browser.

An administrator or teacher registers each student under **Students**. Follow the [test selection guide](server/README.md#student-registration-and-test-selection) to switch assignments. **Leave test** returns to the list without pausing a timer. See [staff privileges](server/README.md#staff-privileges) and [reports and archive](server/README.md#reports-and-archive) for attendance, rankings and Excel or CSV downloads.

In the Windows app open **Settings → Test server**. Save the HTTPS server origin, or use http://127.0.0.1:18764 for a local server. Choose **Test room**, sign in, and use **Study materials** to review reading cards. Select a test and click **Enter test → Start test**. Record each line and submit it. Click **End, evaluate and submit** to see your word-match score. Re-entering resumes from the last saved answer. Timed tests count down from **Start test**. At expiry the client stops recording and submits saved answers. Unanswered questions score zero. Teachers can search **Test logs** by class, student username or test and see start and end times.

[Windows test room](tests/test-room.png) · [Live student table](tests/live-students.png) · [Test logs](tests/test-logs.png) · [Sample report](tests/class-report.png) · [Teacher dashboard](tests/teacher-dashboard.png) · [REST endpoints](server/README.md#json-rest-contract)

## Trial and offline activation

The full 30-day trial starts on first launch. Each day is a 24-hour period measured in UTC. Click **Trial** above Settings to view the remaining days and your installation ID. At expiry, new practice and WAV evaluation require activation. An active conversation can finish.

1. Click **Copy ID** and give the installation ID to the issuer.
2. The issuer creates a signed file using the [separate key generator](keygen/README.md).
3. Click **Open license file** and choose the returned .lic file. Select **Continue practice** after activation.

The perpetual license applies to the installation ID in this Windows user profile. Windows stores the trial and activation data under `HKCU\Software\VoiceNotes\EnglishPractice`. The uninstaller keeps these records. Changing Windows profiles or losing the installation record may require a new license. The program checks a local protected timestamp and the system clock. Offline trials cannot reliably prevent a user who controls the computer from resetting local state. No internet connection is required.

[Activation screen](tests/activation-wine.png) · [Themed text fields](tests/settings-wine.png)

## Choose a theme

Open **Settings → Theme** in the upper right. Choose **Light** (default), **Dark**, **Ocean**, **Forest** or **Rose**. The app applies and remembers the selection immediately in `%LOCALAPPDATA%\VoiceNotes\English.ini`. Click **Save settings** to return to practice. Changing colors keeps your current recording and scores.

[Theme picker](tests/themes-wine.png) · [Dark study screen](tests/dark-wine.png) · [Palette definitions](client/src/ui/themes.h)

The line, word, timer, evaluation and theme dropdowns use native Windows selection controls with custom colors. With a dropdown focused, use **Alt + Down** to open it, the arrow keys to navigate, and **Enter** to select.

## Install on Windows

Run [EnglishPractice-Setup-x64.exe](installer/EnglishPractice-Setup-x64.exe) on Windows 10 or 11 x64. The unsigned installer includes all five units, the English speech models, the application DLLs and a sample recording. It works offline. If the Microsoft Visual C++ 2015–2022 x64 Redistributable is missing, bring a copy of that prerequisite to the offline PC and install it before launching the app.

Setup installs for the current user under `%LOCALAPPDATA%\Programs\EnglishPractice`. Open **English Practice** from Start or choose the optional desktop shortcut. Close the app before upgrading or uninstalling. Removing **English Practice** in Windows Settings preserves personal scores and preferences in `%LOCALAPPDATA%\VoiceNotes\English.ini`.

## Run directly

On 64-bit Windows 10 or 11, open **`english\bin\EnglishPractice.exe`** inside the workspace. Keep its three DLLs alongside the executable. Install the Microsoft Visual C++ 2015–2022 x64 Redistributable if Windows reports missing MSVCP140 or VCRUNTIME140 libraries. Set your default Windows input and output devices. Allow microphone access for desktop apps.

To move just the runnable app to another offline PC, run the following from the `english` folder. Choose a new directory on a drive with at least 400 MB free.

```bat
export.cmd "D:\EnglishPractice"
```

Open `D:\EnglishPractice\EnglishPractice.exe` on the target machine. Keep the exported model directories in place. The application locates them relative to its executable. A short ASCII path is recommended for the native speech libraries.

## Build with Visual Studio 2010

Open [EnglishPractice.sln](EnglishPractice.sln) in Visual Studio 2010 SP1 with Visual C++ x64 tools, the Windows SDK and .NET Framework 4 installed. Choose **Release | x64** and **Build Solution**. The two native projects target the v100 toolset. The application uses the existing x64 [speech SDK](../desktop/sdk/windows/) and copies its three runtime DLLs to bin. The supplied ONNX and speech DLLs still require a modern 64-bit Windows installation and the runtime described above.

The command-line build uses MSBuild 4. Close the app first and run these commands from the english directory.

```bat
build.cmd
bin\EnglishPractice.exe
```

The solution builds EnglishPractice.exe in bin and EnglishKeygen.exe in keygen. The latter is for the license issuer only. Building requires the public header, never the private key. The checked-in Windows binaries were cross-compiled using MinGW-w64. Native VS2010 compilation still needs verification.

## Build the installer

Use a Visual Studio 2010 command prompt with NSIS 3 installed in its default location or on PATH. From the `english` folder, run `installer\build.cmd`. This compiles the program with MSVC and builds [the setup script](installer/EnglishPractice.nsi). To package an existing build, run `makensis installer\EnglishPractice.nsi`. If you change the model file list, update [the uninstaller inventory](installer/remove-models.nsh) to match. It removes individual files so other files in the installation folder survive.

Both Windows build paths compile [EnglishPractice.rc](client/EnglishPractice.rc), which embeds the version, manifest, strings and [multi-size Windows icon](client/res/english.ico). In the [original artwork](client/res/english.svg), EN means English, the headphones represent listening and the yellow microphone represents speaking.

## Study

1. Choose a unit in the sidebar. Use the line menu or the arrow buttons to pick a sentence. Click **Hear example** for the selected character’s voice.
2. Click **Record my voice**, wait for **Listening**, read the full sentence and click **Submit reply**. Study stops automatically at 15 seconds. **Open WAV** accepts a short mono PCM16 recording of the displayed sentence.
3. Review the sentence score, each word, phoneme scores and approximate times. **My voice** plays the take. Select a word and click **Play word** to hear that part of your recording.
4. Repeat or select the right arrow. The take stays in memory until you change lines, switch modes, record again or close the app.

For a microphone-free test, select *The red bicycle*, line 1, and open [bride.wav](tests/bride.wav). This synthetic Piper example deliberately says “bride” where the script says “bright”. Look for a low final /t/ score and the competing /d/. You can also pass a WAV path as the first argument. It uses line 1 of the last saved unit.

## Conversation

1. Select **Conversation**, a unit and the role you want to speak. Anna, Ben and Clara each have four turns. The computer voices the other two roles.
2. Choose a scoring mode. Open **Settings** to adjust the reply timer, speaker IDs, speed and volume. Click **Save settings** to return. In Settings, use **Listen only** to hide bot scripts and **Hide my script** to practice from memory. The level indicator moves during recording and playback. The recognized reply remains visible. In hidden-script mode detailed pronunciation feedback appears after the last turn.
3. Click **Start conversation**. When the microphone opens, speak once. Click **Submit reply** or wait for the timer. **Pause** interrupts the current line and **Resume** restarts it. **Skip turn** advances, and **End** leaves the session. Model loading or an inference in progress can delay cancellation.
4. Review the final score out of 10 and the personal best for your unit, role and scoring mode. Silence and skipped learner turns earn zero. If the audio cannot be aligned, retry the turn or skip it.

| Setting | Behavior |
| --- | --- |
| Auto | Three preparation seconds plus one per word, minimum five seconds |
| Fixed | 1–3600 seconds, initially 60 |
| No limit | Wait for Submit, even after silence |
| Speaker IDs | 0–903 per role. Anna, Ben and Clara start at 0, 66 and 4 |
| Speed / volume | 50–150% speed and 0–100% playback volume for generated voices |

The reply timer controls when capture ends. Advanced scoring accepts one line with up to 15 seconds of speech. The recorder discards extended quiet periods. Word match and Basic scoring have a one-hour retained-audio safety limit. Preferences and best scores are saved under `%LOCALAPPDATA%\VoiceNotes\English.ini`. The app keeps microphone recordings in memory. Online tests send transcripts to the teacher server for MySQL storage and scoring.

## How practice is scored

| Mode | Method |
| --- | --- |
| Word match | English Whisper transcript compared with the script by word edit distance |
| Basic pronunciation | 70% acoustic similarity to a Piper reference using MFCCs and dynamic time warping, 30% word match |
| Advanced pronunciation | HuBERT English phone logits, dictionary variants, CTC Viterbi forced alignment and substitution/deletion goodness of pronunciation (GOP). Word match is shown separately. |

Study always uses Advanced. The phone score is 100 times the model support for the expected sound relative to its alternatives, including deletion. The word and sentence scores average their phone scores before rounding. Sounds below 60 receive review suggestions. These are practice estimates. Accent, recording quality, coarticulation and uncertain boundaries can affect them. They have not been calibrated against human graders.

## Source layout

Open [EnglishPractice.sln](EnglishPractice.sln) from this directory. The [Windows project](client/EnglishPractice.vcxproj) groups its files by feature in Visual Studio.

| Folder | Contents |
|---|---|
| [client/src/ui](client/src/ui/) | Main window, controls, themes and background jobs |
| [client/src/classroom](client/src/classroom/) | WinHTTP REST client, test room, countdown and submission |
| [client/src/speech](client/src/speech/) | Audio capture, speech models, lessons and pronunciation scoring |
| [client/src/licensing](client/src/licensing/) | Trial, activation and the issuer’s public header |
| [client/res](client/res/) | Icon, artwork and Windows manifest |
| [client/include](client/include/) | ONNX Runtime, VS2010 compatibility definitions and PicoJSON |
| [shared](shared/) | Signature code shared with the [key generator](keygen/) |
| [server](server/) | Node.js teacher dashboard and MySQL API |
| [tests](tests/) | Client checks, sample audio and screenshots |

[windows.cpp](client/src/ui/windows.cpp) defines the main window's `App` class. It includes [room.h](client/src/classroom/room.h) and [modern.h](client/src/ui/modern.h) inside the class definition.

## Code and verification

- [modern.h](client/src/ui/modern.h) draws the sidebar, lesson cards, waveforms and controls with GDI+. [windows.cpp](client/src/ui/windows.cpp) handles the native interface, session state, asynchronous jobs and settings. [audio_win.h](client/src/speech/audio_win.h) uses WinMM.
- [speech.cpp](client/src/speech/speech.cpp) runs the offline models. [lesson.cpp](client/src/speech/lesson.cpp) implements script loading, alignment and GOP. [basic.cpp](client/src/speech/basic.cpp) implements MFCC/DTW.
- [The ONNX Runtime 1.17.1 header](client/include/onnxruntime_c_api.h) has compatibility guards around optional provider constructors for v100 and is from the Android project's matching runtime version, under the [MIT license](client/include/LICENSE.ort). See the [shared speech assets](../app/src/main/assets/study/) for model and dictionary notices.
- On Linux x86-64, run `english/tests/run.sh` from the workspace. Add `--audio` to test the WAV input and actual model inference. This uses the bundled Linux runtime and GCC. The Windows interface was also smoke-tested in Wine with a temporary compatibility forwarder for a Windows API absent from Wine 6. The forwarder is not included in the Windows app. A native MSVC build and physical Windows audio devices still need verification.
