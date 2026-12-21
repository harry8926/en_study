# English Practice classroom server

Runs on Node.js **12.22.12**, npm **6.14.16** and **MySQL 5.7**. Verified with MySQL 5.7.42. Uses Express 4 and MySQL2 with a version 1 lockfile. The teacher dashboard runs in a browser. English Practice for Windows 1.3 or later acts as the student client. Only the server connects to MySQL.

Node 12 is [end-of-life](https://nodejs.org/en/about/previous-releases). Keep this legacy deployment on a controlled network. The default listener is loopback. For other PCs, put a maintained HTTPS reverse proxy in front of it with a certificate trusted by the clients. Forward the site root and /api to the same loopback listener. Do not expose MySQL to students.

The schema uses native JSON columns for prompts, answers and score details. Use a MySQL 5.7 release with native JSON support. Initialization checks the database version before creating tables. The server uses UTC sessions and utf8mb4_unicode_ci for new tables.

## Source layout

Run commands from `english/server`. The current layout keeps the entry points, HTTP routes and database schema compatible with the previous release. Moving the source files requires no database migration. When replacing an older installation, extract the package to a clean directory and retain your database environment settings.

| Location | Responsibility |
|---|---|
| [server.js](server.js) | Starts the HTTP listener and checks for expired tests |
| [init.js](init.js) | Runs database initialization for `npm run init` |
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

Stop the server and back up the database. Extract the updated offline server ZIP or install the locked dependencies with `npm ci --ignore-scripts` from source. With the existing database environment variables, run `npm run init` and then `npm start`. This adds missing tables while preserving assignments and results. Check the administrator selection below before upgrading.

## First run

1. Install Node 12.22.12 and MySQL 5.7 on the teacher computer. In a MySQL administrative session, provision an empty database and a dedicated account. Replace the placeholder password with a unique secret.

```sql
CREATE DATABASE english_practice CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;
CREATE USER 'english'@'localhost' IDENTIFIED BY 'REPLACE_WITH_DATABASE_PASSWORD';
GRANT SELECT, INSERT, UPDATE, DELETE, CREATE, REFERENCES ON english_practice.* TO 'english'@'localhost';
```

2. Open a terminal in the server directory. If installing from Git, run `npm ci --ignore-scripts`. The offline server ZIP includes the dependencies, so you can skip that command after extracting it.
3. Set environment variables before initializing. In Windows PowerShell, the following commands prompt for passwords without echoing them.

```powershell
$env:DB_HOST = '127.0.0.1'
$env:DB_NAME = 'english_practice'
$env:DB_USER = 'english'
$env:DB_PASSWORD = (Get-Credential -UserName english -Message 'MySQL password').GetNetworkCredential().Password
$env:ADMIN_USER = 'teacher'
$env:ADMIN_PASSWORD = (Get-Credential -UserName teacher -Message 'Create a teacher password of 10 to 128 characters').GetNetworkCredential().Password
npm run init
Remove-Item Env:ADMIN_PASSWORD
npm start
```

On Linux or macOS with Bash, use the same environment names.

```bash
export DB_HOST=127.0.0.1 DB_NAME=english_practice DB_USER=english ADMIN_USER=teacher
read -rsp 'MySQL password ' DB_PASSWORD && echo
read -rsp 'New teacher password ' ADMIN_PASSWORD && echo
export DB_PASSWORD ADMIN_PASSWORD
npm run init
unset ADMIN_PASSWORD
npm start
```

Initialization creates the schema and the first administrator. Repeating it preserves existing accounts. Subsequent starts need only the database variables and `npm start`. Optional settings include DB_PORT (3306), DB_SOCKET (Unix socket), HOST (127.0.0.1) and PORT (18764). The program reads process environment variables directly. Never commit credentials.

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
5. After submissions, choose **Tests → Close test → Archive**. Active timed attempts must finish or expire before archiving. An unfinished untimed attempt remains incomplete. Archived tests leave the live list. Their scores and event history stay in MySQL. Use **Archive → Report** to review results or **Restore** to return a test to the closed list. Reopening retains earlier submissions. Create a new test for a retake.

## Organize a test

1. Visit [the teacher dashboard](http://127.0.0.1:18764/). Sign in with the teacher account.
2. In **Students**, create a username and password. Edit to rename, reset the password or disable access. Edits revoke existing sessions. Delete is available for accounts without assignments.
3. In **Materials**, add a short English sentence, title and optional study note per card. Students can browse all cards and hear them with Piper. Use sentences that can be read in 15 seconds. Editing or deleting a card leaves assigned tests unchanged.
4. In **Tests**, enter the class name, test name and a time limit in whole minutes (1–1440, or 0 for unlimited). Check cards in reading order and select students. Create the closed test, then click **Open test**. Closing blocks student access. Timers keep running and the server still submits expired attempts. Delete is available for unused closed tests. Create a new assignment for a retake.
5. In **Live tests**, filter by test or stage and search by username. The table refreshes every two seconds. Each row shows the last recorded stage, progress, score and last activity. Open **Details** for the full event history and per-sentence results. The stage shows the latest recorded activity.

**Live** scores average saved answers only. A dash means no answers have been saved. A score of zero counts toward the average. After submission, **Final** shows the result saved in MySQL. The summary averages only submitted results matching the current filters.

6. In **Test logs**, search by class, student username or test name. The log updates every two seconds and includes started tests, even after closure. Start and end are shown in local time. Each new attempt records the username at start. The end time is the manual end or the deadline, whichever comes first.
7. On Windows, choose **Settings → Test server**, save the server origin, and open **Test room**. Use `http://127.0.0.1:18764` only on the same PC. For a different computer use a URL such as `https://english.school.example` with no path. Sign in with a student account, select an open test, enter, then start. Click **Record answer**, wait for Listening, speak, and click **Submit recording** or wait 15 seconds. The client transcribes locally and saves the text before moving on. After the last answer click **End, evaluate and submit**. A student can leave and re-enter to resume from the last saved answer.
8. Click **Sign out** on the test list when using a shared computer.

### Timed tests

Each student’s timer starts at **Start test**. Leaving or reconnecting keeps the same deadline. At zero, the Windows client stops recording and requests submission. The server independently checks deadlines every second and on attempt requests. It submits even if the student disconnects and catches up on restart. Only transcripts saved before the deadline count. Missing answers score zero, including any recording still being transcribed. The progress column keeps the actual saved count.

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
| PUT or DELETE /admin/users/:id | Update username, active and optional password, or delete an unassigned account |
| POST /admin/materials | Create a card with title, sentence and notes |
| PUT or DELETE /admin/materials/:id | Replace or delete a card |
| GET or POST /admin/tests | List tests or create using `{"class_name":"English 7A","minutes":30,"title":"Unit 1","materials":[2,1],"students":[3]}` |
| PATCH or DELETE /admin/tests/:id | Set `{"open":true}`, archive with `{"archived":true}`, restore with `{"archived":false}` or delete an unused closed test |
| GET /admin/logs | Started attempts with class_name, student_name, title, UTC started_at and ended_at, stage, timed_out and score |
| GET /admin/monitor | Student, test, stage, answer count, last update, provisional `live_score` and submitted `score` (null when unavailable) |
| GET /admin/monitor/:id | Event log and final result for an attempt |

The server stores transcripts, timestamps and results in MySQL. No microphone audio is uploaded. Protect database backups and limit access to the teacher accounts. The server compares normalized transcript words to each script by edit distance, rounds each score to 0–100 and averages the sentence scores. This is a reading accuracy exercise. It does not measure phoneme quality or authenticate that a transcript came from live speech. Local Study still offers phoneme-level scoring.

## Tests

Set DB_NAME to a **new empty database ending in _test** and use a database account with access to it. Run `npm test`. The test leaves its sample rows in that database for inspection. It checks Unicode storage, repeated initialization, saved JSON results, authorization, immutable test content, saved answers, event ordering, closure, disabled students and concurrent submission retries.

The Windows source tree also includes `../tests/room.cpp` for a disposable one-line test using the supplied WAV. Build as an x64 console program with lesson.cpp, basic.cpp, speech.cpp, WinHTTP and the same speech SDK as the app. Follow the comments in that file. It submits a real score.
