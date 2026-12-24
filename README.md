# English Practice for Windows x64

A native Windows C++ application for English, Russian and Mandarin Chinese study and three-person Family Album conversations. English practice reads the same 60 scripted lines, dictionary, Whisper Tiny.en, Piper LibriTTS and HuBERT models as [Voice Notes on Android](../app/README.md). Audio processing runs locally. Study and Conversation work offline. Test room connects to the optional classroom server running native C++ or Node.js 12.

[Study](tests/home-wine.png) · [Conversation](tests/talk-wine.png) · [Scored recording](tests/study-wine.png) · [MSVC build script](build.cmd) · [Visual Studio 2010 solution](EnglishPractice.sln)

![English Practice study screen](tests/home-wine.png)

## Choose a practice language

Click **Home** in the sidebar to return to language selection. Finish the current recording, conversation or test first.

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

### Example tests

Teachers can open **Tests → Use an example test** and choose English, Russian or Mandarin. Each [example test](server/README.md#example-reading-tests) includes five sentences. Choose the matching language on the Windows Home screen before entering the Test room. English and Russian score words. Mandarin scores characters.

### Review a submitted test

1. After manual or automatic submission, read **Test score** out of 100. The teacher’s grade uses the word match for all prompts, including zeros for unanswered prompts.
2. Select **Show details**. Use **Previous** and **Next** to compare each original sentence with the recognized transcript. The panel lists missing, extra and substituted words by position.
3. For an English answer recorded in this session, wait for the local pronunciation score. A flag shows the word, target sound, score below 60/100 and a possible competing sound. For example, “bright” heard as “bride” can flag the final /t/ and suggest comparing it with /d/. Recognition and alignment errors can also cause flags.
4. Review the sounds before choosing **Return to tests** or **Leave test**. The app keeps audio in memory only, releases each clip after analysis and clears this review on leaving. Reopening an available submitted attempt on an updated server restores the transcript and word scores. Missing recordings or failed alignment leave pronunciation unavailable.

The pronunciation score is separate from the official grade. To run the local model check with the example recording, use `bash tests/run.sh test-review` from the Windows project directory on Linux.

[Windows test room](tests/test-room.png) · [Live student table](tests/live-students.png) · [Test logs](tests/test-logs.png) · [Sample report](tests/class-report.png) · [Teacher dashboard](tests/teacher-dashboard.png) · [REST endpoints](server/README.md#json-rest-contract)

## Trial and offline activation

Use the [language license guide](keygen/README.md#language-licenses-for-windows-and-android) to issue any of the seven combinations of English (`en`), Russian (`ru`) and Mandarin Chinese (`ch`). Both clients verify the signed selection offline. Each installation needs a separate file. Legacy Windows licenses keep all three languages. The Windows Test room uses the language selected at Home. Each assignment requires its matching language license.

The full 30-day trial starts on first launch. Each day is a 24-hour period measured in UTC. Click **Manage license** on the language chooser or **Trial** above Settings to view the remaining days and your installation ID. At expiry, new practice and WAV evaluation require activation. An active conversation can finish.

1. Click **Copy ID** and give the installation ID to the issuer.
2. The issuer creates a signed file using the [separate key generator](keygen/README.md).
3. Click **Open license file** and choose the returned .lic file. Select **Back to languages** after activation and open an available language.

The perpetual license applies to the installation ID in this Windows user profile. Windows stores the trial and activation data under `HKCU\Software\VoiceNotes\EnglishPractice`. The uninstaller keeps these records. Changing Windows profiles or losing the installation record may require a new license. The program checks a local protected timestamp and the system clock. Offline trials cannot reliably prevent a user who controls the computer from resetting local state. No internet connection is required.

[Activation screen](tests/activation-wine.png) · [Themed text fields](tests/settings-wine.png)

## Russian and Mandarin Chinese practice

Choose **Russian** or **Mandarin Chinese** at startup or through **Settings → Practice language**. Select **Study → grade → unit → Hear example** to hear the current sentence. Use **Record my voice** and **Submit reply** to see the transcript and match score. In **Conversation**, pick a role and start a unit. English has five units. Russian and Mandarin each have six. Switching languages resets the current line and keeps separate best scores. The interface remains in English. Classroom tests support all three languages.

Try **Study → Grade 1 → Unit 6** for the opening exchange in **Поезд к морю** (Russian) or **坐火车去海边** (Mandarin). Each grade adds two lines. Grade 6 and Conversation use all 12 lines, four per role. Mandarin Study includes pinyin.

| Practice language | Voice | Recognition | Feedback |
| --- | --- | --- | --- |
| English (default) | LibriTTS, Lessac or Ryan | Whisper Tiny.en | IPA and English pronunciation scoring |
| Russian | [Irina, Dmitri, Denis, Ruslan, Kat, Nara, Sova](../coredata/ru/) | [Zipformer transducer](../coredata/ru/asr/) | Word match (ignoring case and treating ё like е) and sound similarity |
| Mandarin Chinese | [Huayan and 174 AISHELL-3 voices](../coredata/zh/) | [Zipformer CTC](../coredata/zh/asr/) | Character match, sound similarity and tone-marked pinyin |

Open **Settings → Speech voices** in Russian or Mandarin. Choose a voice for Anna, Ben and Clara, then select **Save settings**. The first entry restores the single-speaker model. Each language saves its own selections for Study, Conversation and sound comparison. Select **Voice only** to hear the chosen speaker even when an MP3 is present. The dropdown pictures identify the roles. A numeric voice in a TXT lesson applies only to English.

Russian offers seven voices. Irina remains the default. Dmitri and Denis use the multi-speaker file. Ruslan, Kat 580, Nara 426 and Sova 200 each have a separate model. Mandarin offers Huayan (default) or AISHELL-3 IDs 0–173. The app loads one synthesis model at a time. Switching between single and multi can pause briefly while the next file loads. The multi-speaker files add about 67 MiB.

Compare the [Russian voices](../samples/russian-voices.wav) in the order Irina, Dmitri, Denis. [Preview the four additional voices](../samples/russian-extra-voices.wav) in the order Ruslan, Kat 580, Nara 426 and Sova 200. The [Mandarin preview](../samples/mandarin-voices.wav) plays Huayan, AISHELL-3 ID 0, then ID 173. Listen before choosing a reference for study. Some synthesized words can sound unclear or transcribe incorrectly.

Phoneme-level GOP remains English-only. Transcript scores measure how closely the recognized text matches the script. Recognition can confuse words and homophones, even in synthesized examples. Mandarin comparison accepts [common Traditional forms in the lessons](../coredata/zh/variants.txt) while showing the original transcript. It does not evaluate tones.

Mandarin prompts, sentence lists and visible conversation turns include tone-marked [pinyin](../coredata/zh/pinyin.txt). Each row pairs the exact script text with its reading, separated by `|`. Update both files when editing a Mandarin script. Hiding a script also hides its pinyin.

The Windows installer and portable export include [Russian Zipformer](https://github.com/k2-fsa/sherpa-onnx/releases/download/asr-models/sherpa-onnx-zipformer-ru-int8-2025-04-20.tar.bz2) and [Mandarin Zipformer CTC](https://github.com/k2-fsa/sherpa-onnx/releases/download/asr-models/sherpa-onnx-zipformer-ctc-small-zh-int8-2025-07-16.tar.bz2) from sherpa-onnx. Recognition models and their token files are under each language's `asr/` directory. The voice models, speech synthesis tokens and lesson scripts are one level above. The Russian pack occupies about 259 MiB and the Mandarin pack about 153 MiB. Piper uses the existing eSpeak data. [AISHELL-3](https://k2-fsa.github.io/sherpa/onnx/tts/pretrained_models/vits.html) uses its own lexicon and produces 8 kHz audio. The [Mandarin model archive](https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/vits-icefall-zh-aishell3.tar.bz2) provides the files under `../coredata/zh/multi/`. See the [dataset page](https://www.openslr.org/93/) for attribution.

The four additional voices use about 74 MiB combined. [Ruslan](https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/vits-piper-ru_RU-ruslan-medium-int8.tar.bz2) is the Sherpa ONNX int8 voice. Its [model card](../coredata/ru/ruslan/MODEL_CARD) lists CC BY-NC-SA 4.0 for the dataset. Check the terms before redistribution. Kat, Nara and Sova come from [rraaww/ru_piper](https://huggingface.co/rraaww/ru_piper/tree/f340fe24a52e696bdacbc457d242ac2b0e3bb9ac) via the [versioned Piper archives](https://github.com/Rotem12/piper-voices/releases/tag/russian-voices-2026-09-15-r2). Each converted folder includes the license, source notice and a description of the conversion.

To rebuild the three converted files, download the kat580, nara426 and sova200 Medium ZIPs from that release to one folder. Run `python3 tools/prepare_russian_voices.py FOLDER` with ONNX 1.16.2, ONNX Runtime 1.17.1 and NumPy 1.26.4. The tool verifies checksums, generates the token maps, adds Sherpa metadata and quantizes convolution weights. The finished clients run offline without Python. Run `bash tests/run.sh russian-voices` on Linux to test sentence playback with missing MP3s and transcription across all seven voices.

The Russian `../coredata/ru/multi/model.onnx` uses ONNX If to select one of two independently trained int8 Piper networks by speaker ID. To reproduce it, extract [Dmitri](https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/vits-piper-ru_RU-dmitri-medium-int8.tar.bz2) and [Denis](https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/vits-piper-ru_RU-denis-medium-int8.tar.bz2) under one folder and run `python tools/combine_russian.py PATH_TO_FOLDER` with ONNX 1.16.2. The applications use the included model directly and require no Python runtime. Optional encryption still covers only the four English models. The new packs remain unencrypted.

The [Irina](https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/vits-piper-ru_RU-irina-medium.tar.bz2) and [Huayan](https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/vits-piper-zh_CN-huayan-medium.tar.bz2) models and token lists come from sherpa-onnx. The upstream [Irina model card](../coredata/ru/MODEL_CARD) and [Huayan model card](../coredata/zh/MODEL_CARD) list the dataset licenses as unknown. Check permissions before redistributing the voices.

## Windows model locations

When run from this source tree, the Windows client reads all models and dictionaries from `../coredata/`, which it shares with the `app` and `costudy` projects. Keep that directory beside this project: it is not part of this Git repository. In this workspace the full path is `/home/harry/stt-dev/coredata/`. A program built before this change needs the links `models` and `../app/src/main/assets/{whisper,voice,study}`, which work on Linux only. On Windows, build it again. Beside the installed `EnglishPractice.exe`, `whisper`, `voice` and `study` are under `app\src\main\assets\`, and `en`, `ru` and `zh` are under `english\models\`.

### English models that can be encrypted

| Model | Path relative to `coredata` | Size |
| --- | --- | ---: |
| Whisper Tiny.en encoder | `whisper/tiny.en-encoder.int8.onnx` | 12.3 MiB |
| Whisper Tiny.en decoder | `whisper/tiny.en-decoder.int8.onnx` | 85.7 MiB |
| Piper LibriTTS speech synthesis | `voice/en_US-libritts-high.onnx` | 39.1 MiB |
| HuBERT pronunciation scoring | `study/hubert.onnx` | 116.3 MiB |
| **Total for the four ONNX files** | | **253.4 MiB** |

### All models

| Purpose | Language | Model or voices | Path relative to `coredata` | Size |
| --- | --- | --- | --- | ---: |
| Speech to text | English | Whisper Tiny.en | `whisper/tiny.en-*` | 98.8 MiB |
| Speech to text | Russian | Zipformer transducer | `ru/asr/` | 69.8 MiB |
| Speech to text | Mandarin | Zipformer CTC | `zh/asr/` | 59.8 MiB |
| Voices | English | LibriTTS High, 904 speakers | `voice/en_US-libritts-high.onnx` | 39.1 MiB |
| Voices | English | Lessac, Ryan | `en/lessac/`, `en/ryan/` | 17.7 MiB each |
| Voices | Russian | Irina (default) | `ru/ru_RU-irina-medium.onnx` | 60.2 MiB |
| Voices | Russian | Dmitri and Denis in one file | `ru/multi/` | 35.4 MiB |
| Voices | Russian | Ruslan, Kat 580, Nara 426, Sova 200 | `ru/ruslan/`, `ru/kat580/`, `ru/nara426/`, `ru/sova200/` | 18–19 MiB each |
| Voices | Mandarin | Huayan (default) | `zh/zh_CN-huayan-medium.onnx` | 60.3 MiB |
| Voices | Mandarin | AISHELL-3, 174 speakers | `zh/multi/model.onnx` | 29.1 MiB |
| Pronunciation score for each sound | English | HuBERT | `study/hubert.onnx` | 116.3 MiB |

The classroom server has two more models for the face check. They are in [server/face](server/face/), not in `coredata`: YuNet finds a face (0.2 MiB) and SFace compares two faces (36.9 MiB). All models run locally without internet.

### Dictionaries

The CMU dictionary is for English only. Russian and Mandarin use other files.

| Language | Path relative to `coredata` | Purpose | Size |
| --- | --- | --- | ---: |
| English | `en/cmudict.dict` | CMU dictionary: the sounds of each word, for scoring and the pronunciation guide | 3.5 MiB |
| English | `study/lexicon.txt` | The same for the words of the lessons, read first | 3 KiB |
| Russian | `ru/readings.idx` | Stress marks, for example "Приве́т" | 19.4 MiB |
| Russian | `voice/espeak-ng-data/ru_dict` | Text to sounds for the voices | 8.1 MiB |
| Mandarin | `zh/readings.idx` | Pinyin for any text, for example "nǐ hǎo" | 1.6 MiB |
| Mandarin | `zh/pinyin.txt` | Pinyin of the lesson sentences | 5 KiB |
| Mandarin | `zh/multi/lexicon.txt` | Text to sounds for the AISHELL-3 voices | 1.9 MiB |
| Mandarin | `voice/espeak-ng-data/cmn_dict` | Text to sounds for the Huayan voice | 1.5 MiB |

English needs the CMU dictionary because HuBERT scores every sound, so the program must know which sounds a word has. There is no such model here for Russian and Mandarin. They are scored by comparing the recognized text and the similarity to the example voice, so a dictionary alone would not add a score for each sound.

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

## Startup and optional preparation

The Windows splash screen shows progress through startup, then opens the language picker. The client loads the voice lists for the selected language. It reads the English dictionary when a pronunciation guide or scoring needs it.

1. Choose a language and open **Settings**. Switch **Preparing** on and click **Save settings**. The default is off.
2. Open a Study unit, **My sentence**, or the Conversation setup screen. Choose your role before preparing a conversation.
3. Click **Prepare** beside the record or start button. The bar advances as the recognizer, voice and English pronunciation model load. These percentages mark stages, so a large model can take a while at one percentage. Press **Esc** to stop after the current loading step.
4. When the status says **Ready**, play an example or start practicing. Preparation does not start the microphone or play audio.

The client reuses loaded models in memory. Study prepares the selected sentence’s voice or the first voice in **All sentences**. Conversation prepares the first bot voice. A different voice model or language loads on demand. Closing the program releases the models. You can also skip **Prepare** and practice directly.

Switches show **ON** or **OFF**. **Disabled** means the option is unavailable. For example, turn off **Hide my script** to enable **Show my script first**. The app remembers the preview choice while it is disabled.

### Generate audio ahead

Enable **Settings → Generate audio ahead** and click **Save settings**. This option starts off and works independently of **Preparing**.

- In **Study**, the app generates the next sentence while the current example plays. **Play all** uses the prepared audio in order. A single-sentence recording can also prepare the following sentence.
- In **Conversation**, the app looks ahead to the next bot line during playback or your microphone turn. It never plays the next line early.
- With both options enabled, **Prepare** also generates the first example. Otherwise the first uncached line loads on demand.

The app keeps up to three generated clips in RAM, each at most 30 seconds. Text, language, speaker and speed must match. Changing volume does not require regeneration. In Automatic mode an available MP3 takes priority, even when generated speech is cached. Switching the option off clears the cache. No generated audio files are written to disk.

Generation shares the speech engine with scoring. If generation takes longer than playback or recording, the next operation waits for it to finish. On slower computers, compare both settings for your chosen voices.

## Full screen

The Windows client starts in borderless full screen by default. Press **F11** on the language picker or any main screen to toggle windowed mode. You can also use **Settings → Full screen**. Both controls save your choice immediately under `[Practice]` in `%LOCALAPPDATA%\VoiceNotes\English.ini` as `FullScreen=1` or `FullScreen=0`. Returning to windowed mode restores the previous window placement during the same session.

## Sidebar and scrollbars

After choosing a language, use the panel icon at the top of the left sidebar to collapse or expand it. The compact view keeps navigation icons and unit numbers visible. Expand the sidebar to read unit names or change the progression and reference audio options in Settings. The app remembers the sidebar state in `English.ini`.

The smallest window is 800 × 520 at 100% display scaling. When the window is too short for a page, the page scrolls. The unit list, or the progression options in Settings, scrolls separately in the sidebar. Use the mouse wheel over the part to scroll or drag its bar. Below a width of 900, the sidebar always uses the compact view and the panel icon is hidden; the saved sidebar state returns when the window is wider. To change the progression and reference audio options, make the window at least 900 wide.

**Back** appears only where there is a previous page: a unit list, a lesson or a conversation. It is dimmed while a recording, conversation or test is running, and hidden on the grade list, in Settings, in Test room and on the license page.

The selected theme colors the scrollbar tracks, arrows and thumbs in the sentence list, conversation, review, custom text, test reports and dropdown lists. Scrolling still uses the Windows controls for keyboard, mouse wheel and dragging. Except in dropdown lists, the themed bar is a separate window above the Windows bar and redraws only when it changes, so it does not flicker. Buttons, cards, selectors and list rows are composed off screen and copied once. Windows manages the appearance of system dialogs such as Open File.

## Edit the interface in Visual Studio 2010

1. Open [EnglishPractice.sln](EnglishPractice.sln) and select **View → Other Windows → Resource View**.
2. Expand the client project, **EnglishPractice.rc → Dialog**. Open an `IDD_LAYOUT_*` template.
3. Drag a control to move it, resize its rectangle or press **F4** to edit a static button or switch caption. Keep the existing `IDC_LAYOUT_*` IDs.
4. Save the resource and rebuild the client. Check the expanded and compact views at the target screen resolution.

| Template | Editable controls |
| --- | --- |
| `IDD_LAYOUT_SIDEBAR` | Expanded navigation buttons and positions of the sidebar dropdowns |
| `IDD_LAYOUT_LANGUAGES` | Language cards and license button |
| `IDD_LAYOUT_SETTINGS` | Switches, theme, timer, pronunciation, default speaker and action buttons |
| `IDD_LAYOUT_STUDY` | Sentence navigation, playback, Prepare and the shared practice button |
| `IDD_LAYOUT_CONVERSATION` | Participants, evaluation and session controls |
| `IDD_LAYOUT_CLASSROOM` | Test actions, reports and navigation |
| `IDD_LAYOUT_LICENSE` | Activation and license actions |

The editor uses button rectangles as layout guides. At startup [designer.inl](client/src/ui/designer.inl) reads their positions and sizes and applies them to the live controls. One dialog unit corresponds to two logical pixels. Dropdowns use the template width and position, with their height set by the client. Right and bottom anchors are applied in [layout.inl](client/src/ui/layout.inl) and [room.h](client/src/classroom/room.h).

The Resource Editor previews the layout. The running app draws the themed controls, section labels, dynamic captions, lesson cards, compact sidebar, message bubbles and score graphics in C++. For new controls, add a resource ID in [resource.h](client/resource.h), create the live control in [create_controls.inl](client/src/ui/create_controls.inl), map it in `loadDesigns()` and place it with `placeDesigned()`.

### Change sizes, positions and colors in code

[ui_metrics.h](client/src/ui/ui_metrics.h) names the main sizes and positions with macros, grouped by window, sidebar, buttons, cards, switches, dropdowns, Settings, lessons and Test room (`UI_ROOM_`). Change a value there and rebuild the client.

| To change | Edit |
| --- | --- |
| Smallest window | `UI_WINDOW_MIN_WIDTH`, `UI_WINDOW_MIN_HEIGHT` |
| Rounded corners of buttons | `UI_BUTTON_CORNER` |
| Size of the number box on a unit card | `UI_UNIT_CARD_NUMBER_SIZE` |
| Height of the Practice panel in Settings | `UI_PRACTICE_PANEL_HEIGHT` |

- `_TOP`, `_LEFT`, `_BOTTOM` and `_RIGHT` are distances in logical pixels. `_PERCENT` is the strength of a color mix. `_CORNER` is a corner radius.
- Controls from `EnglishPractice.rc` keep their position there. If you move one, also move its label in `ui_metrics.h`.
- Theme colors are in [themes.h](client/src/ui/themes.h).
- Font names, sizes and weights are the `UI_FONT_` macros in `ui_metrics.h`.
- To give a new button an existing look, add it to a group at the top of [buttons.inl](client/src/ui/buttons.inl), such as `IS_MAIN_BUTTON` or `IS_SIDEBAR_BUTTON`.

### Change the theme pictures and icons

The pictures are stored inside the program. Replace a file under the same name, then rebuild the client.

| Files | Contents |
| --- | --- |
| [client/res/themes](client/res/themes/) | One PNG background for each theme, 1920 x 1200 |
| [client/res/icons](client/res/icons/) | One SVG for each icon, drawn on a 20 x 20 grid and shared by all themes |

- The program scales a background to cover the page and keeps its lower right corner visible. Keep the shapes faint, because titles and hints are written directly on the picture. Use the `paper` color of the theme (its first color) in `themes.h` as the base color.
- The program colors the icons, so colors in an SVG file are ignored. Use plain shapes, paths and strokes. Text, filters, masks and embedded pictures are not supported.
- [theme_backgrounds.py](tools/theme_backgrounds.py) draws the five backgrounds again. It needs Python 3 with Pillow and overwrites the PNG files.
- To add an icon, give it an `IDR_ICON_` number in [resource.h](client/resource.h), add the file to `EnglishPractice.rc` and connect it to a button in `iconFile` in [drawing.inl](client/src/ui/drawing.inl).

### Change texts, limits and speech settings

Interface texts such as "Male" or "Hear example" are in the string table of [EnglishPractice.rc](client/EnglishPractice.rc). Edit them there or in the Visual Studio resource editor, then rebuild. Keep the spaces at the start and end of a text, because some texts are joined with a number or a name.

To add a text, give it a new `IDS_` name and number from 2000 to 2999 in [resource.h](client/resource.h), add it to the string table and use `uiText(IDS_NAME)` in the code. The file types of Open and Save dialogs use `|` as a separator.

| To change | Edit |
| --- | --- |
| Limits, times, counts and default values | [app_values.h](client/src/app_values.h) |
| Recording, microphone, scoring, voice files and folders | [speech_values.h](client/src/speech/speech_values.h) |
| Messages of the speech code | [speech_messages.h](client/src/speech/speech_messages.h) |
| Names shared with the test server | [room_names.h](client/src/classroom/room_names.h) |

Do not change values marked "fixed" in `speech_values.h` or names in `room_names.h` on one side only. Models, dictionaries and the server depend on them.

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

### MP3 reference audio

Choose English, Russian or Mandarin. Open **Study**, select one sentence in a unit and choose **Reference MP3…**. Attach a clean mono or stereo MP3 of that exact sentence (0.2–30 seconds, at most 4 MiB). For English single-line practice, choose a sentence you can say within the existing 15-second recording limit. Select **Hear example**, then **Record my voice** and submit. The app saves a private copy. Removing the copy leaves the original file alone.

In **Settings → Reference audio**, **Automatic** (default) checks each sentence for an imported MP3, then a packaged MP3. If both are missing, the selected voice generates the reference for playback and sound comparison. A whole unit can mix MP3 recordings and generated voices. Older **MP3 only** preferences now use Automatic. Choose **Voice only** to ignore all recordings. A damaged recording should be replaced. MP3s play at their original speed and pitch with the configured playback volume. **My sentence** continues to use Piper.

**All sentences** plays the references in order. **Conversation** grade 6 uses the same recordings for the bots and compares your replies with the corresponding files. MP3 similarity compares sound using MFCC features and dynamic time warping. It can change with the speaker, microphone, background noise and recording quality. It is separate from the English GOP score and the Russian word or Mandarin character score. English Basic Conversation uses 70% similarity and 30% word match. Classroom test grading stays unchanged.

For shared lesson packs, put files under `stt-dev/english/materials/`. Use the one-based unit number, then a three-digit sentence number. The same file is used across grades. Recheck recordings after reordering the script.

```text
materials/en/1/001.mp3
materials/ru/1/001.mp3
materials/zh/1/001.mp3
```

On Windows, the app reads the materials folder at runtime. Personal imports are stored in `%LOCALAPPDATA%\VoiceNotes` by language, unit and sentence. Use **Reference MP3…** again to replace or remove the imported copy. **Open WAV** still loads the student's recording. If **Show details** displays word playback controls, hide those details first.

A lesson override in `materials/en/1.txt` can optionally give a fourth field, for example `Good morning!|Anna|66|greeting.mp3`. Place the file in `materials/en/1/greeting.mp3`. Use a filename without directory separators. Android packages the same TXT and MP3 files at build time. The shared [minimp3](https://github.com/lieff/minimp3) decoder is bundled under `client/include`.

### Speaker portraits

Anna, Ben and Clara each have an offline portrait. Study shows the portrait for each line and the active example during Play all. Conversation shows the current bot beside the turn heading even when scripts are hidden. For English, **Settings → Piper voices** lists all 904 numeric IDs beside their illustrated avatars. ID 66 is LibriTTS reader p5717. Choose an entry and save. The English portrait follows the effective speaker ID, including line overrides and the **Use my voices** switch. The role name stays the same. Russian and Mandarin retain the three role portraits.

[Browse the offline ID and avatar catalog](Piper-Speaker-Catalog.pdf). Each illustration follows its ID, the bundled F/M category and the source voice’s perceived age group. The fictional artwork uses different facial details and clothing for Teen, Adult and Senior. Unknown keeps neutral styling. Changing playback speed or pitch does not change the ID.

The perceived age data comes from [DreamVoiceDB](https://huggingface.co/datasets/carankt/DreamVoiceDB) (MIT), Jiarui Hai, Karan Thakkar, Helin Wang, Zengyi Qin and Mounya Elhilali, *DreamVoice: Text-Guided Voice Conversion*, Interspeech 2024. The labels describe listener impressions of LibriTTS-R recordings. Actual reader ages are unknown. Matching the LibriTTS reader code gives 111 Teen, 521 Adult, 158 Senior and 114 Unknown entries. ID 66 maps to reader p5717, Male / Adult.

To regenerate the two-byte profiles, run `python3 tools/voice_ages.py /path/to/DreamVoiceDB_speaker_and_tags.csv`, then `python3 tools/speaker_catalog.py` from this directory. The source CSV used here has SHA-256 `f35e966a454ed21007220d27ebbbbd66b94a484d96723224efe5a342ddf2a0b3`. Both clients use the same 32-column PNG grid, with 64-pixel tiles indexed from zero. The optional generator is `tools/speaker_catalog.py`.

Classroom prompts contain plain text. The Windows test room and its study materials use the role from an exact, unambiguous English lesson sentence match. For unmatched or conflicting lines, choose **Settings → Piper voices → Default speaker**. A test portrait identifies the prompt speaker. Test questions still require the student to read aloud. The original artwork and the embedded Windows icons are under `client/res/`.

### Sentence progression

Open **Settings → Sentence progression** in the left sidebar, then select **Save settings**. The setting is saved across sessions and applies to individual sentences in graded units for all three languages.

| Mode | After an evaluated recording |
| --- | --- |
| Manual (default) | Stay on the sentence until you select another one. |
| Automatic | Select the next sentence after a delay of 1–30 seconds (default 3). |
| Pass score | Use the same delay if the total meets the threshold of 1–10 (default 8/10). Otherwise choose **Record again** to retry. |

Press **Esc** during the delay to stay and review your result. The next sentence waits for you to start recording. English uses the pronunciation score. Russian and Mandarin use transcript accuracy. An unavailable score keeps the current sentence selected. Progression stops at the last sentence and does not affect **All sentences**, **My sentence**, or Conversation.

[Grade selection](tests/grade-portals.png) · [Whole-unit practice](tests/whole-reading.png) · [Speech feedback](tests/study-review.png) · [Mandarin pinyin](tests/study-pinyin.png)

Enable **Settings → Hide list pronunciation** and click **Save settings** to hide only the pronunciation line in each Study list row. The speaker and sentence remain visible. In both single-line and **All sentences** practice, the top panel still shows the current sentence and pronunciation. Review and Conversation settings are independent.

Study feedback shows **Original**, **Recognized**, the detected English sounds and a score summary out of 10. The review counts transcript differences separately from pronunciation flags for both single sentences and whole readings. Review missing, extra and substituted words or Mandarin characters against the script. Speech recognition can make mistakes. **Detected sounds** shows an approximate IPA sequence decoded from the English recording. It can contain recognition errors. Compare it with the reference IPA above the script and the individual sound scores below.

### Practice your own Mandarin or Russian sentence offline

Select **Russian** or **Mandarin Chinese**, open **Study → My sentence**, enter a short sentence and choose **Practice**. In **Settings**, choose a pronunciation guide for the selected language. You can listen to the example and record your own reading offline.

| Language | Default guide | Example |
| --- | --- | --- |
| Mandarin Chinese | Lesson pinyin first, then the longest matching dictionary phrases. Missing readings trigger whole-sentence IPA. | 银行 → yín háng |
| Russian | Stress marks on known words plus whole-sentence IPA. Words with ё keep that letter. | Молоко → Молоко́ |

Choose **eSpeak NG IPA** for phonetic symbols alone. Names and words with several possible readings can be wrong. Russian feedback compares words and Mandarin feedback compares characters. Both also measure sound similarity. Phoneme-level GOP is available only in English. The app does not score individual Mandarin tones or Russian stress positions.

Keep `../coredata/zh/readings.idx` and `../coredata/ru/readings.idx` in the offline installation. To regenerate both dictionaries from the bundled eSpeak NG sources, run `python3 tools_readings.py` from the English project directory with the sibling Android project present. The Mandarin sources credit Unihan and CC-CEDICT. The generated files are shared with Android.

### Practice your own English sentence offline

1. Choose **English → Study → My sentence** on the grade or unit selection screen. Type or paste one sentence and choose **Practice**. Try “I would like to improve my English.” The app keeps this practice text in memory for the session.
2. Select **Settings → English pronunciation** and save. **CMUdict + fallback** uses the first dictionary pronunciation without stress marks and asks eSpeak NG about unknown words. **eSpeak NG** generates US English IPA for the complete sentence, including stress.
3. Choose **Hear example** for Piper audio, then **Record my voice** and **Submit reply**. Use **Show details** for feedback or **Edit sentence** to try new text. The editor follows your selected theme and shows a live count up to 500 characters. **Cancel** keeps your previous sentence. Keep recordings within 15 seconds.

The selector controls reference IPA. Piper remains the playback voice. HuBERT scores use dictionary variants where available. For unknown words, the app approximates English model phones from eSpeak NG. If it cannot map or align the sounds, the pronunciation assessment is unavailable. Names, numbers and invented words can produce different spellings or incorrect pronunciations. Whisper recognition errors can affect the word score.

The Windows client reads the shared lesson lexicon first and adds the [full CMU dictionary](../coredata/en/cmudict.dict) ([license](../coredata/en/LICENSE.cmudict), [upstream](https://github.com/cmusphinx/cmudict)). Keep both files in `coredata/en` when copying the project offline. The included `sherpa-onnx-c-api.dll` exports eSpeak NG and uses `coredata/voice/espeak-ng-data`. No separate eSpeak executable or internet connection is required. For Linux speech tests, set `TEST_ESPEAK=1` with `libespeak-ng.so.1` on the library path and run `bash tests/run.sh models`.


1. Choose **Study**, then **Grade 1** through **Grade 6**. Each grade uses the Family Album units in the selected language. Grades progressively reveal the first 2, 4, 6, 8, 10 or all 12 sentences. These are reading lengths, not school proficiency ratings.
2. Open a story from the main view or the numbered sidebar. Click **Back** beside **Home** to return to the unit list. Click **Back** again to choose a grade. **Study** goes directly to grade selection. Conversation always uses the complete story.
3. Pick a sentence in **Practice this line**, in the line menu or with the arrows. **Hear example** plays that speaker. **Record my voice** starts a single attempt of up to 15 seconds.
4. Choose **All sentences** for the selected grade and unit. **Play all** follows each role in the top card, showing the sentence and its pronunciation guide. Use **Previous line** and **Next line** to change the prompt. During recording, you can also select a numbered sentence without interrupting the recording. Choose **Record all sentences**, wait for **Listening**, then read every role in order. Pause briefly between sentences. Click **Submit reply** when done. The time limit is 15 seconds per sentence combined, up to 3 minutes for Grade 6. **Open WAV** accepts a mono PCM recording within the same limit.
5. English whole readings use short HuBERT windows joined on the 20 ms frame grid. The app aligns the complete script, then calculates pronunciation scores per sentence. The unit score averages the sentence scores and is displayed out of 10. A missed line counts as zero if other lines align. If none align, the total uses word match and pronunciation is marked unavailable. The score and mistakes appear as soon as scoring finishes. Reference similarity can finish later. Russian and Mandarin use transcript matching for the complete reading.
6. **My voice** plays the recording. For English, click **Show details**, select a word and click **Play word** to hear that part. Switch between **Sentences** and **Scores** to review. Changing the selected line or unit, starting another take, or leaving Study clears the recording.

**Silent replies in Study**

If you submit without speaking or the timer ends in silence, the review shows 0.0/10 for the total and transcript match. Pronunciation is marked **Not assessed**. Compare the original script with **No speech detected** and review the missing words or Mandarin characters. **Hide details** collapses the list. **Check microphone** listens for three seconds without scoring. Speak during the check, then choose **Try again** to repeat the same sentence or unit. Microphone access and recording errors are ungraded. Very quiet speech can register as silence.

For a microphone-free test, select *The red bicycle*, line 1, and open [bride.wav](tests/bride.wav). This synthetic Piper example deliberately says “bride” where the script says “bright”. Click **Show details** and look for a low final /t/ score and the competing /d/. You can also pass a WAV path as the first argument. It uses line 1 of the last saved unit.

## Conversation

Choose a grade and a unit, as in Study. Grades 1–5 have five conversations each, written for their level in English, Russian and Mandarin:

| Grade | Language level | Lines |
| --- | --- | ---: |
| 1 | Greetings, names, colors | 6 |
| 2 | Likes, belongings, days and time | 6 |
| 3 | Current actions, can and must, weather | 6 |
| 4 | Plans, comparisons, directions | 9 |
| 5 | Past events, reasons, suggestions | 9 |
| 6 | The complete Study stories | 12 |

The texts for grades 1–5 are in `../coredata/{en,ru,zh}/conversation/1.txt` to `5.txt`. To change them, keep the format of the file and restart the app. For Mandarin, add the pinyin of a new line to `pinyin.txt` in the same folder. Optional MP3 recordings go to `materials/LANGUAGE/conversation/GRADE/UNIT/001.mp3`. Without them the selected voice speaks. Grade 6 uses the Study units, including custom units and imported MP3s, and keeps the earlier personal bests. Grades 1–5 have their own personal bests.

To show your own name, enter it under **Settings → Your name** and choose **Save settings**. It replaces **You** on your messages and appears in the score title and in front of your account in the Test room. The name is saved in `English.ini` on this computer and is not sent to the server. Leave it empty to show the role name.

During practice, each turn appears in the same message bubble style as the left side of the final review. Bot messages appear on the left and yours on the right. Each header shows the line number, avatar and name. The chat scrolls to the latest turn. After you submit, your bubble updates with the transcript and available scores.

In **Settings**, choose **Show bot script first** to display the line before playback or **Show my script first** to display yours before the microphone opens. Click **Save settings**. Both switches start off. With previews off, bot lines appear after playback and your reading prompt appears above the chat while listening. Your original line joins the chat after your reply. **Listen only** and **Hide my script** override the corresponding previews and replace scripts with waveforms. The final review reveals your original lines.

Select **Score** during Conversation to review your completed replies. The conversation timer keeps running. Each reply lists missing, extra and substituted words, or characters for Mandarin. Skipped and silent replies count as zero, with the script counted as missing. If you hide your own script, corrections appear at the end. Bot lines and upcoming turns do not count.

Choose **Advanced pronunciation** for English sound feedback. Each aligned reply shows a pronunciation score out of 10. Each word shows its expected IPA and a score out of 100. For sounds below 60, the review highlights the sound and suggests a contrast when available. For example, if the transcript says “bride” for “bright”, check the final /t/ tile and compare it with /d/. Word differences come from recognition and sound scores come from the recording.

1. Select **Conversation**, a grade, a unit and the role you want to speak. The computer voices the other two roles. **Back** returns to the units, then to the grades.
2. For English, choose a scoring mode. Open **Settings** to adjust the reply timer, speaker IDs, speed and volume. Click **Save settings** to return. In Settings, use **Listen only** to hide bot scripts and **Hide my script** to practice from memory. The level indicator moves during recording and playback. The recognized reply remains visible. Use **Show details** after the last turn for pronunciation feedback.
3. Click **Start conversation**. The speaker header appears before playback. Once playback finishes, the sentence and any Mandarin pinyin appear briefly at the top and stay in the conversation history. **Listen only** keeps them hidden. Skipping playback leaves the sentence hidden. When the microphone opens, speak once. Click **Submit reply** or wait for the timer. **Pause** interrupts the current line and **Resume** restarts it. **Skip turn** advances, and **End** leaves the session. Model loading or an inference in progress can delay cancellation.
4. Review the final score out of 10 and the personal best for your unit, role and scoring mode. The final review totals only your turns. Use **Score** to toggle the review panel and **Hide details** to collapse mistakes. Select a reply number or **Go to line** to find the corresponding message. **Play reply** replays your own recording when it is at most 60 seconds long. The app keeps those clips in memory until the session resets. Colored tiles show individual English sound scores out of 100. Scores below 60 are practice suggestions. Scroll through the line numbers to find the original text, microphone transcript and estimated English IPA. **Hide my script** postpones the original text and corrections until the conversation ends. Silence and skipped learner turns earn zero. An unaligned Advanced turn retains the transcript and earns zero for pronunciation.

| Setting | Behavior |
| --- | --- |
| Auto | Three preparation seconds plus one per word or Mandarin character, minimum five seconds |
| Fixed | 1–3600 seconds, initially 60 |
| No limit | Wait for Submit, even after silence |
| Piper voice dropdowns | Select an English voice for each role. Anna, Ben and Clara start at 0, 66 and 4. |
| Speed / volume | 50–150% speed and 0–100% playback volume for generated voices |

The reply timer controls when capture ends. Advanced scoring accepts one line with up to 15 seconds of speech. The recorder discards extended quiet periods. Word match and Basic scoring have a one-hour retained-audio safety limit. Preferences and best scores are saved under `%LOCALAPPDATA%\VoiceNotes\English.ini`. The app keeps microphone recordings in memory. Online tests send transcripts to the teacher server for MySQL storage and scoring.

The client shows separate **Text** and **Pronunciation** scores for English Advanced mode on each learner turn and at the end of the conversation. Each score uses one decimal place out of 10. The selected evaluation mode still determines the overall score and personal best. Hidden corrections appear after the final turn.

### Writing a unit with optional speakers

For the Windows client, copy [the example unit](materials/en/1.example.txt) to `english/materials/en/1.txt` and restart the app. This replaces only the first English unit. Use slots `1.txt` through `5.txt` under `en`, `ru` or `zh`. Rename the file to restore the bundled unit. Rebuild Android to include the same lesson.

Write one sentence per line in UTF-8. You can mix these formats in the same file.

```text
Good morning!|Anna|66|001.mp3
Good morning!|Anna|66
Good morning!|Anna
Good morning!
```

The optional first line `@Title|Description` replaces the original title and summary. Without it, the unit keeps its title and sentences starting with “A ” are literal. A file can contain a single sentence. Blank lines and lines starting with `#` are ignored.

Use Anna, Ben or Clara (A/B/C). English Piper IDs range from 0 to 903. An omitted ID uses the role’s voice. Russian and Mandarin use the saved role voice and ignore English TXT voice IDs. In Automatic mode an omitted filename uses the sentence number, such as `002.mp3` for line two. A missing recording falls back to Piper. An invalid sentence, role, ID or filename produces an error with the file and line number.

Example with a title and legacy fields

```text
@The red bicycle|A family photo
Look at that bright red bicycle!|Anna
Your aunt learned to ride on that bike.|B
I remember that yellow helmet!|Clara|66
Did she ride all the way home?|66
```

- **Anna, Ben, Clara** or **A, B, C** select the conversation role and its configured voice.
- For a sentence without a speaker, choose **Settings → Piper voices → Default speaker** and save. Anna is the initial default. A numeric English Piper ID (0–903) alone keeps the default role for Conversation.
- Use `Sentence|Clara|66` to specify both a role and a suggested voice. Clara remains selectable in Conversation regardless of the voice ID.
- In files with a title, the original prefix format, such as `B Your aunt learned to ride on that bike.`, still works. For a literal sentence beginning with the article A, use a trailing separator as in `A photo brings back a story.|`.
- Conversation offers only roles present in the unit. Use Study to hear every line. Mandarin pinyin appears for sentences in `coredata/zh/pinyin.txt`.

### Speaker accents

Open a speaker list to see the accent next to each ID. Of 904 LibriTTS voices, 755 have an estimated accent from [Parler-TTS speaker descriptions](https://huggingface.co/datasets/parler-tts/libritts-r-filtered-speaker-descriptions) ([CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). The other 149 show **Accent unknown**, including ID 66. These tags describe the original recordings and may differ from Piper’s output. Lessac and Ryan show the model locale **US English**.

The Mandarin picker maps all 174 AISHELL-3 IDs to [AISHELL-3 speaker regions](https://huggingface.co/datasets/AISHELL/AISHELL-3/blob/main/spk-info.txt) from Beijing Shell Shell Technology Co., Ltd. ([Apache 2.0](https://www.apache.org/licenses/LICENSE-2.0)). The labels are Northern, Southern and Other. Huayan and the Russian voices show **Accent unknown**. Both lists work offline.

To regenerate both clients’ tables, put the seven Parler-TTS Parquet splits and AISHELL-3 `spk-info.txt` in one folder. With DuckDB installed, run `python3 tools/voice_accents.py FOLDER`. It matches numeric reader IDs and AISHELL-3 speaker codes, normalizes labels and writes the entries in model order.

### Selecting a Piper voice

Select **English → Settings → Piper voices**. Use the first dropdown under each role to select **LibriTTS High**, **Lessac Medium** or **Ryan Medium**. Save settings, then play an example for that role. Use **Reference audio → Voice only** to hear the model even if an MP3 is present. Automatic mode uses it when the recording is missing.

Lessac and Ryan each have one fixed voice. They take priority over numeric TXT speaker IDs and hide the ID dropdown. Switching back to LibriTTS restores the saved selection. Settings apply to Study, Conversation and classroom examples. The portraits for the two dedicated models are illustrative.

The [Lessac](https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/vits-piper-en_US-lessac-medium-int8.tar.bz2) and [Ryan](https://github.com/k2-fsa/sherpa-onnx/releases/download/tts-models/vits-piper-en_US-ryan-medium-int8.tar.bz2) int8 packages add about 35.4 MiB combined. Each folder contains its ONNX file, tokens and model card. See [Lessac](../coredata/en/lessac/MODEL_CARD) and [Ryan](../coredata/en/ryan/MODEL_CARD) for dataset terms before distributing. Both files remain unencrypted in the optional encrypted installer.

[View the Piper dropdowns in Settings](tests/piper-voices.png)

For LibriTTS, turn on **Settings → Piper voices → Use my voices** to override voice IDs in English materials. For example, if Clara is set to 4, `Hello!|Clara|66` plays with voice 4 when enabled and voice 66 when disabled. This switch starts off and applies to **Hear example**, **Play all** and bot turns. Lines without an ID always use the selected voice.

In **Settings → Piper voices**, choose LibriTTS and open the second dropdown under Anna, Ben or Clara. Each entry shows the speaker ID (0–903) and its LibriTTS label when the model metadata is available. Choose **Save settings**, then select a line for that role in Study and press **Hear example**. Saved speaker IDs from earlier versions are retained. Russian and Mandarin have separate selectors under **Speech voices**.

## How practice is scored

After a Study recording or the final Conversation turn, use **Show details** if the review is collapsed to review missing, extra and substituted words, flagged sounds and skipped lines. In English Study you can also select an aligned word and click **Play word** to hear your attempt. **Hide details** returns to the summary without removing the transcript.

**Total** uses the selected scoring mode. **Words** measures transcript accuracy, or **Characters** for Mandarin. **Pronunciation** shows the English acoustic alignment score. All three use a 10-point scale. In English Study and Advanced Conversation the total can equal pronunciation. A skipped reply counts as zero toward the total. The pronunciation average includes only replies with alignment. Russian and Mandarin show sound similarity separately and mark pronunciation unavailable.

Each missing, extra or substituted word counts once. Mandarin uses characters. Each aligned English sound scoring below 60/100 counts as one pronunciation flag, so a word can have multiple flags. These are practice cues and can include recognition errors. Skips and unaligned speech appear separately. A recording without phone alignment shows **not assessed** for pronunciation flags. English Word match and Basic also display supplementary phoneme feedback for takes up to 15 seconds when alignment succeeds. This does not change their scoring formulas.

**Sound similarity** compares the recording with synthesized reference audio. It is an estimate of acoustic resemblance, not a phoneme or Mandarin tone assessment. It appears in Russian, Mandarin and English Word match or Basic modes for recordings up to three minutes. For longer replies, the client displays the text result and omits the sound estimate from the average.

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
| [client/res](client/res/) | Program icon, theme backgrounds, SVG icons, artwork and Windows manifest |
| [client/include](client/include/) | ONNX Runtime, VS2010 compatibility definitions, PicoJSON and NanoSVG |
| [shared](shared/) | Signature code shared with the [key generator](keygen/) |
| [server](server/) | Shared dashboard and MySQL API with Node.js and [native C++](server/msvc/) backends |
| [tests](tests/) | Client checks, sample audio and screenshots |

### Windows interface source map

[windows.cpp](client/src/ui/windows.cpp) contains the Win32 entry point, message loop and shared `App` state. [modern.h](client/src/ui/modern.h) coordinates painting. The `.inl` files contain related `App` member definitions and compile through `windows.cpp`. Open the **Interface** filter in Visual Studio to browse them.

| Task | Files in [client/src/ui](client/src/ui/) |
| --- | --- |
| Startup and full screen | `startup.h`, `window_mode.h`, `preferences.inl` |
| Language selection and licensing | `language_selection.inl`, `language_view.inl`, `activation.inl` |
| Settings, themes and controls | `settings_view.inl`, `themes.h`, `selectors.inl`, `buttons.inl` |
| Control creation and positioning | `create_controls.inl`, `designer.inl`, `layout.inl`, `page_visibility.inl`, `scrollbars.inl` |
| Drawing, pictures and fonts | `drawing.inl`, `images.h`, `background.inl`, `fonts.inl`, `rich_text.inl` |
| Input and session state | `commands.inl`, `session.inl` |
| Study | `lesson_view.inl`, `sentence_dialog.inl`, `sentence_list.inl`, `pronunciation_guides.inl` |
| Conversation | `conversation.inl`, `voices.inl`, `avatars.inl` |
| Scores and feedback | `scoring.inl`, `study_review.inl`, `conversation_review.h` |
| Preparation, recording and playback | `audio_files.inl`, `speech_jobs.inl`, `playback_events.inl`, `worker.h` |

## Code and verification

Run `bash tests/run.sh prepare` from the Windows project directory on Linux to test preparation, playback generation and recognition in all three languages and pronunciation scoring in English.

- [modern.h](client/src/ui/modern.h) draws the sidebar, lesson cards, waveforms and controls with GDI+. [windows.cpp](client/src/ui/windows.cpp) handles the native interface, session state, asynchronous jobs and settings. [audio_win.h](client/src/speech/audio_win.h) uses WinMM.
- [speech.cpp](client/src/speech/speech.cpp) runs the offline models. [lesson.cpp](client/src/speech/lesson.cpp) implements script loading, alignment and GOP. [basic.cpp](client/src/speech/basic.cpp) implements MFCC/DTW.
- [nanosvg.h](client/include/nanosvg.h) reads the SVG icons. It is [NanoSVG](https://github.com/memononen/nanosvg) under the [zlib license](client/include/LICENSE.nanosvg).
- [The ONNX Runtime 1.17.1 header](client/include/onnxruntime_c_api.h) has compatibility guards around optional provider constructors for v100 and is from the Android project's matching runtime version, under the [MIT license](client/include/LICENSE.ort). See the [shared speech assets](../coredata/study/) for model and dictionary notices.
- On Linux x86-64, run `english/tests/run.sh` from the workspace. Add `--audio` to test the WAV input and actual model inference. This uses the bundled Linux runtime and GCC. The Windows interface was also smoke-tested in Wine with a temporary compatibility forwarder for a Windows API absent from Wine 6. The forwarder is not included in the Windows app. A native MSVC build and physical Windows audio devices still need verification.
