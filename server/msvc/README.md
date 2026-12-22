# EnglishServer for Windows x64

This C++ console program serves the English Practice dashboard and REST API through Windows HTTP.sys. It runs without Node.js, npm, CMake or the speech models. It uses the same frontend, MySQL 5.7 schema, session format, password hashes and word scoring as the Node server. Choose one backend per deployment. Stop the other one before switching.

## Build and deployment

Open `english/EnglishPractice.sln` in Visual Studio 2010 SP1 with Visual C++ x64 tools, the Windows SDK and .NET 4. Select **Release | x64**, then right-click **EnglishServer → Build**. Alternatively, run `server\msvc\build.cmd` from the english directory. This builds only the server. No database or credentials are needed to compile it.

Deploy the complete `english\bin\server` folder. The executable loads its dashboard, DLLs and SQL relative to its own location. Install the Microsoft Visual C++ 2015–2022 x64 Redistributable for the two runtime DLLs. A prebuilt package is in `english\installer\EnglishServer-Windows-x64.zip`. It was cross-compiled with MinGW-w64. Native VS2010 compilation and HTTP.sys execution still need Windows verification.

## First run

1. Use the existing English Practice database, or create one in MySQL 5.7 with native JSON support. For a new installation, run the following SQL as the database administrator after replacing the placeholder password.

```sql
CREATE DATABASE english_practice CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
CREATE USER 'english'@'localhost' IDENTIFIED BY 'REPLACE_WITH_DATABASE_PASSWORD';
GRANT SELECT, INSERT, UPDATE, DELETE, CREATE, REFERENCES ON english_practice.* TO 'english'@'localhost';
```

2. HTTP.sys requires a URL reservation for the account running the server. From an elevated PowerShell window under that same account, reserve the exact address once if it has no existing reservation. For a different service account, substitute its Windows account name.

```powershell
netsh http add urlacl url=http://127.0.0.1:18764/ user="$(whoami)"
```

### Database settings in server.conf

Open PowerShell in the folder containing `EnglishServer.exe` (normally `english\bin\server`). Create the local file only if it is missing, then edit it.

```powershell
if (!(Test-Path .\server.conf)) { Copy-Item .\server.conf.example .\server.conf }
notepad .\server.conf
```

Save as UTF-8. Match these settings to the **MySQL account** you created. Replace the password below with your own.

```ini
DB_HOST=127.0.0.1
DB_PORT=3306
DB_NAME=english_practice
DB_USER=english
DB_PASSWORD=REPLACE_WITH_DATABASE_PASSWORD
```

The password is the entire text after the first `=`, including spaces, `#` and extra `=` characters. Do not surround it with quotes. Put comments on separate lines starting with `#`. Optional `DB_SOCKET` selects a local database socket. Use `DB_PORT` for MySQL and `PORT` in the environment for the web listener.

The server reads the file at startup and during initialization. Restart after edits. Environment variables override matching file settings. If you prefer to keep the password out of the file, leave `DB_PASSWORD=` blank and set it in the server's environment before each launch.

```powershell
$env:DB_PASSWORD = (Get-Credential -UserName english -Message 'MySQL password').GetNetworkCredential().Password
```

A saved password is plain text. Restrict file access to the server account and trusted administrators. Keep the file outside `frontend`. Keep your local copy when upgrading. The packages contain only the example. Dashboard and student passwords are separate from the database password.

### Initialize and run

For a new database, create the first administrator with a password of 10 to 128 characters. For an existing installation with a current schema, skip initialization and run the server. To initialize missing tables in an older database, back it up and run `--init` with its database settings. It preserves accounts and results. When upgrading from a schema without an administrator, the oldest active teacher becomes administrator.

```powershell
$env:ADMIN_USER = 'teacher'
$env:ADMIN_PASSWORD = (Get-Credential -UserName teacher -Message 'New dashboard password').GetNetworkCredential().Password
.\EnglishServer.exe --init
Remove-Item Env:ADMIN_PASSWORD
```

For normal daily use, start MySQL and run this command from the server folder. With the connection settings saved in `server.conf`, no other commands are needed.

```powershell
.\EnglishServer.exe
```

Visit http://127.0.0.1:18764/ and sign in as the administrator. Use **Staff**, **Students**, **Materials** and **Tests** to prepare a class. A local Windows client can use the same address in **Settings → Test server**. Use **Ctrl+C** for shutdown.

