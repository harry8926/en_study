# English Practice for Windows x64

A native Windows C++ application for English, Russian and Mandarin Chinese study and three-person Family Album conversations. English practice reads the same 60 scripted lines, dictionary, Whisper Tiny.en, Piper LibriTTS and HuBERT models as [Voice Notes on Android](../app/README.md). Audio processing runs locally. Study and Conversation work offline. Test room connects to the optional classroom server running native C++ or Node.js 12.

[Study](tests/home-wine.png) · [Conversation](tests/talk-wine.png) · [Scored recording](tests/study-wine.png) · [MSVC build script](build.cmd) · [Visual Studio 2010 solution](EnglishPractice.sln)

![English Practice study screen](tests/home-wine.png)

## Choose a practice language

On each launch, select **English**, **Russian** or **Mandarin Chinese** to enter the existing practice screen. The last available selection receives keyboard focus. Use **Settings → Practice language** to switch later. If you launch with a WAV path, the recording opens after language selection.

![Language chooser with a Russian-only test license](tests/language-picker-wine.png)

- **Open** means the current trial or license permits that language. The app checks permission again when you select it.
- **Locked** opens the activation page. Use **Copy ID**, request a license for all the languages you need, and choose **Open license file**. Select **Back to languages** to return.
- If the trial has ended or the stored license is invalid, practice stays locked until activation. An invalid replacement file leaves the previous license intact.
- If a lesson or required model file is missing, restore the indicated file or reinstall the complete package, then select the language again.

## Run the classroom server

Choose one backend. For Windows, edit `bin/server/server.conf` beside `EnglishServer.exe`. For Node.js, edit `server/server.conf` beside `server.js`. Copy [server.conf.example](server/server.conf.example) to that location if missing. Enter your MySQL host, port, database name, user and password.

