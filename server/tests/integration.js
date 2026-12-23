'use strict';
const assert = require('assert').strict;
const http = require('http');
const { randomBytes } = require('crypto');
const { pool } = require('../backend/db');
const { init } = require('../backend/db/initialize');
const app = require('../server');
const password = randomBytes(16).toString('hex');
let listener, nativeProcess;
const native = process.env.NATIVE_TEST_EXE;
function port() {
  return native ? Number(process.env.PORT || 19876) : listener.address().port;
}
async function startTestServer() {
  if (!native) {
    await new Promise((resolve) => {
      listener = app.listen(0, '127.0.0.1', resolve);
    });
    return;
  }
  nativeProcess = require('child_process').spawn(require('path').resolve(native), [], {
    cwd: __dirname + '/../msvc', stdio: 'inherit',
    env: { ...process.env, HOST: '127.0.0.1', PORT: String(port()) },
  });
  let failure;
  nativeProcess.on('error', (err) => { failure = err; });
  for (let i = 0; i < 50; i++) {
    await new Promise((resolve) => setTimeout(resolve, 100));
    if (failure) throw failure;
    if (nativeProcess.exitCode !== null) throw Error('Native server failed to start.');
    try {
      await call(null, 'GET', '/tests', null, 401);
      return;
    } catch (e) {
      if (e.code !== 'ECONNREFUSED') throw e;
    }
  }
  throw Error('Native server startup timed out.');
}
function call(token, method, path, body, expected = 200) {
  return new Promise((resolve, reject) => {
    const headers = { 'Content-Type': 'application/json' };
    if (token) headers.Authorization = 'Bearer ' + token;
    const req = http.request(
      { hostname: '127.0.0.1', port: port(), path: '/api' + path, method, headers },
      (res) => {
        const chunks = [];
        res.on('data', (chunk) => chunks.push(chunk));
        res.on('end', () => {
          const data = Buffer.concat(chunks);
          if (res.statusCode !== expected) return reject(new Error(path + ' ' + res.statusCode + ' ' + data));
          if (res.headers['content-disposition']) return resolve(data);
          resolve(JSON.parse(data));
        });
      }
    );
    req.on('error', reject);
    req.end(body ? JSON.stringify(body) : undefined);
  });
}
async function checkDashboard() {
  const origin = 'http://127.0.0.1:' + port();
  const paths = ['/', '/app.js', '/style.css', '/icon.png'];
  for (const name of require('fs').readdirSync(__dirname + '/../frontend/js')) paths.push('/js/' + name);
  for (const path of paths.concat('/backend/db/schema.sql', '/server.js', '/server.conf', '/server.conf.example', '/logs/server.log')) {
    const status = await new Promise((resolve, reject) => {
      http
        .get(origin + path, (res) => {
          res.resume();
          resolve(res.statusCode);
        })
        .on('error', reject);
    });
    assert.equal(status, paths.includes(path) ? 200 : 404, path);
  }
}
async function test() {
  assert(/_test$/.test(process.env.DB_NAME || ''), 'Use a dedicated empty DB_NAME ending in _test.');
  const [tables] = await pool.query('SHOW TABLES');
  assert.equal(tables.length, 0, 'Use a new empty test database.');
  const version = await init('teacher', password);
  await startTestServer();
  await checkDashboard();
  const login = async (username) => (await call(null, 'POST', '/login', { username, password })).token;
  await call(null, 'GET', '/tests', null, 401);
  await call(null, 'POST', '/login', { username: 'teacher', password: 'incorrect-password' }, 401);
  const admin = await login('teacher');
  const manage = (method, path, b, status) => call(admin, method, '/admin' + path, b, status);
  const student = await manage('POST', '/users', { username: 'student', password });
  await manage('POST', '/users', { username: 'other', password });
  const token = await login('student');
  await call(token, 'GET', '/admin/users', null, 403);
  const data = {
    title: 'Bicycle',
    sentence: 'Look at that bright red bicycle!',
    notes: 'Read clearly. 🚲 발음',
  };
  const m = await manage('POST', '/materials', data);
  assert.equal((await call(token, 'GET', '/materials'))[0].notes, data.notes);
  const t = await manage('POST', '/tests', { title: 'Reading', students: [student.id], materials: [m.id] });
  await manage('PUT', '/materials/' + m.id, Object.assign({}, data, { sentence: 'New version' }));
  await manage('DELETE', '/materials/' + m.id);
  assert.deepEqual(await call(token, 'GET', '/tests'), []);
  await manage('PATCH', '/tests/' + t.id, { open: true });
  const [test] = await call(token, 'GET', '/tests');
  const path = '/attempts/' + test.id;
  const post = (part, b = {}, status) => call(token, 'POST', path + '/' + part, b, status);
  await call(await login('other'), 'POST', path + '/enter', {}, 404);
  assert.deepEqual((await post('enter')).prompts, [data.sentence]);
  await post('status', { stage: 'started' }, 409);
  await post('status', { stage: 'received' });
  await post('status', { stage: 'started' });
  await post('status', { stage: 'ended' }, 409);
  const monitor = async () => (await manage('GET', '/monitor')).find((row) => row.id === test.id);
  assert.equal((await monitor()).live_score, null);
  const answer = { index: 0, transcript: 'Look at that bride red bicycle!' };
  await call(token, 'PUT', path + '/answers', answer);
  await call(token, 'PUT', path + '/answers', answer);
  const resumed = await post('enter');
  assert.equal(resumed.answered, 1);
  assert.equal(resumed.details, undefined);
  const partial = await monitor();
  assert.equal(partial.live_score, 83);
  assert.equal(partial.score, null);
  assert(!('answers' in partial));
  assert.equal((await monitor()).live_score, 83);
  await post('status', { stage: 'ended' });
  await post('status', { stage: 'evaluating' });
  const results = await Promise.all([post('result', { score: 100 }), post('result')]);
  assert(results.every((r) => r.score === 83));
  assert.equal(await init('teacher', randomBytes(16).toString('hex')), version);
  await login('teacher');
  const history = await manage('GET', '/monitor/' + test.id);
  assert.equal(history.result.score, 83);
  for (const result of results) assert.deepEqual(result.details, history.result.details);
  assert.deepEqual((await post('enter')).details, history.result.details);
  assert.deepEqual(history.result.details, [
    { prompt: data.sentence, transcript: answer.transcript, score: 83 },
  ]);
  assert.equal((await manage('GET', '/tests'))[0].prompts[0], data.sentence);
  assert.deepEqual(
    history.events.map((e) => e.stage),
    ['entered', 'received', 'started', 'ended', 'evaluating', 'submitted']
  );
  const final = await monitor();
  assert.equal(final.stage, 'submitted');
  assert.equal(final.live_score, null);
  assert.equal(final.score, 83);
  await manage('PATCH', '/tests/' + t.id, { open: false });
  await post('enter', {}, 409);
  await manage('DELETE', '/tests/' + t.id, null, 409);
  await call(token, 'GET', '/admin/logs', null, 403);
  const [old] = await manage('GET', '/logs');
  assert.equal(old.started_at, history.events[2].recorded);
  assert.equal(old.ended_at, history.events[3].recorded);
  const first = await manage('POST', '/materials', data);
  const second = await manage('POST', '/materials', data);
  const plan = {
    title: 'Timed',
    class_name: 'Class A',
    minutes: 1,
    students: [student.id],
    materials: [first.id, second.id],
  };
  await manage('POST', '/tests', { ...plan, minutes: -1 }, 400);
  for (const disconnected of [false, true]) {
    const timed = await manage('POST', '/tests', plan);
    await manage('PATCH', '/tests/' + timed.id, { open: true });
    const [item] = await call(token, 'GET', '/tests');
    const base = '/attempts/' + item.id;
    const send = (part, b = {}) => call(token, 'POST', base + '/' + part, b);
    await send('enter');
    await send('status', { stage: 'received' });
    const start = await send('status', { stage: 'started' });
    assert(Math.abs(start.started_at * 1000 - start.server_ms) < 3000);
    assert(start.remaining_ms > 0 && start.remaining_ms <= 60000);
    assert((await send('enter')).remaining_ms <= start.remaining_ms);
    const [active] = await manage('GET', '/logs');
    assert.equal(active.ended_at, null);
    assert.equal(active.class_name, 'Class A');
    assert.equal(active.student_name, 'student');
    if (!disconnected) await call(token, 'PUT', base + '/answers', { index: 0, transcript: data.sentence });
    await pool.execute('UPDATE attempt_clocks SET deadline=UTC_TIMESTAMP(3) WHERE attempt_id=?', [item.id]);
    if (disconnected && native) {
      for (let i = 0; i < 50; i++) {
        const [rows] = await pool.execute('SELECT score FROM results WHERE attempt_id=?', [item.id]);
        if (rows.length) break;
        await new Promise((resolve) => setTimeout(resolve, 100));
      }
    } else if (disconnected) await app.locals.expireDue();
    else {
      const late = await call(token, 'PUT', base + '/answers', { index: 1, transcript: data.sentence });
      assert.equal(late.answered, 1);
      assert.equal(late.stage, 'submitted');
      assert.equal(late.details[1].transcript, '');
      assert.equal(late.details[1].score, 0);
    }
    const [log] = await manage('GET', '/logs');
    assert(log.timed_out && log.ended_at >= log.started_at);
    assert.equal(log.score, disconnected ? 0 : 50);
    assert.equal((await send('result')).score, log.score);
    const events = (await manage('GET', '/monitor/' + item.id)).events;
    assert.deepEqual(
      events.map((e) => e.stage),
      history.events.map((e) => e.stage)
    );
  }
  console.log('Test logs, timers, late answers and disconnected submission passed.');
  const [owner] = await manage('GET', '/staff');
  assert.equal(owner.privilege, 'admin');
  const staffData = { username: 'reader', password, active: true, privilege: 'viewer' };
  const reader = await manage('POST', '/staff', staffData);
  const viewer = await login('reader');
  await manage('PUT', '/staff/' + owner.id, { ...staffData, username: owner.username }, 409);
  await manage('POST', '/staff', { ...staffData, username: 'instructor', privilege: 'teacher' });
  const instructor = await login('instructor');
  await call(instructor, 'GET', '/admin/staff', null, 403);
  await call(instructor, 'POST', '/admin/staff', staffData, 403);
  await call(viewer, 'GET', '/admin/users', null, 403);
  await call(viewer, 'POST', '/admin/tests', plan, 403);
  const people = await manage('GET', '/users');
  for (const name of ['lee', 'jo'])
    people.push({ username: name, ...(await manage('POST', '/users', { username: name, password })) });
  const group = await call(instructor, 'POST', '/admin/tests', {
    ...plan,
    class_name: '=1+1',
    title: 'A & B',
    minutes: 0,
    students: people.map((u) => u.id),
    materials: [first.id],
  });
  const testRoute = '/tests/' + group.id,
    report = '/reports/' + group.id;
  await manage('PATCH', testRoute, { open: true });
  await manage('PATCH', testRoute, { archived: true }, 409);
  await call(token, 'GET', '/admin' + report, null, 403);
  await call(token, 'GET', '/admin' + report + '/xlsx', null, 403);
  await call(viewer, 'PATCH', '/admin' + testRoute, { open: false }, 403);
  for (const name of ['student', 'lee', 'jo']) {
    const who = await login(name);
    const list = await call(who, 'GET', '/tests');
    const base = '/attempts/' + list.find((x) => x.test_id === group.id).id + '/';
    await call(who, 'POST', base + 'enter', {});
    for (const stage of ['received', 'started']) await call(who, 'POST', base + 'status', { stage });
    await call(who, 'PUT', base + 'answers', { index: 0, transcript: name === 'jo' ? '' : data.sentence });
    for (const stage of ['ended', 'evaluating']) await call(who, 'POST', base + 'status', { stage });
    await call(who, 'POST', base + 'result', {});
  }
  assert.equal((await manage('GET', report)).totals.pending, 1);
  await manage('PATCH', testRoute, { open: false });
  await manage('PATCH', testRoute, { archived: true });
  await manage('PATCH', testRoute, { open: true }, 409);
  await manage('DELETE', testRoute, null, 409);
  assert(!(await manage('GET', '/monitor')).some((r) => r.test_id === group.id));
  await manage('PUT', '/users/' + people.find((p) => p.username === 'other').id, {
    username: 'renamed',
    active: true,
  });
  const archived = await call(viewer, 'GET', '/admin' + report);
  assert.equal(archived.test.state, 'Archived');
  assert.deepEqual(archived.totals, { assigned: 4, attended: 3, pending: 0, absent: 1, submitted: 3 });
  assert.deepEqual(
    archived.students.map((r) => r.rank),
    [1, 1, 3, null]
  );
  assert.equal(archived.students[3].student, 'other');
  assert(/^\d+:\d\d:\d\d$/.test(archived.students[0].duration));
  const csv = await manage('GET', report + '/csv');
  assert(csv.toString().includes("'=1+1"));
  const file = await manage('GET', report + '/xlsx');
  const sheet = require('fflate').unzipSync(file)['xl/worksheets/sheet1.xml'];
  assert(Buffer.from(sheet).toString().includes('A &amp; B'));
  await manage('PATCH', testRoute, { archived: false });
  assert.equal((await manage('GET', report)).test.state, 'Closed');
  await manage('PUT', '/staff/' + reader.id, { ...staffData, active: false });
  await call(viewer, 'GET', '/admin' + report, null, 401);
  console.log('Roles, archive, roster snapshot, attendance, tied ranks and spreadsheet exports passed.');
  const now = Math.floor(Date.now()/1000);
  await manage('POST', '/tests', { ...plan, start_at: now, end_at: now - 1, minutes: 0 }, 400);
  await manage('POST', '/tests', { ...plan, end_at: now + 90 }, 400);
  for (const scheduled of [true, false]) {
    const schedule = scheduled ? { start_at: now + 300 } : { minutes: 0, end_at: now + 600 };
    const test = await manage('POST', '/tests', { ...plan, ...schedule });
    await manage('PATCH', '/tests/' + test.id, { open: true });
    const [item] = await call(token, 'GET', '/tests');
    const base = '/attempts/' + item.id;
    const enter = await call(token, 'POST', base + '/enter', {});
    assert(Math.abs(enter.server_ms - Date.now()) < 10000);
    assert.equal(enter.end_at, scheduled ? now + 360 : now + 600);
    const status = (stage, code) => call(token, 'POST', base + '/status', { stage }, code);
    await status('received');
    if (scheduled) {
      await status('started', 409);
      await pool.execute('UPDATE test_schedule SET start_at=?,end_at=? WHERE test_id=?', [now-10,now+50,test.id]);
    }
    const start = await status('started');
    assert.equal(start.deadline_ms, (scheduled ? now+50 : now+600)*1000);
    const clock = await call(token, 'GET', base + '/clock');
    assert.equal(clock.deadline_ms, start.deadline_ms);
    await call(admin, 'GET', base + '/clock', null, 404);
    await call(token, 'POST', base + '/incidents', {event:'microphone_lost',at:now});
    await call(token, 'POST', base + '/incidents', {event:'unknown',at:now},400);
    await call(token, 'PUT', base + '/answers', {index:0, transcript:data.sentence});
    if (scheduled) {
      await pool.execute('UPDATE test_presence SET last_seen=UTC_TIMESTAMP()-INTERVAL 30 SECOND WHERE attempt_id=?',[item.id]);
      if (!native) await app.locals.expireDue();
      else await new Promise(resolve=>setTimeout(resolve,2200));
      const [[presence]] = await pool.execute('SELECT notified FROM test_presence WHERE attempt_id=?',[item.id]);
      assert.equal(presence.notified,1);
    }
    await manage('PATCH','/tests/'+test.id,{open:false});
    assert.equal((await call(token,'GET',base+'/clock')).is_open,0);
    const result = await call(token,'POST',base+'/result',{});
    assert.equal(result.stage,'submitted');
    assert.equal(result.score,50);
    assert.equal((await call(token,'POST',base+'/result',{})).score,50);
  }
  console.log('Scheduled starts, fixed ends, clock, incidents, lost heartbeat and teacher finish passed.');
  await manage('POST', '/tests', { ...plan, face_required: true }, 400);
  if (process.env.FACE_FIXTURES) {
    const sample = n => require('fs').readFileSync(process.env.FACE_FIXTURES + '/sample' + n, 'utf8').trim();
    const enrolled = await manage('POST', '/users', { username:'faceuser', password, face_photo:sample(0) });
    const guarded = await manage('POST', '/tests', { ...plan, students:[enrolled.id], face_required:true });
    await manage('PATCH','/tests/'+guarded.id,{open:true});
    const who = await login('faceuser');
    const [item] = await call(who,'GET','/tests');
    assert.equal(item.face_required,1);
    const base = '/attempts/'+item.id;
    await call(who,'POST',base+'/enter',{},403);
    await call(who,'POST',base+'/status',{stage:'started'},403);
    await call(who,'POST',base+'/face',{photo:''},400);
    await call(who,'POST',base+'/face',{photo:sample(0)},403);
    await call(who,'POST',base+'/face',{photo:sample(2)},403);
    await call(who,'POST',base+'/face',{photo:sample(3)},400);
    await call(who,'POST',base+'/face',{photo:sample(4)},400);
    await call(who,'POST',base+'/enter',{},403);
    await call(who,'POST',base+'/face',{photo:sample(1)});
    assert.equal((await call(who,'POST',base+'/enter',{})).stage,'entered');
    await call(who,'POST',base+'/enter',{});
    await call(await login('faceuser'),'POST',base+'/enter',{},403);
    await manage('PUT','/users/'+enrolled.id,{username:'faceuser',active:true,face_photo:null});
    await call(who,'POST',base+'/enter',{},401);
    await call(await login('faceuser'),'POST',base+'/face',{photo:sample(1)},409);
    console.log('Face enrollment, rejects, session isolation, re-entry and revocation passed.');
  }
  const languageCards = [];
  for (const [language, sentence, transcript, score] of [
    ['en', 'We are going to the seaside.', 'we are going to the seaside', 100],
    ['ru', 'Ёж идёт домой.', 'еж идет', 67],
    ['zh', '我们去海边。', '我们到海边', 80],
  ]) {
    const card = await manage('POST', '/materials', { title: language, sentence });
    languageCards.push(card.id);
    const sample = await manage('POST', '/tests', {
      title: 'Reading ' + language, materials: [card.id], students: [student.id],
    });
    await manage('PATCH', '/tests/' + sample.id, { open: true });
    const item = (await call(token, 'GET', '/tests')).find(t => t.test_id === sample.id);
    assert.equal(item.language, language);
    assert(!('sample' in item) && !('prompts' in item));
    const base = '/attempts/' + item.id;
    assert.deepEqual((await call(token, 'POST', base + '/enter', {})).prompts, [sentence]);
    for (const stage of ['received', 'started']) await call(token, 'POST', base + '/status', { stage });
    await call(token, 'PUT', base + '/answers', { index: 0, transcript });
    assert.equal((await manage('GET', '/monitor')).find(r => r.id === item.id).live_score, score);
    for (const stage of ['ended', 'evaluating']) await call(token, 'POST', base + '/status', { stage });
    const result = await call(token, 'POST', base + '/result', {});
    assert.equal(result.score, score);
    assert.deepEqual(result.details, [{prompt: sentence, transcript, score}]);
  }
  await manage('POST', '/tests', {title:'Mixed', materials:languageCards, students:[student.id]}, 400);
  console.log('English, Russian and Mandarin entry, live scoring and final review passed.');
  const otherSession = await login('student');
  await call(token, 'PUT', '/profile', { avatar: 'female' });
  assert.equal((await call(token, 'GET', '/profile')).avatar, 'female');
  await call(token, 'PUT', '/profile', { avatar: 'data:image/svg+xml,bad' }, 400);
  const replacement = randomBytes(16).toString('hex');
  await call(token, 'PUT', '/password', { currentPassword: replacement, newPassword: password }, 403);
  await call(token, 'PUT', '/password', { currentPassword: password, newPassword: replacement });
  await call(otherSession, 'GET', '/profile', null, 401);
  await call(token, 'GET', '/profile');
  await call(null, 'POST', '/login', { username: 'student', password }, 401);
  const changed = await call(null, 'POST', '/login', { username: 'student', password: replacement });
  const reset = { username: 'student', active: true, password, avatar: 'male' };
  await call(await login('instructor'), 'PUT', '/admin/users/' + student.id, reset, 403);
  await manage('PUT', '/users/' + student.id, reset);
  await call(changed.token, 'GET', '/profile', null, 401);
  assert.equal((await call(await login('student'), 'GET', '/profile')).avatar, 'male');
  console.log('Profile, password change, admin reset and session revocation passed.');
  await manage('PUT', '/users/' + student.id, { username: 'student', active: false });
  await call(token, 'GET', '/tests', null, 401);
  console.log(
    process.version,
    'MySQL',
    version,
    'Unicode, reinitialization, JSON results, REST flow, authorization, snapshot, resume, grading and duplicate submissions passed.'
  );
}
test()
  .catch((e) => {
    console.error(e);
    process.exitCode = 1;
  })
  .finally(async () => {
    if (listener) listener.close();
    if (nativeProcess) nativeProcess.kill();
    await pool.end();
  });
