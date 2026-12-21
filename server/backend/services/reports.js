'use strict';
const { query } = require('../db');
const { ensure } = require('../validation');

function duration(ms) {
  const n = Math.floor(Math.max(0, ms) / 1000);
  return [Math.floor(n / 3600), Math.floor(n / 60) % 60, n % 60]
    .map((k) => String(k).padStart(2, '0'))
    .join(':');
}
function summarize(rows) {
  const first = rows[0];
  const test = {
    id: first.test_id,
    title: first.title,
    class_name: first.class_name,
    archived_at: first.archived_at,
    state: first.archived_at ? 'Archived' : first.is_open ? 'Open' : 'Closed',
  };
  const totals = { assigned: rows.length, attended: 0, absent: 0, pending: 0, submitted: 0 };
  let rank = 0,
    last = null;
  const students = rows.map((r) => {
    const attended = !!r.started_at;
    const attendance = attended ? 'Attended' : test.state === 'Open' ? 'Pending' : 'Absent';
    totals[attendance.toLowerCase()]++;
    if (r.score !== null) {
      totals.submitted++;
      if (last !== r.score) rank = totals.submitted;
      last = r.score;
    }
    const until = r.ended_at || test.archived_at || r.now_utc;
    return {
      id: r.id,
      student: r.student_name,
      attendance,
      stage: r.stage,
      timed_out: !!r.timed_out,
      started_at: r.started_at,
      ended_at: r.ended_at,
      duration: attended ? duration(until - r.started_at) : null,
      rank: r.score === null ? null : rank,
      score: r.score,
    };
  });
  return { test, totals, students };
}

async function report(tid) {
  const rows = await query(
    'SELECT t.id AS test_id,t.title,t.is_open,s.class_name,h.archived_at,a.id,a.stage,c.timed_out,r.score,' +
      "COALESCE(c.student_name,JSON_UNQUOTE(JSON_EXTRACT(h.roster,CONCAT('$.',JSON_QUOTE(CAST(a.id AS CHAR))))),u.username) AS student_name," +
      'b.recorded AS started_at,e.recorded AS ended_at,UTC_TIMESTAMP(3) AS now_utc ' +
      'FROM tests t JOIN attempts a ON a.test_id=t.id JOIN users u ON u.id=a.user_id ' +
      'LEFT JOIN test_settings s ON s.test_id=t.id LEFT JOIN test_archives h ON h.test_id=t.id ' +
      'LEFT JOIN attempt_clocks c ON c.attempt_id=a.id LEFT JOIN results r ON r.attempt_id=a.id ' +
      "LEFT JOIN events b ON b.attempt_id=a.id AND b.stage='started' " +
      "LEFT JOIN events e ON e.attempt_id=a.id AND e.stage='ended' " +
      'WHERE t.id=? ORDER BY r.score DESC,student_name,a.id',
    [tid]
  );
  ensure(rows.length, 'Test not found.', 404);
  return summarize(rows);
}

module.exports = { report };