Follow the [Windows setup](server/msvc/README.md#first-run) or [Node.js setup](server/README.md#first-run) once. For daily use, start MySQL and run `bin\server\EnglishServer.exe` from the english directory, or run `npm start` from the server directory. Open [the dashboard](http://127.0.0.1:18764/) to [sign in and manage users](server/msvc/README.md#run-as-administrator-teacher-or-student).

For a separate frontend on port 18765, run `npm run start:windows` or `npm run start:node` in `server`. See [launcher options](server/README.md#launch-the-dashboard-and-api-together).

Both backends read `LOG_LEVEL`, `LOG_FILE` and `LOG_PROXY_IP` from their local `server.conf` at startup. See [runtime logging](server/msvc/README.md#runtime-logging) for levels, client IP handling and examples.

## Dashboard sidebar

[Preview the dashboard](tests/dashboard-menu.png)

After signing in, use the left sidebar to switch pages. On smaller screens, select **Menu** to open the links. The highlighted link shows the current page.

| Group | Pages |
| --- | --- |
| Classroom | Live tests, Tests, Materials |
| Results | Test logs, Reports, Archive |
| People | Students, Staff |
| Account | My profile |

Viewers see **Live tests** and the **Results** group. Teachers also have **Tests**, **Materials** and **Students**. Only administrators see **Staff**.

## Face authentication for a test

[Preview the teacher dashboard](tests/face-test.png)

Face authentication is optional and off by default. It compares a USB camera photo with a separate photo enrolled by a teacher or administrator. Students cannot change the reference by editing their profile avatar.

**Upgrade both the server and the Windows client.** Stop the server, back up the database, and run `EnglishServer.exe --init` or `npm run init` with the existing connection settings. Restart the server. Initialization creates `face_enrollments`, `face_tests` and `face_passes`.

1. In **People → Students**, create a student or click **Edit**. Under **Face authentication**, choose a clear, authorized photo showing one face. Check the preview and click **Save account**. The browser center-crops the enrollment photo to 192 × 192 pixels. Use **Remove enrollment** and save to delete it. Enrollment changes through account edits sign that student out.
2. In **Classroom → Tests**, check **Require face authentication**. Select enrolled students, create the test and click **Open test**. Every selected student must already have an enrollment photo.
3. In the Windows **Test room**, select that test and click **Enter test**. The dialog opens a USB video device. Center one face, choose **Capture**, then **Retake** or **Verify**. Only **Verify** sends the captured JPEG to the classroom server. Cancel leaves the student in the test list. If the camera is unavailable, check Windows camera access for desktop apps and close other camera apps.
4. The server requires a successful match before it releases the test prompts. A rejected match requires another **Enter test** attempt. **Start test** and the scheduled deadline still apply. Automatic reconnection within the verified session reuses the same attempt. A new login requires verification again.

**Limits and privacy.** The server compares one still image. Printed or displayed images may fool this check. It cannot prove liveness. Check results with a teacher before making consequential decisions and provide a supervised alternative if matching fails. Obtain appropriate authorization before enrollment. Protect the reference photos stored in MySQL and its backups. The application processes the camera image in memory and does not save it to the database or logs. Use HTTPS for remote clients.

Matching runs locally on the server. Keep the included `face` folder and ONNX Runtime files with the server. The native server runs the matcher directly. Node.js invokes the bundled x64 helper over standard input on Windows or Linux. On Linux, restore execute permission with `chmod +x face/face-match` if needed. No model download is required at runtime.

## Test scheduling and incident logs

[Preview the schedule form](tests/schedule.png)

**Upgrade before use.** Stop the server, back up the existing database and run `EnglishServer.exe --init` or `npm run init` with the existing connection settings. Restart the server and update the Windows clients. The new tables are `test_schedule` and `test_presence`.

In **Classroom → Tests**, enter the schedule in the teacher computer's local time. Choose **Create closed test**, then **Open test** to make it visible. Students can enter early. **Start test** becomes available at the scheduled time. The server independently checks the start and deadline.

| Start | End | Duration | Effect |
| --- | --- | --- | --- |
| 09:00 | 09:30 | 0 | All students finish at 09:30. |
| 09:00 | Blank | 30 | The class shares the same 09:30 deadline, including late arrivals. |
| Blank | Blank | 30 | Each student gets 30 minutes from starting. |
| Blank | 09:30 | 0 | Students can start immediately and finish by 09:30. |
| Blank | Blank | 0 | No deadline until the teacher finishes the test. |

The Windows test room displays the schedule and server clock in the student's local time zone. The client advances the clock using elapsed time and synchronizes every two seconds through `GET /api/attempts/:id/clock`. A timed attempt shows remaining minutes and seconds, for example `03:08`. Switching screens, leaving or disconnecting does not pause the deadline.

**Finish test** closes the test and ends all started attempts, including untimed ones. A connected client detects closure on its next clock check, stops recording and requests submission. The server independently processes deadlines every second and after restart. Only saved transcripts count. Missing or unfinished answers score zero. Students who never started remain absent.

### Automatic reconnection in the Windows test room

Keep the app open during a network interruption. **Disconnected** appears in the test room while the client checks the server automatically. The countdown continues. A warning also identifies missing audio devices or a USB camera. The status area shows recording, save and submission errors.

- If **Enter test** was interrupted, the client retries that assignment. **Cancel retry** returns to the list.
- After reconnection the client reloads the same attempt, its original deadline and the next unanswered question. It checks the saved answer count before retrying an unconfirmed transcript. It also resumes an interrupted start or final submission. A student who had only entered still needs to click **Start test**.
- If the test ended during the outage, only answers accepted before the deadline count. A recording in progress cannot extend the deadline.
- **Leave test** cancels automatic re-entry. Closing the app discards any unsaved transcript. An expired session requires signing in again. Select the same assignment to resume saved progress if it is still open.

### Finding incidents

- Windows records test events in `%LOCALAPPDATA%\VoiceNotes\TestClient.log`. The client checks microphone, headphone and USB camera presence every two seconds. It reports missing devices, connection loss and recovery, recording failures and save or submission errors. Brief interruptions between checks can go undetected.
- Pending incident reports stay in `%LOCALAPPDATA%\VoiceNotes\PendingTests.jsonl` until the same account reconnects to the same server. Reports go to `POST /api/attempts/:id/incidents`. The server validates ownership and the event type. Neither audio nor passwords are included.
- Look in the server's configured `logs` directory for the attempt number, student, event and request IP. After 12 seconds without an expected heartbeat, the server logs a possible disconnect independently. The cause may also be a suspended computer or stopped app. A delayed report includes the original event time as Unix seconds in `at`. Use the default `info` level to include recoveries and submissions.

## Profiles, passwords and device checks

[Preview My profile](tests/profile.png)

**Upgrade once before signing in.** Stop the server, back up MySQL and use the database settings for the existing installation. Run `EnglishServer.exe --init` for the Windows server or `npm run init` for Node.js, then restart the server. This creates the shared `user_profiles` table. Existing users initially see the male avatar and can change it.

- In **Account → My profile**, select **Male**, **Female** or **Upload photo**, then **Save photo**. The browser crops JPEG, PNG or WebP files up to 5 MB to a square and saves a 128 × 128 JPEG in MySQL. The same picker appears in **Students** and **Staff**.
- To change your password, open **My profile** in the dashboard or sign in to **Test room → Change password** in the Windows client. Enter the current password and confirm a different password of 10–128 characters. Other sessions are signed out.
- To reset someone else's password as an administrator, open **People → Students** or **People → Staff**, click **Edit**, enter a new password under **Reset password** and save. Share it privately. Saving account edits signs the user out. A blank reset field preserves the existing password. Teachers can set a password when creating a student. Only administrators can reset an existing user's password.
- In the Windows client, **Settings → Check devices** lists the microphone, headphones and USB camera. The same check runs before **Start test**. If a device is missing, choose **No** to reconnect it and retry, or **Yes** to continue. Spoken answers need a working microphone. Windows may identify analog headphones as speakers and an internal camera as a USB device. The check reads device information without recording audio or video.

The authenticated JSON API supports `GET /api/profile`, `PUT /api/profile` with `avatar` and `PUT /api/password` with `currentPassword` and `newPassword`. Account create and edit requests accept an optional `avatar` of `male`, `female` or a JPEG data URL up to 24 KiB.

## HTTPS for remote clients

Use a trusted HTTPS reverse proxy on port 443 to reach the local Windows or Node.js server. Set **Settings → Test server** to the HTTPS origin, for example `https://english.school.example`. The [HTTPS guide](server/msvc/README.md#https-for-remote-clients) covers certificates, offline networks, Nginx configuration and the proposed native HTTP.sys option. Native HTTPS settings are still a proposal.

## Classroom tests

Teachers can [run the native Windows server](server/msvc/README.md) or [set up the Node.js 12 server](server/README.md), manage reading materials and students, assign tests and watch the results in a browser.

An administrator or teacher registers each student under **Students**. Follow the [test selection guide](server/README.md#student-registration-and-test-selection) to switch assignments. **Leave test** returns to the list without pausing a timer. See [staff privileges](server/README.md#staff-privileges) and [reports and archive](server/README.md#reports-and-archive) for attendance, rankings and Excel or CSV downloads.

In the Windows app open **Settings → Test server**. Save the HTTPS server origin, or use http://127.0.0.1:18764 for a local server. Choose **Test room**, sign in, and use **Study materials** to review reading cards. Select a test and click **Enter test → Start test**. Record each line and submit it. Click **End, evaluate and submit** to see your word-match score. Re-entering resumes from the last saved answer. Timed tests count down to the server deadline. At expiry the client stops recording and submits saved answers. Unanswered questions score zero. Teachers can search **Test logs** by class, student username or test and see start and end times.

[Windows test room](tests/test-room.png) · [Live student table](tests/live-students.png) · [Test logs](tests/test-logs.png) · [Sample report](tests/class-report.png) · [Teacher dashboard](tests/teacher-dashboard.png) · [REST endpoints](server/README.md#json-rest-contract)

## Trial and offline activation

Use the [language license guide](keygen/README.md#language-licenses-for-windows-and-android) to issue any of the seven combinations of English (`en`), Russian (`ru`) and Mandarin Chinese (`ch`). Both clients verify the signed selection offline. Each installation needs a separate file. Legacy Windows licenses keep all three languages. The Windows test room requires English.

The full 30-day trial starts on first launch. Each day is a 24-hour period measured in UTC. Click **Manage license** on the language chooser or **Trial** above Settings to view the remaining days and your installation ID. At expiry, new practice and WAV evaluation require activation. An active conversation can finish.

1. Click **Copy ID** and give the installation ID to the issuer.
2. The issuer creates a signed file using the [separate key generator](keygen/README.md).
3. Click **Open license file** and choose the returned .lic file. Select **Back to languages** after activation and open an available language.

The perpetual license applies to the installation ID in this Windows user profile. Windows stores the trial and activation data under `HKCU\Software\VoiceNotes\EnglishPractice`. The uninstaller keeps these records. Changing Windows profiles or losing the installation record may require a new license. The program checks a local protected timestamp and the system clock. Offline trials cannot reliably prevent a user who controls the computer from resetting local state. No internet connection is required.

[Activation screen](tests/activation-wine.png) · [Themed text fields](tests/settings-wine.png)

## Russian and Mandarin Chinese practice

Choose **Russian** or **Mandarin Chinese** at startup or through **Settings → Practice language**. Select **Study → Hear example** to hear the current sentence. Use **Record my voice** and **Submit reply** to see the transcript and match score. In **Conversation**, pick a role and start a unit. Each language has five units with 12 lines each. Switching languages resets the current line and keeps separate best scores. The interface and classroom tests remain in English.

| Practice language | Voice | Recognition | Feedback |
| --- | --- | --- | --- |
| English (default) | LibriTTS | Whisper Tiny.en | IPA and English pronunciation scoring |
| Russian | [Irina](models/ru/) | [Zipformer transducer](models/ru/asr/) | Word match, ignoring case and treating ё like е |
| Mandarin Chinese | [Huayan](models/zh/) | [Zipformer CTC](models/zh/asr/) | Character match against Simplified Chinese scripts |

The two new languages use one voice for all roles. Speaker IDs and phoneme-level GOP are English-only. Transcript scores measure how closely the recognized text matches the script. Recognition can confuse words and homophones, even in synthesized examples. Mandarin comparison accepts [common Traditional forms in the lessons](models/zh/variants.txt) while showing the original transcript. It does not evaluate tones.

The Windows installer and portable export include [Russian Zipformer](https://github.com/k2-fsa/sherpa-onnx/releases/download/asr-models/sherpa-onnx-zipformer-ru-int8-2025-04-20.tar.bz2) and [Mandarin Zipformer CTC](https://github.com/k2-fsa/sherpa-onnx/releases/download/asr-models/sherpa-onnx-zipformer-ctc-small-zh-int8-2025-07-16.tar.bz2) from sherpa-onnx. Recognition models and their token files are under each language's `asr/` directory. The voice models, speech synthesis tokens and lesson scripts are one level above. Both voices use the existing eSpeak data. The Russian pack occupies about 130 MiB and the Mandarin pack about 120 MiB. Optional encryption still covers only the four English models. The new packs remain unencrypted.

The [Irina](https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/vits-piper-ru_RU-irina-medium.tar.bz2) and [Huayan](https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/vits-piper-zh_CN-huayan-medium.tar.bz2) models and token lists come from sherpa-onnx. The upstream [Irina model card](models/ru/MODEL_CARD) and [Huayan model card](models/zh/MODEL_CARD) list the dataset licenses as unknown. Check permissions before redistributing the voices.

## Windows model locations

When run from this source tree, the Windows client shares four English ONNX files with Android in `../app/src/main/assets/`. In this workspace the full path is `/home/harry/stt-dev/app/src/main/assets/`. The Windows installer places the same directory structure under `app\src\main\assets\` beside `EnglishPractice.exe`.

| Model | Path relative to the assets directory | Size |
| --- | --- | ---: |
| Whisper Tiny.en encoder | `whisper/tiny.en-encoder.int8.onnx` | 12.3 MiB |
| Whisper Tiny.en decoder | `whisper/tiny.en-decoder.int8.onnx` | 85.7 MiB |
| Piper LibriTTS speech synthesis | `voice/en_US-libritts-high.onnx` | 39.1 MiB |
| HuBERT pronunciation scoring | `study/hubert.onnx` | 116.3 MiB |
| **Total for the four ONNX files** | | **253.4 MiB** |

## Optional encryption for Windows models

The default installer keeps the 30-day trial and ordinary licenses. The encrypted installer requires a signed model license for English. A standard language license without English enables Russian or Mandarin practice. It protects only HuBERT, Piper LibriTTS and the two Whisper Tiny.en ONNX files. Android assets, classroom face models, dictionaries and token files stay unchanged.

### Generate and verify encrypted copies on Linux

The shared files remain unencrypted. Run these commands once per new pack, using a fresh key filename and output directory.

```bash
cd /home/harry/stt-dev/english
node tools/encrypt-models.js models.key encrypted-models
node tests/encrypted-models.js models.key encrypted-models
```

```text
english/
├── models.key
└── encrypted-models/
    ├── study/
    │   └── hubert.onnx.enc
    ├── voice/
    │   └── en_US-libritts-high.onnx.enc
    └── whisper/
        ├── tiny.en-encoder.int8.onnx.enc
        └── tiny.en-decoder.int8.onnx.enc
```

Keep `models.key` private and back it up separately from the installer. To use this pack on Windows, copy only the `encrypted-models` directory to the build machine, skip the two Node.js commands below and set `/DENCRYPTED_MODELS` to the copied directory. Use the matching `models.key` in place of `pack01.key` when issuing licenses.

### Build a protected installer

Run these commands from the English Practice directory on the issuer's build machine with Node.js 12, NSIS 3 and the Windows binaries available. Create the private folder on a restricted drive first. Choose a fresh pack directory and a new key filename each time.

```bat
node tools\encrypt-models.js E:\Issuer\pack01.key C:\Build\pack01
node tests\encrypted-models.js E:\Issuer\pack01.key C:\Build\pack01
makensis /DENCRYPTED_MODELS=C:\Build\pack01 installer\EnglishPractice.nsi
```

Distribute only `installer\EnglishPractice-Setup-encrypted-x64.exe`. The pack uses a fresh AES-256-GCM key per model. Keep the four keys together in the private 128-byte pack file. Back it up alongside your separate signing key. Keep a record of the matching installer version. A new pack needs new model licenses. The normal installer and original ONNX files still contain the plaintext models.

### Activate offline

1. On the student's Windows account, select **Activate models → Export model request**. Choose a new filename and send the public `.req` file to the issuer.
2. On the issuer computer, verify the order and request origin. Use the pack key for that installer and the signing key that matches the client's public header.

```bat
keygen\EnglishKeygen.exe issue-models E:\Issuer\issuer.key C:\Orders\student.req E:\Issuer\pack01.key C:\Orders\student.lic
```

3. Return only the signed `.lic` file. On the original account choose **Open license file**, then **Back to languages → English**. Test **Hear example**, speech recognition and advanced pronunciation. A different Windows account or lost installation key requires a new request.

The request contains the installation ID and an RSA public key. Windows keeps the private key in the user's key store. The issuer wraps the four keys using RSA-OAEP with SHA-256 and signs the installation ID and wrapped keys. Protect the issuer and pack keys from disclosure.

HuBERT loads from memory. The bundled Sherpa C API reads Piper and Whisper from owner-restricted temporary files. The app attempts to delete them immediately after loading. A crash or failed deletion can leave a plaintext copy in `%TEMP%`. Encryption protects distributed files at rest. A user controlling the running computer can still access decrypted data.

## Choose a theme

Open **Settings → Theme** in the upper right. Choose **Light** (default), **Dark**, **Ocean**, **Forest** or **Rose**. The app applies and remembers the selection immediately in `%LOCALAPPDATA%\VoiceNotes\English.ini`. Click **Save settings** to return to practice. Changing colors keeps your current recording and scores.

[Theme picker](tests/themes-wine.png) · [Dark study screen](tests/dark-wine.png) · [Palette definitions](client/src/ui/themes.h)

The line, word, timer, evaluation and theme dropdowns use native Windows selection controls with custom colors. With a dropdown focused, use **Alt + Down** to open it, the arrow keys to navigate, and **Enter** to select.

## Install on Windows

Run [EnglishPractice-Setup-x64.exe](installer/EnglishPractice-Setup-x64.exe) on Windows 10 or 11 x64. The unsigned installer includes all five units, the speech models for all three languages, the application DLLs and a sample recording. It works offline. If the Microsoft Visual C++ 2015–2022 x64 Redistributable is missing, bring a copy of that prerequisite to the offline PC and install it before launching the app.

Setup installs for the current user under `%LOCALAPPDATA%\Programs\EnglishPractice`. Open **English Practice** from Start or choose the optional desktop shortcut. Close the app before upgrading or uninstalling. Removing **English Practice** in Windows Settings preserves personal scores and preferences in `%LOCALAPPDATA%\VoiceNotes\English.ini`.

## Run directly

On 64-bit Windows 10 or 11, open **`english\bin\EnglishPractice.exe`** inside the workspace. Keep its three DLLs alongside the executable. Install the Microsoft Visual C++ 2015–2022 x64 Redistributable if Windows reports missing MSVCP140 or VCRUNTIME140 libraries. Set your default Windows input and output devices. Allow microphone access for desktop apps.

To move just the runnable app to another offline PC, run the following from the `english` folder. Choose a new directory on a drive with at least 700 MB free.

```bat
export.cmd "D:\EnglishPractice"
```

Open `D:\EnglishPractice\EnglishPractice.exe` on the target machine. Keep the exported model directories in place. The application locates them relative to its executable. A short ASCII path is recommended for the native speech libraries.

## Build with Visual Studio 2010

Open [EnglishPractice.sln](EnglishPractice.sln) in Visual Studio 2010 SP1 with Visual C++ x64 tools, the Windows SDK and .NET Framework 4 installed. Choose **Release | x64** and **Build Solution**. The three native projects target the v100 toolset. The application uses the existing x64 [speech SDK](../desktop/sdk/windows/) and copies its three runtime DLLs to bin. The supplied ONNX and speech DLLs still require a modern 64-bit Windows installation and the runtime described above.

The command-line build uses MSBuild 4. Close the app first and run these commands from the english directory.

```bat
build.cmd
bin\EnglishPractice.exe
```

The solution builds EnglishPractice.exe in bin, EnglishServer.exe in bin/server and EnglishKeygen.exe in keygen. EnglishKeygen is for the license issuer only. Building requires the public header, never the private key. The checked-in Windows binaries were cross-compiled using MinGW-w64. Native VS2010 compilation still needs verification.

## Build the installer

Use a Visual Studio 2010 command prompt with NSIS 3 installed in its default location or on PATH. From the `english` folder, run `installer\build.cmd`. This compiles the program with MSVC and builds [the setup script](installer/EnglishPractice.nsi). To package an existing build, run `makensis installer\EnglishPractice.nsi`. If you change the model file list, update [the uninstaller inventory](installer/remove-models.nsh) to match. It removes individual files so other files in the installation folder survive.

Both Windows build paths compile [EnglishPractice.rc](client/EnglishPractice.rc), which embeds the version, manifest, strings and [multi-size Windows icon](client/res/english.ico). In the [original artwork](client/res/english.svg), EN means English, the headphones represent listening and the yellow microphone represents speaking.

## Study

English Study shows IPA below the sentence before you speak. For example, **look** appears as /lʊk/. The guide uses the first dictionary pronunciation for each word and omits stress marks. Scoring can select another accepted pronunciation from your recording.

1. Choose a unit in the sidebar. Use the line menu or the arrow buttons to pick a sentence. Click **Hear example** for the selected character’s voice.
2. Click **Record my voice**, wait for **Listening**, read the full sentence and click **Submit reply**. Study stops automatically at 15 seconds. **Open WAV** accepts a short mono PCM16 recording of the displayed sentence.
3. Review the sentence score, each word, phoneme scores and approximate times. **My voice** plays the take. Select a word and click **Play word** to hear that part of your recording.
4. Repeat or select the right arrow. The take stays in memory until you change lines, switch modes, record again or close the app.

For a microphone-free test, select *The red bicycle*, line 1, and open [bride.wav](tests/bride.wav). This synthetic Piper example deliberately says “bride” where the script says “bright”. Look for a low final /t/ score and the competing /d/. You can also pass a WAV path as the first argument. It uses line 1 of the last saved unit.

## Conversation

1. Select **Conversation**, a unit and the role you want to speak. Anna, Ben and Clara each have four turns. The computer voices the other two roles.
2. For English, choose a scoring mode. Open **Settings** to adjust the reply timer, speaker IDs, speed and volume. Click **Save settings** to return. In Settings, use **Listen only** to hide bot scripts and **Hide my script** to practice from memory. The level indicator moves during recording and playback. The recognized reply remains visible. In hidden-script mode detailed pronunciation feedback appears after the last turn.
3. Click **Start conversation**. When the microphone opens, speak once. Click **Submit reply** or wait for the timer. **Pause** interrupts the current line and **Resume** restarts it. **Skip turn** advances, and **End** leaves the session. Model loading or an inference in progress can delay cancellation.
4. Review the final score out of 10 and the personal best for your unit, role and scoring mode. Silence and skipped learner turns earn zero. If the audio cannot be aligned, retry the turn or skip it.

| Setting | Behavior |
| --- | --- |
| Auto | Three preparation seconds plus one per word or Mandarin character, minimum five seconds |
| Fixed | 1–3600 seconds, initially 60 |
| No limit | Wait for Submit, even after silence |
| English speaker IDs | 0–903 per role. Anna, Ben and Clara start at 0, 66 and 4 |
| Speed / volume | 50–150% speed and 0–100% playback volume for generated voices |

The reply timer controls when capture ends. Advanced scoring accepts one line with up to 15 seconds of speech. The recorder discards extended quiet periods. Word match and Basic scoring have a one-hour retained-audio safety limit. Preferences and best scores are saved under `%LOCALAPPDATA%\VoiceNotes\English.ini`. The app keeps microphone recordings in memory. Online tests send transcripts to the teacher server for MySQL storage and scoring.

## How practice is scored

Russian and Mandarin use [transcript matching](#russian-and-mandarin-chinese-practice). The following modes apply to English.

| Mode | Method |
| --- | --- |
| Word match | English Whisper transcript compared with the script by word edit distance |
| Basic pronunciation | 70% acoustic similarity to a Piper reference using MFCCs and dynamic time warping, 30% word match |
| Advanced pronunciation | HuBERT English phone logits, dictionary variants, CTC Viterbi forced alignment and substitution/deletion goodness of pronunciation (GOP). Word match is shown separately. |

English Study always uses Advanced. The phone score is 100 times the model support for the expected sound relative to its alternatives, including deletion. The word and sentence scores average their phone scores before rounding. Sounds below 60 receive review suggestions. These are practice estimates. Accent, recording quality, coarticulation and uncertain boundaries can affect them. They have not been calibrated against human graders.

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
| [server](server/) | Shared dashboard and MySQL API with Node.js and [native C++](server/msvc/) backends |
| [tests](tests/) | Client checks, sample audio and screenshots |

[windows.cpp](client/src/ui/windows.cpp) defines the main window's `App` class. It includes [room.h](client/src/classroom/room.h) and [modern.h](client/src/ui/modern.h) inside the class definition.

## Code and verification

- [modern.h](client/src/ui/modern.h) draws the sidebar, lesson cards, waveforms and controls with GDI+. [windows.cpp](client/src/ui/windows.cpp) handles the native interface, session state, asynchronous jobs and settings. [audio_win.h](client/src/speech/audio_win.h) uses WinMM.
- [speech.cpp](client/src/speech/speech.cpp) runs the offline models. [lesson.cpp](client/src/speech/lesson.cpp) implements script loading, alignment and GOP. [basic.cpp](client/src/speech/basic.cpp) implements MFCC/DTW.
- [The ONNX Runtime 1.17.1 header](client/include/onnxruntime_c_api.h) has compatibility guards around optional provider constructors for v100 and is from the Android project's matching runtime version, under the [MIT license](client/include/LICENSE.ort). See the [shared speech assets](../app/src/main/assets/study/) for model and dictionary notices.
- On Linux x86-64, run `english/tests/run.sh` from the workspace. Add `--audio` to test the WAV input and actual model inference. This uses the bundled Linux runtime and GCC. The Windows interface was also smoke-tested in Wine with a temporary compatibility forwarder for a Windows API absent from Wine 6. The forwarder is not included in the Windows app. A native MSVC build and physical Windows audio devices still need verification.
