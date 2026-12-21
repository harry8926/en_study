'use strict';
const router = require('express').Router();
const { route } = require('../http');
const { transaction, query } = require('../db');
const { ensure, id, text } = require('../validation');

const { processAttempt, submit } = require('../services/attempts');

router.get(
  '/materials',
  route(() => query('SELECT * FROM materials ORDER BY id DESC'))
);
router.get(
  '/tests',
  route((req) =>
    query(
      'SELECT a.id,t.id AS test_id,t.title,s.class_name,s.minutes,a.stage,JSON_LENGTH(t.prompts) AS total FROM attempts a JOIN tests t ON t.id=a.test_id LEFT JOIN test_settings s ON s.test_id=t.id WHERE a.user_id=? AND t.is_open=1 ORDER BY a.id DESC',
      [req.user.id]
    )
  )
);
function attempt(fn) {
  return route((req) =>
    transaction((db) => processAttempt(db, id(req.params.id), req.user.id, fn, req.body))
  );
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

module.exports = router;
