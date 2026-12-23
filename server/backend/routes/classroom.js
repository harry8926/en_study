'use strict';
const { readingLanguage } = require('../services/grading');
const router = require('express').Router();
const { route } = require('../http');
const { query } = require('../db');
const { ensure, id, text } = require('../validation');

const { processAttempt, submit } = require('../services/attempts');

router.get(
  '/materials',
  route(() => query('SELECT * FROM materials ORDER BY id DESC'))
);
router.get(
  '/tests',
  route(async (req) => {
    const rows = await query(
      'SELECT a.id,t.id AS test_id,t.title,EXISTS(SELECT 1 FROM face_tests WHERE test_id=t.id) AS face_required,s.class_name,s.minutes,w.start_at,w.end_at,a.stage,JSON_UNQUOTE(JSON_EXTRACT(t.prompts,\'$[0]\')) AS sample,JSON_LENGTH(t.prompts) AS total FROM attempts a JOIN tests t ON t.id=a.test_id  LEFT JOIN test_schedule w ON w.test_id=t.id LEFT JOIN test_settings s ON s.test_id=t.id WHERE a.user_id=? AND t.is_open=1 ORDER BY a.id DESC',
      [req.user.id]
    );
    return rows.map(({ sample, ...row }) => ({ ...row, language: readingLanguage(sample) }));
  })
);
const faces = require('../services/faces');
router.post('/attempts/:id/face', route(req => faces.verify(req, id(req.params.id))));
function attempt(fn) {
  return route(async req => {
    const aid = id(req.params.id);
    await faces.requirePass(aid, req);
    return processAttempt(aid, req.user.id, fn, req.body);
  });
}
router.post(
  '/attempts/:id/enter',
  attempt(async (a, b, db, advance) => {
    if (a.stage === 'assigned') await advance('entered');
  })
);
router.post(
  '/attempts/:id/status',
  attempt(async (a, b, db, advance) => {
    ensure(['received', 'started', 'ended', 'evaluating'].includes(b.stage), 'Unsupported stage.');
    await advance(b.stage);
  })
);
router.put(
  '/attempts/:id/answers',
  attempt(async (a, b, db) => {
    ensure(a.stage === 'started', 'Start the test first.', 409);
    const transcript = text(b.transcript, 1500, true);
    ensure(Number.isInteger(b.index) && b.index >= 0 && b.index < a.prompts.length, 'Invalid question.');
    if (b.index < a.answers.length && a.answers[b.index] === transcript) return;
    ensure(b.index === a.answers.length, 'Answer already saved or out of order.', 409);
    a.answers.push(transcript);
    await db.execute('UPDATE attempts SET answers=? WHERE id=?', [JSON.stringify(a.answers), a.id]);
  })
);
router.post('/attempts/:id/result', attempt(submit));

// Polling stays independent of speech recognition and answer uploads.
router.get('/attempts/:id/clock', route(async (req) => {
  const aid = id(req.params.id);
  const [row] = await query('SELECT a.stage,t.is_open,w.start_at,w.end_at,CAST(UNIX_TIMESTAMP(CURRENT_TIMESTAMP(3))*1000 AS SIGNED) AS server_ms,CAST(UNIX_TIMESTAMP(c.deadline)*1000 AS SIGNED) AS deadline_ms FROM attempts a JOIN tests t ON t.id=a.test_id LEFT JOIN test_schedule w ON w.test_id=t.id LEFT JOIN attempt_clocks c ON c.attempt_id=a.id WHERE a.id=? AND a.user_id=?', [aid, req.user.id]);
  ensure(row, 'No such assignment.', 404);
  if (row.is_open && ['started','received'].includes(row.stage))
    await query('INSERT INTO test_presence(attempt_id,last_seen) VALUES(?,UTC_TIMESTAMP(3)) ON DUPLICATE KEY UPDATE last_seen=VALUES(last_seen),notified=0', [aid]);
  return row;
}));
router.post('/attempts/:id/incidents', route(async (req) => {
  const aid = id(req.params.id);
  const [row] = await query('SELECT id FROM attempts WHERE id=? AND user_id=?', [aid, req.user.id]);
  ensure(row, 'No such assignment.', 404);
  const { event, at } = req.body;
  ensure(["connection_lost","connection_restored","microphone_lost","headphones_lost","camera_lost","record_error","save_error","submit_error","request_error","left","client_exit","device_check_error"].includes(event), 'Invalid incident.');
  ensure(Number.isInteger(at) && at > 0 && at <= 2147483647, 'Invalid incident time.');
  if (event === 'left' || event === 'client_exit')
    await query('DELETE FROM test_presence WHERE attempt_id=?', [aid]);
  req.incident = event + ' at=' + at;
}));
module.exports = router;
