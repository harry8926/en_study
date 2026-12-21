'use strict';
const router = require('express').Router();
const { route } = require('../http');
const { query, pool } = require('../db');
const { id } = require('../validation');

const { evaluate } = require('../services/grading');

router.get(
  '/logs',
  route(() =>
    query(
      'SELECT a.id,s.class_name,COALESCE(c.student_name,u.username) AS student_name,t.title,a.stage,' +
        'b.recorded AS started_at,e.recorded AS ended_at,c.timed_out,r.score FROM attempts a ' +
        "JOIN events b ON b.attempt_id=a.id AND b.stage='started' " +
        "LEFT JOIN events e ON e.attempt_id=a.id AND e.stage='ended' " +
        'JOIN users u ON u.id=a.user_id JOIN tests t ON t.id=a.test_id ' +
        'LEFT JOIN test_settings s ON s.test_id=t.id LEFT JOIN attempt_clocks c ON c.attempt_id=a.id ' +
        'LEFT JOIN results r ON r.attempt_id=a.id ORDER BY b.recorded DESC,a.id DESC'
    )
  )
);
// Prompts are frozen on assignment and answers are append-only. A new
// answer count invalidates the previous average without changing final results.
const liveScores = new Map();
router.get(
  '/monitor',
  route(async () => {
    const rows = await query(
      'SELECT a.id,a.test_id,t.title,s.class_name,u.username,a.stage,a.updated,JSON_LENGTH(a.answers) AS answered,' +
        'JSON_LENGTH(t.prompts) AS total,r.score FROM attempts a JOIN tests t ON t.id=a.test_id ' +
        'LEFT JOIN test_settings s ON s.test_id=t.id JOIN users u ON u.id=a.user_id LEFT JOIN results r ON r.attempt_id=a.id WHERE NOT EXISTS (SELECT 1 FROM test_archives h WHERE h.test_id=t.id) ORDER BY u.username,t.id DESC'
    );
    const pending = [];
    for (const row of rows) {
      row.live_score = null;
      if (row.score !== null || !row.answered) {
        liveScores.delete(row.id);
        continue;
      }
      const cached = liveScores.get(row.id);
      if (cached && cached.count === row.answered) row.live_score = cached.score;
      else pending.push(row);
    }
    if (pending.length) {
      const [data] = await pool.query(
        'SELECT a.id,a.answers,t.prompts FROM attempts a JOIN tests t ON t.id=a.test_id WHERE a.id IN (?)',
        [pending.map((row) => row.id)]
      );
      const byId = new Map(data.map((item) => [item.id, item]));
      for (const row of pending) {
        const item = byId.get(row.id);
        if (!item) continue;
        // Use the same snapshot length as the progress column if another answer arrived.
        row.live_score = evaluate(item.prompts, item.answers.slice(0, row.answered)).score;
        liveScores.set(row.id, { count: row.answered, score: row.live_score });
      }
    }
    return rows;
  })
);
router.get(
  '/monitor/:id',
  route(async (req) => {
    const aid = id(req.params.id);
    const events = await query('SELECT stage,recorded FROM events WHERE attempt_id=? ORDER BY id', [aid]);
    const [result] = await query('SELECT * FROM results WHERE attempt_id=?', [aid]);
    return { events, result: result || null };
  })
);

module.exports = router;
