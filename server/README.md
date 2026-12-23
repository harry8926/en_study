# English Practice classroom server

For the native Windows backend, see [EnglishServer for MSVC](msvc/README.md). Both backends share this dashboard and MySQL database. The instructions below run the Node.js backend.

Runs on Node.js **12.22.12**, npm **6.14.16** and **MySQL 5.7**. Verified with MySQL 5.7.42. Uses Express 4 and MySQL2 with a version 1 lockfile. The teacher dashboard runs in a browser. English Practice for Windows 1.3 or later acts as the student client. Only the server connects to MySQL.

Node 12 is [end-of-life](https://nodejs.org/en/about/previous-releases). Keep this legacy deployment on a controlled network. The default listener is loopback. For other PCs, put a maintained HTTPS reverse proxy in front of it with a certificate trusted by the clients. Forward the site root and /api to the same loopback listener. Do not expose MySQL to students.

The schema uses native JSON columns for prompts, answers and score details. Use a MySQL 5.7 release with native JSON support. Initialization checks the database version before creating tables. The server uses UTC sessions and utf8mb4_unicode_ci for new tables.

## Source layout

Run commands from `english/server`. The current layout keeps the entry points, HTTP routes and database schema compatible with the previous release. Moving the source files requires no database migration. When replacing an older installation, extract the package to a clean directory and retain your database environment settings.

| Location | Responsibility |
|---|---|
| [server.js](server.js) | Starts the HTTP listener and checks for expired tests |
| [init.js](init.js) | Runs database initialization for `npm run init` |
| [backend/logger.js](backend/logger.js) | Request and server event logging |
| [backend/app.js](backend/app.js) | Configures Express, access checks, route mounting, static files and errors |
| [backend/routes/](backend/routes/) | REST endpoints for sessions, classroom attempts, students, staff, materials, tests, monitoring and reports |
| [backend/services/](backend/services/) | Attempt transitions, deadlines, grading, passwords, attendance, ranking and spreadsheet generation |
| [backend/db/](backend/db/) | MySQL pool, transactions, initialization and [schema](backend/db/schema.sql) |
| [backend/validation.js](backend/validation.js) and [backend/http.js](backend/http.js) | Input validation and JSON request handling |
| [frontend/](frontend/) | Browser markup, styles, icon and dashboard entry point |
| [frontend/js/](frontend/js/) | Browser modules for API access, UI helpers, live monitoring, logs, reports and management forms |
| [tests/integration.js](tests/integration.js) | REST and MySQL integration tests for `npm test` |

For example, the report screen starts in [frontend/js/reports.js](frontend/js/reports.js). It requests a test through [backend/routes/reports.js](backend/routes/reports.js). [The report service](backend/services/reports.js) builds the ranked roster and [the export service](backend/services/exports.js) formats it as CSV or Excel.

Express serves only the contents of `frontend/` as public files. Open the dashboard through the server URL so the browser loads the JavaScript modules from the same origin as the API. No separate frontend build is needed.

## Upgrade an existing server

Stop the server and back up the database. Extract the updated offline server ZIP or install the locked dependencies with `npm ci --ignore-scripts` from source. With the existing database settings, run `npm run init` and then `npm start`. This adds missing tables while preserving assignments and results. Check the administrator selection below before upgrading.

## First run

1. Install Node 12.22.12 and MySQL 5.7 on the teacher computer. In a MySQL administrative session, provision an empty database and a dedicated account. Replace the placeholder password with a unique secret.

```sql
CREATE DATABASE english_practice CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
CREATE USER 'english'@'localhost' IDENTIFIED BY 'REPLACE_WITH_DATABASE_PASSWORD';
GRANT SELECT, INSERT, UPDATE, DELETE, CREATE, REFERENCES ON english_practice.* TO 'english'@'localhost';
```

2. Open a terminal in the server directory. If installing from Git, run `npm ci --ignore-scripts`. The offline server ZIP includes the dependencies, so you can skip that command after extracting it.
### Database settings in server.conf

Open PowerShell in the folder containing `server.js` (normally `english\server`). Create the local file only if it is missing, then edit it.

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

### Optional .env file

The server reads process environment variables. Node 12 does not automatically load `.env`. From the server directory, copy [.env.example](.env.example) to `.env` and set your MySQL password. Keep one literal `KEY=value` per line without quotes. The following commands load the values into the current shell and override matching `server.conf` settings.

**Bash**

```bash
if [ ! -e .env ]; then (umask 077 && cp .env.example .env); fi
# Edit .env before continuing.
while IFS= read -r line || [[ -n $line ]]; do
  [[ $line =~ ^[A-Z_]+= ]] && export "${line%$'\r'}"
done < .env
```

**PowerShell**

```powershell
if (!(Test-Path .env)) { Copy-Item .env.example .env }
notepad .env
Get-Content .env -Encoding UTF8 | ForEach-Object {
    if ($_ -cmatch '^([A-Z_]+)=(.*)$') {
        [Environment]::SetEnvironmentVariable($Matches[1], $Matches[2], 'Process')
    }
}
```

Follow the initialization steps below for a new database. For an existing installation, run `npm run start:node` or `npm run start:windows`. Open [the dashboard](http://127.0.0.1:18765/) when using the example ports. Reload the file in a fresh shell after changes. Git ignores `.env`. Keep it private and outside `frontend`.

### Initialize and run

For a new installation, set the first administrator password in PowerShell. Use 10–128 characters.

```powershell
$env:ADMIN_USER = 'teacher'
$env:ADMIN_PASSWORD = (Get-Credential -UserName teacher -Message 'New dashboard password').GetNetworkCredential().Password
npm run init
Remove-Item Env:ADMIN_PASSWORD
```

On Linux, use the same file. For first-time initialization in Bash, run the following from the server folder.

```bash
read -rsp 'New dashboard password ' ADMIN_PASSWORD && echo
export ADMIN_PASSWORD ADMIN_USER=teacher
npm run init
unset ADMIN_PASSWORD
```

For regular use, start MySQL, run `npm start` and open [the dashboard](http://127.0.0.1:18764/). Press **Ctrl+C** to stop. Optional environment variables HOST and PORT default to 127.0.0.1 and 18764.

## Launch the dashboard and API together

After database setup, start MySQL and run one command from the `server` directory with Node.js 12 and the package dependencies installed.

| Command | Processes |
| --- | --- |
| `npm run start:windows` | Windows `..\bin\server\EnglishServer.exe` and the dashboard |
| `npm run start:node` | Node.js `server.js` and the dashboard |
| `npm run start:frontend` | Dashboard only, using an already running local API |
| `npm start` | Original Node.js backend with its built-in dashboard |

Open [the separate dashboard](http://127.0.0.1:18765/). It serves `frontend/` on loopback and forwards `/api/` to `127.0.0.1:18764`. Keep Windows students connected to the backend URL. Both backends still serve their built-in dashboard on port 18764. Press Ctrl+C to stop the launcher and any backend it started.

Set `FRONTEND_PORT` and `PORT` to change the dashboard and API ports. Keep the API reachable on loopback. For a separately unpacked Windows server, point `ENGLISH_SERVER_EXE` to the executable. It uses its own adjacent `server.conf` and deployment files. The Node backend uses `server/server.conf`.

```bat
set "ENGLISH_SERVER_EXE=C:\EnglishServer\EnglishServer.exe"
set "FRONTEND_PORT=18765"
npm run start:windows
```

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

The server creates a private application log under `logs/server.log` beside `server.js`. Each line is a separate JSON object. Times are UTC. To follow the log from the server directory, run `Get-Content .\logs\server.log -Tail 20 -Wait` in PowerShell.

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

## Staff privileges

On a new installation, the account created from `ADMIN_USER` and `ADMIN_PASSWORD` is the administrator. The default username is `teacher`. On the first upgrade, the active teacher with the lowest user ID becomes administrator and must sign in again. Other existing teachers keep teacher privileges. Running initialization again preserves role assignments.

| Role | Access |
|---|---|
| Administrator | All teacher capabilities plus **Staff** to create, edit, disable or change staff roles and passwords |
| Teacher | Manage student accounts, materials and tests, monitor progress, archive and restore, view and export reports |
| Viewer | Read live results, attempt details, logs, archive and reports, including downloads |
| Student | Use the Windows client to access study materials and personal assignments |

Staff access spans all classes on this server. Only grant it to people authorized to see all student data. Account edits revoke existing sessions. Administrators cannot disable or demote themselves. To transfer control, create a second administrator, sign in with that account, then edit the former one.

## Student registration and test selection

1. An administrator or teacher opens **Students** and saves an active student account with a username and a password of 10–128 characters. Give the credentials to that student privately. Registration is staff-managed. No device enrollment is required.
2. In **Tests**, assign the student and open the test. Repeat for each assignment.
3. In Windows, set **Settings → Test server** to the server origin. Use `http://127.0.0.1:18764` only when client and server run on the same PC. For another PC, use the HTTPS address configured for the server, such as `https://english.school.example`. Omit the path.
4. Sign in at **Test room**. From **Study materials**, click **Assigned tests** to return to the test list. Click **Refresh** for new assignments. The drop-down shows open tests assigned to this account. Use the test number, class and title to distinguish similar names.
5. Select a test and click **Enter test**, then **Start test**. Entering alone does not count as attendance. Click **Leave test** between recordings to return to the list and choose a different assignment. Saved answers remain and the timer continues. Use **End, evaluate and submit** to finish early after saving every answer. After submission, use **Return to tests**. Sign out from the list on shared PCs.

## Reports and archive

1. Choose **Reports** and select a test, or use **Report** on a test card. Click **Refresh** to recalculate the report. Use **Live tests** for automatic updates.
2. Filter by attendance. Students who started are **Attended**. Those who never started are **Pending** while open and **Absent** when closed or archived, including a closed test waiting for its first opening.
3. Final scores are ranked within the test, highest first. Ties share a rank, for example 1, 2, 2, 4. Incomplete and absent attempts have no rank. Duration is elapsed time from start to end in hours, minutes and seconds. It includes time away. Unfinished attempts use the report time or archive time as the cutoff.
4. Choose **Download Excel** (.xlsx) or **Download CSV** (UTF-8). Both exports contain the entire roster even when filtered. The browser displays local times. Exports label times in UTC.
5. After submissions, choose **Tests → Finish test → Archive**. Active timed attempts must finish or expire before archiving. Started untimed attempts also submit on closure. Archived tests leave the live list. Their scores and event history stay in MySQL. Use **Archive → Report** to review results or **Restore** to return a test to the closed list. Reopening retains earlier submissions. Create a new test for a retake.

## Example reading tests

[Dashboard example](../tests/test-examples.png)

Sign in as a teacher or administrator. Open **Tests → Use an example test**, select a language and preview the five prompts.

| Language | Test | First sentence | Grading unit |
| --- | --- | --- | --- |
| EN | A trip to the sea | We are going to the seaside. | Word |
| RU | Поезд к морю | Мы едем к морю. | Word |
| ZH | 坐火车去海边 | 我们去海边。 | Chinese character |

1. Click **Load example**. The dashboard reuses exact sentence matches, adds missing cards to Materials, fills the test name and selects the five cards in order. You can edit the selection. Use one language per test.
2. Enter a class name, choose students and optionally set the time. Select **Create closed test**, then **Open test** when ready. Repeat for each language. Loading an example alone never assigns a test.
3. On Windows choose the matching licensed language on the Home screen before opening **Test room**. Select the assignment and start reading. For a different language, leave the test before switching.
4. After submission, use **Show details** for transcript differences. English also offers local phoneme feedback. Russian grading ignores case and treats ё and е alike. Mandarin grading compares Chinese characters and ignores punctuation. Stress and tones are ungraded.

The [example sentences](frontend/js/examples.js) ship with the dashboard. The server detects language from the script and returns `language` (`en`, `ru` or `zh`) in the student test list. No database migration or example student account is required. Upgrade the dashboard, backend and Windows client together.

## Organize a test

1. Visit [the teacher dashboard](http://127.0.0.1:18764/). Sign in with the teacher account.
2. In **Students**, create a username and password. Edit to rename or disable access. Administrators can also reset the password. Edits revoke existing sessions. Delete is available for accounts without assignments.
3. In **Materials**, add a short English, Russian or Mandarin sentence, title and optional study note per card. Students can browse all cards and hear them with Piper. Use sentences that can be read in 15 seconds. Editing or deleting a card leaves assigned tests unchanged.
4. In **Tests**, enter the class name, test name and a time limit in whole minutes (1–1440, or 0 for unlimited). Check cards in reading order and select students. Create the closed test, then click **Open test**. Finishing a test submits saved work for all started attempts. Delete is available for unused closed tests. Create a new assignment for a retake.
5. In **Live tests**, filter by test or stage and search by username. The table refreshes every two seconds. Each row shows the last recorded stage, progress, score and last activity. Open **Details** for the full event history and per-sentence results. The stage shows the latest recorded activity.

**Live** scores average saved answers only. A dash means no answers have been saved. A score of zero counts toward the average. After submission, **Final** shows the result saved in MySQL. The summary averages only submitted results matching the current filters.

6. In **Test logs**, search by class, student username or test name. The log updates every two seconds and includes started tests, even after closure. Start and end are shown in local time. Each new attempt records the username at start. The end time is the manual end or the deadline, whichever comes first.
7. On Windows, choose **Settings → Test server**, save the server origin, and open **Test room**. Use `http://127.0.0.1:18764` only on the same PC. For a different computer use a URL such as `https://english.school.example` with no path. Sign in with a student account, select an open test, enter, then start. Click **Record answer**, wait for Listening, speak, and click **Submit recording** or wait 15 seconds. The client transcribes locally and saves the text before moving on. After the last answer click **End, evaluate and submit**. A student can leave and re-enter to resume from the last saved answer.
8. Click **Sign out** on the test list when using a shared computer.

### Timed tests

A duration without a scheduled start begins at **Start test**. A fixed end applies to the whole class. Leaving or reconnecting keeps the same deadline. At zero, the Windows client stops recording and requests submission. The server independently checks deadlines every second and on attempt requests. It submits even if the student disconnects and catches up on restart. Only transcripts saved before the deadline count. Missing answers score zero, including any recording still being transcribed. The progress column keeps the actual saved count.

## JSON REST contract

Use the /api prefix, JSON request bodies and an Authorization header containing `Bearer TOKEN` after login. Sessions expire after eight hours. Passwords are stored as salted scrypt hashes. Session tokens are random and stored as hashes in MySQL. Error responses contain an error string.

| Method and route | Request or result |
|---|---|
| POST /login | `{"username":"student","password":"..."}` returns token, username and role |
| DELETE /session | Revoke this login |
| GET /materials | Reading cards |
| GET /tests | Open assignments for this student. Each id is an **attempt ID** |
| POST /attempts/:id/enter | Send `{}`. Returns title, ordered prompts, answered count, stage, minutes, remaining_ms (null without an active timer), timed_out and score if submitted |
| POST /attempts/:id/status | Send `{"stage":"received"}` after parsing, then started before recording, ended after saving all answers, and evaluating before submission |
| PUT /attempts/:id/answers | `{"index":0,"transcript":"My answer"}` with zero-based index. Repeating the same answer is safe |
| POST /attempts/:id/result | Send `{}`. Computes and stores the result once, returning the saved score on retries |
| GET or POST /admin/staff | Administrator only. List staff or create with username, password, active and privilege (admin, teacher or viewer) |
| PUT /admin/staff/:id | Administrator only. Edit staff, with optional password |
| GET /admin/reports/:id | Test metadata, attendance totals, ranked roster and elapsed time by test ID |
| GET /admin/reports/:id/csv or /xlsx | Download the full test report in the chosen format |
| GET /admin/users | List students |
| POST /admin/users | Create a student with username and password |
| PUT or DELETE /admin/users/:id | Update username, active, avatar and optional administrator-set password, or delete an unassigned account |
| POST /admin/materials | Create a card with title, sentence and notes |
| PUT or DELETE /admin/materials/:id | Replace or delete a card |
| POST /attempts/:id/face | Send a square JPEG data URL in `photo` to verify the authenticated student for one attempt and session. |
| GET /attempts/:id/clock | Poll for server_ms, deadline_ms, start_at, end_at, stage and is_open. Schedule values are Unix seconds. Clock and deadline values are Unix milliseconds. |
| POST /attempts/:id/incidents | Report an event code and its Unix time in seconds, for example `{"event":"microphone_lost","at":1797900117}`. |
| GET or POST /admin/tests | List tests or create using `{"class_name":"English 7A","minutes":30,"title":"Unit 1","materials":[2,1],"students":[3]}` |
| PATCH or DELETE /admin/tests/:id | Set `{"open":true}`, archive with `{"archived":true}`, restore with `{"archived":false}` or delete an unused closed test |
| GET /admin/logs | Started attempts with class_name, student_name, title, UTC started_at and ended_at, stage, timed_out and score |
| GET /admin/monitor | Student, test, stage, answer count, last update, provisional `live_score` and submitted `score` (null when unavailable) |
| GET /admin/monitor/:id | Event log and final result for an attempt |

**Student review.** On both backends, attempt responses include a `details` array only at the `submitted` stage. Each entry contains the original `prompt`, saved `transcript` and word-match `score` from 0 to 100. Automatic submissions include unanswered prompts with empty transcripts and zero scores. The same saved details are available on a repeat result request or permitted re-entry. No schema change is needed.

In the Windows Test room, select **Show details** after submission, then **Previous** or **Next**. The local pronunciation analysis uses clips from the current session. Leaving the test discards the clips and acoustic feedback.

The server stores transcripts, timestamps and results in MySQL. No microphone audio is uploaded. Protect database backups and limit access to the teacher accounts. The server compares normalized transcript words to each script by edit distance, rounds each score to 0–100 and averages the sentence scores. This is a reading accuracy exercise. It does not measure phoneme quality or authenticate that a transcript came from live speech. The Windows client offers local English pronunciation feedback in the submitted test review. This does not change the stored grade.

## Tests

Set DB_NAME to a **new empty database ending in _test** and use a database account with access to it. Run `npm test`. The test leaves its sample rows in that database for inspection. It checks Unicode storage, repeated initialization, saved JSON results, authorization, immutable test content, saved answers, event ordering, closure, disabled students and concurrent submission retries.

The Windows source tree also includes `../tests/room.cpp` for a disposable one-line test using the supplied WAV. Build as an x64 console program with lesson.cpp, basic.cpp, speech.cpp, WinHTTP and the same speech SDK as the app. Follow the comments in that file. It submits a real score.
