'use strict';
const { readingLanguage } = require('../services/grading');
const router = require('express').Router();
const { route } = require('../http');
const { transaction, query } = require('../db');
const { ensure, id, ids, bool, text } = require('../validation');

router.get(
  '/tests',
  route((req) =>
    query(
      'SELECT t.id,t.title,t.is_open,EXISTS(SELECT 1 FROM face_tests WHERE test_id=t.id) AS face_required,s.class_name,s.minutes,w.start_at,w.end_at,h.archived_at,h.archived_by' +
        (req.user.role === 'viewer' ? '' : ',t.prompts') +
        ' FROM tests t LEFT JOIN test_schedule w ON w.test_id=t.id LEFT JOIN test_settings s ON s.test_id=t.id LEFT JOIN test_archives h ON h.test_id=t.id ORDER BY t.id DESC'
    )
  )
);
router.post(
  '/tests',
  route(({ body }) =>
    transaction(async (db) => {
      const materials = ids(body.materials),
        students = ids(body.students);
      const [rows] = await db.query('SELECT id,sentence FROM materials WHERE id IN (?)', [materials]);
      const [people] = await db.query(
        "SELECT id FROM users WHERE role='student' AND active=1 AND id IN (?) FOR UPDATE",
        [students]
      );
      ensure(
        rows.length === materials.length && students.length === people.length,
        'Check materials and active students.'
      );
      const prompts = materials.map((mid) => rows.find((r) => r.id === mid).sentence);
      ensure(new Set(prompts.map(readingLanguage)).size === 1, 'Select one language per test.');
      const minutes = body.minutes === undefined ? 0 : body.minutes;
      ensure(Number.isInteger(minutes) && minutes >= 0 && minutes <= 1440, 'Choose 0 to 1440 minutes.');
      const start = body.start_at === undefined ? null : body.start_at;
      let end = body.end_at === undefined ? null : body.end_at;
      const valid = v => Number.isInteger(v) && v > 0 && v <= 2147483647;
      ensure(start === null || valid(start), 'Invalid start time.');
      ensure(end === null || (!minutes && valid(end)), 'Choose an end time or a duration.');
      if (start && minutes) end = start + minutes * 60;
      ensure(!end || (valid(end) && end > start), 'End must be after start.');
      const className = body.class_name === undefined ? '' : text(body.class_name, 80, true);
      const [test] = await db.execute('INSERT INTO tests(title,prompts) VALUES(?,?)', [
        text(body.title, 80),
        JSON.stringify(prompts),
      ]);
      await db.execute('INSERT INTO test_settings(test_id,class_name,minutes) VALUES(?,?,?)', [
        test.insertId,
        className,
        minutes,
      ]);
      if (body.face_required !== undefined && bool(body.face_required)) {
        const [enrolled] = await db.query('SELECT user_id FROM face_enrollments WHERE user_id IN (?)', [students]);
        ensure(enrolled.length === students.length, 'Enroll a face photo for every selected student first.');
        await db.execute('INSERT INTO face_tests(test_id) VALUES(?)', [test.insertId]);
      }
      await db.execute('INSERT INTO test_schedule(test_id,start_at,end_at) VALUES(?,?,?)', [test.insertId, start, end]);
      await db.query('INSERT INTO attempts(test_id,user_id,answers) VALUES ?', [
        students.map((uid) => [test.insertId, uid, '[]']),
      ]);
      return { id: test.insertId };
    })
  )
);
async function lockTest(db, tid) {
  const [[test]] = await db.execute('SELECT is_open FROM tests WHERE id=? FOR UPDATE', [tid]);
  ensure(test, 'Test not found.', 404);
  const [history] = await db.execute('SELECT test_id FROM test_archives WHERE test_id=? FOR UPDATE', [tid]);
  return { open: !!test.is_open, archived: !!history.length };
}
router.patch(
  '/tests/:id',
  route((req) =>
    transaction(async (db) => {
      const tid = id(req.params.id),
        state = await lockTest(db, tid);
      if (req.body.archived !== undefined) {
        const archived = bool(req.body.archived);
        ensure(req.body.open === undefined && !state.open, 'Close this test first.', 409);
        if (state.archived === archived) return;
        if (!archived) {
          await db.execute('DELETE FROM test_archives WHERE test_id=?', [tid]);
          return;
        }
        const [rows] = await db.execute(
          'SELECT a.id,u.username,a.stage,c.deadline FROM attempts a JOIN users u ON u.id=a.user_id ' +
            'LEFT JOIN attempt_clocks c ON c.attempt_id=a.id WHERE a.test_id=? FOR UPDATE',
          [tid]
        );
        ensure(
          !rows.some((r) => r.deadline && r.stage !== 'submitted'),
          'Wait for timed submissions before archiving.',
          409
        );
        const roster = {};
        for (const r of rows) roster[r.id] = r.username;
        await db.execute('INSERT INTO test_archives(test_id,archived_by,roster) VALUES(?,?,?)', [
          tid,
          req.user.username,
          JSON.stringify(roster),
        ]);
        return;
      }
      ensure(!state.archived, 'Restore the archived test first.', 409);
      const open = bool(req.body.open);
      if (open) {
        const [past] = await db.execute('SELECT test_id FROM test_schedule WHERE test_id=? AND end_at<=UNIX_TIMESTAMP()', [tid]);
        ensure(!past.length, 'The scheduled end has passed.', 409);
      }
      await db.execute('UPDATE tests SET is_open=? WHERE id=?', [open, tid]);
      if (!open) await db.execute("UPDATE attempt_clocks c JOIN attempts a ON a.id=c.attempt_id SET c.deadline=LEAST(COALESCE(c.deadline,UTC_TIMESTAMP(3)),UTC_TIMESTAMP(3)) WHERE a.stage<>'submitted' AND a.test_id=?", [tid]);
    })
  )
);
router.delete(
  '/tests/:id',
  route((req) =>
    transaction(async (db) => {
      const tid = id(req.params.id),
        state = await lockTest(db, tid);
      ensure(!state.open && !state.archived, 'Only unused, closed tests can be deleted.', 409);
      const [started] = await db.execute(
        "SELECT id FROM attempts WHERE test_id=? AND stage<>'assigned' FOR UPDATE",
        [tid]
      );
      ensure(!started.length, 'Tests with activity are retained.', 409);
      await db.execute('DELETE FROM tests WHERE id=?', [tid]);
    })
  )
);

module.exports = router;
