'use strict';
const assert = require('assert').strict;
const http = require('http');
const { randomBytes } = require('crypto');
const { pool } = require('../backend/db');
const { init } = require('../backend/db/initialize');
const app = require('../server');
const password = randomBytes(16).toString('hex');
let listener;
function call(token, method, path, body, expected = 200) {
  return new Promise((resolve, reject) => {
    const headers = { 'Content-Type': 'application/json' };
    if (token) headers.Authorization = 'Bearer ' + token;
    const req = http.request(
      { hostname: '127.0.0.1', port: listener.address().port, path: '/api' + path, method, headers },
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
  const origin = 'http://127.0.0.1:' + listener.address().port;
  const paths = ['/', '/app.js', '/style.css', '/icon.png'];
  for (const name of require('fs').readdirSync(__dirname + '/../frontend/js')) paths.push('/js/' + name);
  for (const path of paths.concat('/backend/db/schema.sql', '/server.js')) {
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
  await new Promise((resolve) => {
    listener = app.listen(0, '127.0.0.1', resolve);
  });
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
  assert.equal((await post('enter')).answered, 1);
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
    assert(start.remaining_ms > 0 && start.remaining_ms <= 60000);
    assert((await send('enter')).remaining_ms <= start.remaining_ms);
    const [active] = await manage('GET', '/logs');
    assert.equal(active.ended_at, null);
    assert.equal(active.class_name, 'Class A');
    assert.equal(active.student_name, 'student');
    if (!disconnected) await call(token, 'PUT', base + '/answers', { index: 0, transcript: data.sentence });
    await pool.execute('UPDATE attempt_clocks SET deadline=UTC_TIMESTAMP(3) WHERE attempt_id=?', [item.id]);
    if (disconnected) await app.locals.expireDue();
    else {
      const late = await call(token, 'PUT', base + '/answers', { index: 1, transcript: data.sentence });
      assert.equal(late.answered, 1);
      assert.equal(late.stage, 'submitted');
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
    await pool.end();
  });