The server listens on IPv4 loopback only. To change ports, set `PORT` and reserve the matching URL. For remote students, use an HTTPS reverse proxy on this computer with a trusted certificate. Forward the site root and /api to the loopback address. All proxied logins share the server's failed-login limit of 30 per minute. Configure the proxy accordingly. Keep MySQL and the legacy development tools on a controlled network.

## Run as administrator, teacher or student

| User | Where to sign in | What to do |
|---|---|---|
| Administrator | Browser dashboard | Sign in as `teacher` with the password set during initialization. Under **Staff**, create accounts for teachers or read-only viewers. |
| Teacher | Browser dashboard | Under **Students**, save an active username and a password of 10–128 characters. Add reading cards in **Materials**. In **Tests**, choose the class, test name, time limit, sentences and students. Click **Create closed test**, then **Open test**. |
| Viewer | Browser dashboard | Review **Live tests**, **Test logs**, **Archive** and **Reports**. Download Excel or CSV reports. |
| Student | Windows client | Open `english\bin\EnglishPractice.exe`, set **Settings → Test server**, then sign in under **Test room** with the account supplied by the teacher. |

Students click **Refresh**, select an assigned open test by number, class and name, then click **Enter test → Start test**. Use **Record answer** and **Submit recording** for each sentence. **Leave test** returns to the list and keeps saved answers. A running timer continues. After the last answer click **End, evaluate and submit**, then **Return to tests → Sign out**. When time expires, saved answers are submitted automatically and missing answers count as zero.

On the server PC, browse to http://127.0.0.1:18764/ and use that same address for a client running on this PC. On other computers, use the HTTPS address of the configured reverse proxy, such as `https://english.school.example`. The client needs the site address without `/api`. Students never need the MySQL password or a copy of `server.conf`.

## Dashboard sidebar

After signing in, use the left sidebar to switch pages. On smaller screens, select **Menu** to open the links. The highlighted link shows the current page.

| Group | Pages |
| --- | --- |
| Classroom | Live tests, Tests, Materials |
| Results | Test logs, Reports, Archive |
| People | Students, Staff |
| Account | My profile |

Viewers see **Live tests** and the **Results** group. Teachers also have **Tests**, **Materials** and **Students**. Only administrators see **Staff**.

## Face authentication for a test

Face authentication is optional and off by default. It compares a USB camera photo with a separate photo enrolled by a teacher or administrator. Students cannot change the reference by editing their profile avatar.

**Upgrade both the server and the Windows client.** Stop the server, back up the database, and run `EnglishServer.exe --init` or `npm run init` with the existing connection settings. Restart the server. Initialization creates `face_enrollments`, `face_tests` and `face_passes`.

1. In **People → Students**, create a student or click **Edit**. Under **Face authentication**, choose a clear, authorized photo showing one face. Check the preview and click **Save account**. The browser center-crops the enrollment photo to 192 × 192 pixels. Use **Remove enrollment** and save to delete it. Enrollment changes through account edits sign that student out.
2. In **Classroom → Tests**, check **Require face authentication**. Select enrolled students, create the test and click **Open test**. Every selected student must already have an enrollment photo.
3. In the Windows **Test room**, select that test and click **Enter test**. The dialog opens a USB video device. Center one face, choose **Capture**, then **Retake** or **Verify**. Only **Verify** sends the captured JPEG to the classroom server. Cancel leaves the student in the test list. If the camera is unavailable, check Windows camera access for desktop apps and close other camera apps.
4. The server requires a successful match before it releases the test prompts. A rejected match requires another **Enter test** attempt. **Start test** and the scheduled deadline still apply. Automatic reconnection within the verified session reuses the same attempt. A new login requires verification again.

**Limits and privacy.** The server compares one still image. Printed or displayed images may fool this check. It cannot prove liveness. Check results with a teacher before making consequential decisions and provide a supervised alternative if matching fails. Obtain appropriate authorization before enrollment. Protect the reference photos stored in MySQL and its backups. The application processes the camera image in memory and does not save it to the database or logs. Use HTTPS for remote clients.

Matching runs locally on the server. Keep the included `face` folder and ONNX Runtime files with the server. The native server runs the matcher directly. Node.js invokes the bundled x64 helper over standard input on Windows or Linux. On Linux, restore execute permission with `chmod +x face/face-match` if needed. No model download is required at runtime.

## Test scheduling and incident logs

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

