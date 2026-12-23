'use strict';
const { transaction, query } = require('../db');
const { ensure } = require('../validation');
const { log } = require('../logger');
const { evaluate } = require('./grading');

const stages = ['assigned', 'entered', 'received', 'started', 'ended', 'evaluating', 'submitted'];

// Lock a single assigned attempt and its test while checking transitions and saving.
async function processAttempt(aid, uid, fn, body) {
  const { result, expired } = await transaction((db) => lockedAttempt(db, aid, uid, fn, body));
  if (expired) log('info', 'Deadline submitted attempt ' + aid);
  return result;
}

async function lockedAttempt(db, aid, uid, fn, body) {
  const [rows] = await db.execute(
    'SELECT a.*,t.title,t.prompts,t.is_open,r.score,r.details,s.minutes,w.start_at,w.end_at,c.deadline,c.timed_out FROM attempts a ' +
      'JOIN tests t ON t.id=a.test_id LEFT JOIN results r ON r.attempt_id=a.id ' +
      ' LEFT JOIN test_schedule w ON w.test_id=t.id LEFT JOIN test_settings s ON s.test_id=t.id LEFT JOIN attempt_clocks c ON c.attempt_id=a.id ' +
      'WHERE a.id=? AND a.user_id=? FOR UPDATE',
    [aid, uid]
  );
  const a = rows[0];
  ensure(a, 'No such assignment.', 404);
  // Read the clock after acquiring the lock, including any wait for another save.
  async function remaining() {
    const [[clock]] = await db.execute(
      'SELECT TIMESTAMPDIFF(MICROSECOND,UTC_TIMESTAMP(3),deadline) AS us FROM attempt_clocks WHERE attempt_id=?',
      [aid]
    );
    return clock && clock.us !== null ? Math.max(0, Math.ceil(clock.us / 1000)) : null;
  }
  const [[now]] = await db.query('SELECT UNIX_TIMESTAMP() AS seconds');
  const expired = a.stage !== 'submitted' && a.deadline && (await remaining()) === 0;
  async function advance(stage) {
    if (stage === a.stage) return;
    ensure(
      stages.indexOf(stage) === stages.indexOf(a.stage) + 1,
      'Invalid transition. Re-enter the room.',
      409
    );
    if (stage === 'started') ensure(!a.start_at || now.seconds >= a.start_at, 'Test has not started yet.', 409);
    if (stage === 'ended' && !expired)
      ensure(a.answers.length === a.prompts.length, 'Complete all answers first.', 409);
    await db.execute('UPDATE attempts SET stage=? WHERE id=?', [stage, aid]);
    const at = expired && stage === 'ended' ? a.deadline : null;
    await db.execute(
      'INSERT INTO events(attempt_id,stage,recorded) VALUES(?,?,COALESCE(?,UTC_TIMESTAMP(3)))',
      [aid, stage, at]
    );
    if (stage === 'started') {
      await db.execute(
        'INSERT INTO attempt_clocks(attempt_id,student_name,deadline) ' +
          'SELECT e.attempt_id,u.username,COALESCE(FROM_UNIXTIME(?),DATE_ADD(e.recorded,INTERVAL ? MINUTE)) FROM events e ' +
          "JOIN users u ON u.id=? WHERE e.attempt_id=? AND e.stage='started'",
        [a.end_at, a.minutes || null, uid, aid]
      );
    }
    a.stage = stage;
  }
  if (expired) {
    if (a.stage === 'started') {
      await advance('ended');
      await db.execute('UPDATE attempt_clocks SET timed_out=1 WHERE attempt_id=?', [aid]);
      a.timed_out = 1;
    }
    if (a.stage === 'ended') await advance('evaluating');
    await submit(a, body, db, advance);
  } else if (fn) {
    ensure(
      (fn === submit && a.stage === 'submitted') || (a.is_open && (!a.end_at || now.seconds < a.end_at)) || (a.stage === 'submitted' && a.timed_out),
      'Test closed. Ask the teacher to reopen it.',
      409
    );
    if (!(a.stage === 'submitted' && a.timed_out)) await fn(a, body, db, advance);
  }
  const [[clock]] = await db.execute("SELECT (SELECT FLOOR(UNIX_TIMESTAMP(e.recorded)) FROM events e WHERE e.attempt_id=a.id AND e.stage='started') AS started_at,w.start_at,w.end_at,CAST(UNIX_TIMESTAMP(CURRENT_TIMESTAMP(3))*1000 AS SIGNED) AS server_ms,CAST(UNIX_TIMESTAMP(c.deadline)*1000 AS SIGNED) AS deadline_ms FROM attempts a JOIN tests t ON t.id=a.test_id LEFT JOIN test_schedule w ON w.test_id=t.id LEFT JOIN attempt_clocks c ON c.attempt_id=a.id WHERE a.id=?", [aid]);
  clock.started_at = clock.started_at === null ? null : Number(clock.started_at);
  const result = {
    ...clock,
    id: aid,
    title: a.title,
    prompts: a.prompts,
    stage: a.stage,
    answered: a.answers.length,
    score: a.score,
    minutes: a.minutes || 0,
    remaining_ms: a.stage === 'started' ? await remaining() : null,
    timed_out: !!a.timed_out,
  };
  if (a.stage === 'submitted') result.details = a.details;
  return { result, expired };
}

async function submit(a, b, db, advance) {
  if (a.stage === 'submitted') return;
  ensure(a.stage === 'evaluating', 'Finish the test first.', 409);
  const { details, score } = evaluate(
    a.prompts,
    a.prompts.map((_, i) => a.answers[i] || '')
  );
  a.score = score;
  a.details = details;
  await db.execute('INSERT INTO results(attempt_id,score,details) VALUES(?,?,?)', [
    a.id,
    a.score,
    JSON.stringify(details),
  ]);
  await advance('submitted');
}

// A disconnected client cannot keep an attempt open. Recheck under the same lock as client requests.
async function expireDue() {
  await query('UPDATE tests t JOIN test_schedule w ON w.test_id=t.id SET t.is_open=0 WHERE t.is_open=1 AND w.end_at<=UNIX_TIMESTAMP()');
  const stale = await query("SELECT p.attempt_id,u.username FROM test_presence p JOIN attempts a ON a.id=p.attempt_id JOIN users u ON a.user_id=u.id JOIN tests t ON t.id=a.test_id WHERE t.is_open=1 AND a.stage IN ('started','received') AND p.notified=0 AND p.last_seen<UTC_TIMESTAMP(3)-INTERVAL 12 SECOND");
  for (const row of stale) {
    const changed = await query('UPDATE test_presence SET notified=1 WHERE notified=0 AND last_seen<UTC_TIMESTAMP(3)-INTERVAL 12 SECOND AND attempt_id=?', [row.attempt_id]);
    if (changed.affectedRows) log('error', 'Heartbeat lost for attempt ' + row.attempt_id, row.username);
  }
  const due = await query(
    'SELECT a.id,a.user_id FROM attempt_clocks c JOIN attempts a ON a.id=c.attempt_id ' +
      "WHERE c.deadline<=UTC_TIMESTAMP(3) AND a.stage<>'submitted' ORDER BY c.deadline LIMIT 100"
  );
  for (const a of due) await processAttempt(a.id, a.user_id);
}

module.exports = { processAttempt, expireDue, submit };