**Upgrade once before signing in.** Stop the server, back up MySQL and use the database settings for the existing installation. Run `EnglishServer.exe --init` for the Windows server or `npm run init` for Node.js, then restart the server. This creates the shared `user_profiles` table. Existing users initially see the male avatar and can change it.

- In **Account → My profile**, select **Male**, **Female** or **Upload photo**, then **Save photo**. The browser crops JPEG, PNG or WebP files up to 5 MB to a square and saves a 128 × 128 JPEG in MySQL. The same picker appears in **Students** and **Staff**.
- To change your password, open **My profile** in the dashboard or sign in to **Test room → Change password** in the Windows client. Enter the current password and confirm a different password of 10–128 characters. Other sessions are signed out.
- To reset someone else's password as an administrator, open **People → Students** or **People → Staff**, click **Edit**, enter a new password under **Reset password** and save. Share it privately. Saving account edits signs the user out. A blank reset field preserves the existing password. Teachers can set a password when creating a student. Only administrators can reset an existing user's password.
- In the Windows client, **Settings → Check devices** lists the microphone, headphones and USB camera. The same check runs before **Start test**. If a device is missing, choose **No** to reconnect it and retry, or **Yes** to continue. Spoken answers need a working microphone. Windows may identify analog headphones as speakers and an internal camera as a USB device. The check reads device information without recording audio or video.

The authenticated JSON API supports `GET /api/profile`, `PUT /api/profile` with `avatar` and `PUT /api/password` with `currentPassword` and `newPassword`. Account create and edit requests accept an optional `avatar` of `male`, `female` or a JPEG data URL up to 24 KiB.

## HTTPS for remote clients

Both backends currently serve HTTP. The Windows client requires HTTPS for remote servers. To use the dashboard and student clients over HTTPS, run a reverse proxy on the server computer and keep the backend on `127.0.0.1:18764`.

```text
Browser or Windows client
    │ HTTPS on port 443
    ▼
Reverse proxy with a trusted certificate
    │ HTTP on 127.0.0.1:18764
    ▼
EnglishServer.exe or Node.js → MySQL
```

1. Choose a DNS name that resolves to the proxy from each client, for example `english.school.example`. Obtain a certificate that covers that name. On an offline school network, install the issuing internal CA's root certificate on each client through your normal device management process.
2. Run one backend and verify the dashboard locally at `http://127.0.0.1:18764/`.
3. Configure the proxy to forward the entire site, including `/api/`. For Nginx, place the following server block inside the `http` context. Replace the sample name and paths. Keep the private key outside the web directory.

```nginx
server {
    listen 443 ssl;
    server_name english.school.example;
    ssl_certificate     /path/to/fullchain.pem;
    ssl_certificate_key /path/to/private.key;

    location / {
        proxy_pass http://127.0.0.1:18764;
        proxy_set_header X-Real-IP $remote_addr;
        proxy_set_header X-Forwarded-Proto https;
    }
}
```

4. Validate the proxy configuration with `nginx -t`, start or reload Nginx, and allow the intended client network to reach the proxy on port 443. Keep MySQL and the backend port private.
5. On another computer, open `https://english.school.example/` and verify that the browser trusts the certificate. In **Settings → Test server**, save `https://english.school.example` without `/api`. Sign in to **Test room** and refresh the assignment list.

IIS with reverse proxy support can serve the same purpose. For client IP logging behind a local proxy, see [Runtime logging](#runtime-logging). See also the Nginx guides to [HTTPS certificates](https://nginx.org/en/docs/http/configuring_https_servers.html) and [proxy forwarding](https://nginx.org/en/docs/http/ngx_http_proxy_module.html).

### Proposed native HTTPS for Windows

A future MSVC version could use HTTP.sys with a certificate from the Windows certificate store and an [HTTP.sys certificate binding](https://learn.microsoft.com/en-us/windows-server/administration/windows-commands/netsh-http). This would remove the need for a separate proxy on standalone Windows installations.

**Design example only.** The current configuration parsers reject these keys. Do not copy this block into `server.conf`.

```ini
HTTP_ENABLED=0
HTTP_PORT=18764
HTTPS_ENABLED=1
HTTPS_PORT=443
HTTPS_HOST=english.school.example
HTTPS_CERT_THUMBPRINT=YOUR_CERTIFICATE_THUMBPRINT
```

## Runtime logging

Edit the local `server.conf` and restart the server. These are the defaults.

```ini
LOG_LEVEL=info
LOG_FILE=server.log
LOG_PROXY_IP=0
```

The server creates a private application log under `logs/server.log` beside `EnglishServer.exe`. Each line is a separate JSON object. Times are UTC. To follow the log from the server directory, run `Get-Content .\logs\server.log -Tail 20 -Wait` in PowerShell.

```json
{"time":"2026-12-21T10:08:05Z","level":"info","who":"student","what":"POST /api/attempts/1/status started 200","ip":"127.0.0.1"}
```

| Minimum level | Events recorded |
|---|---|
| `debug` | All levels, including dashboard assets, reads and two-second polling |
| `info` | Server lifecycle, successful logins, changes, downloads, deadline submissions, errors and fatal failures |
| `error` | Failed requests, including invalid credentials and denied access, background errors and fatal failures |
| `fatal` | Failures that prevent startup or initialization after the logger opens |

The `who` field identifies the authenticated account. A failed sign-in with a valid username uses `unverified:name`. Other unauthenticated requests use `anonymous`. Background actions use `server` and IP `-`. Request entries include the HTTP method, action and response status. Passwords, bearer tokens, query strings, student transcripts and request bodies are excluded.

The default IP is the direct peer. Behind a reverse proxy, this is usually `127.0.0.1`. Set `LOG_PROXY_IP=1` only if a trusted local proxy is the sole entry point and overwrites `X-Real-IP` with the actual client address. This setting affects logging only.

Use a file name ending in `.log` with 1–60 letters, digits, underscores or hyphens before the extension. Paths are rejected. Environment variables override the file settings. Configuration errors appear on the console. The log appends across restarts without automatic rotation. Restrict access to the logs and archive or remove old files according to your retention needs.

## Code map

| File | Responsibility |
|---|---|
| src/windows.cpp | HTTP.sys listener, four request workers, deadline loop and shutdown |
| src/api.cpp | Static dashboard, request validation, sessions, routing and authorization |
| src/config.cpp | Database and logging settings from server.conf and environment overrides |
| src/log.cpp | Thread-safe JSON Lines logging, severity filtering and client IP selection |
| src/database.cpp | MySQL Connector/C, UTF-8 conversion, transactions and database initialization |
| src/auth.cpp | libsodium scrypt, tokens, staff privileges and student accounts |
| src/tests.cpp | Materials, assignments, test visibility, archive and restore |
| src/attempts.cpp | Saved answers, transitions, deadline enforcement and word scoring |
| src/reports.cpp | Live monitoring, history, attendance, elapsed time and ranking |
| src/export.cpp and src/workbook.inc | CSV and single-sheet XLSX exports |

## Verification from source

The optional shared integration tests use Node 12 as a test runner. Use a new empty database ending in `_test`, set the database environment variables, and reserve an unused loopback test port as above. With the server dependencies installed, run these commands from `english\server`. The suite starts and stops the server itself and leaves test rows for inspection.

```powershell
$env:DB_NAME = 'classroom_test'
$env:PORT = '19876'
$env:NATIVE_TEST_EXE = (Resolve-Path '..\bin\server\EnglishServer.exe').Path
npm test
Remove-Item Env:NATIVE_TEST_EXE
```

For non-Windows testing, `tests/loopback.cpp` uses cpp-httplib 0.18.3 as a test-only HTTP adapter. Compile that file with all src/*.cpp except windows.cpp, including `../face/matcher.cpp` and linking ONNX Runtime, using C++11, pthreads, MySQL client headers and libraries, libsodium and the cpp-httplib header. Point NATIVE_TEST_EXE at the resulting executable. This runs the actual C++ handlers against MySQL but does not exercise HTTP.sys. The adapter is excluded from the Visual Studio build.

## Third-party components

The face folder includes the YuNet and SFace models and licenses for both models, stb_image and ONNX Runtime.

* MySQL Connector/C 6.1.11 Windows x64 is supplied in vendor/mysql. See its COPYING and README files. Downloaded from https://cdn.mysql.com/archives/mysql-connector-c/mysql-connector-c-6.1.11-winx64.zip
* libsodium 1.0.20 Windows x64 comes from the libsodium NuGet package. See vendor/sodium/LICENSE. The build creates an import library from sodium.def.
* The server reuses the repository's client/include/picojson.h. See the notice in that header.

The deployed licenses folder contains the connector notices and libsodium license. Review the included distribution terms before redistributing binaries.
