'use strict';
const { spawn } = require('child_process');
const path = require('path');
const { ensure } = require('../validation');
const { query } = require('../db');
const folder = path.resolve(__dirname, '../../face');
let active = 0;
async function match(reference, probe = '') {
  for (const value of [reference, probe || reference])
    ensure(typeof value === 'string' && value.length <= 60000 &&
      /^data:image\/jpeg;base64,\/9j\/[A-Za-z0-9+/]+={0,2}$/.test(value), 'Expected a JPEG portrait.');
  ensure(active < 3, 'Face matching is busy. Retry shortly.', 429);
  active++;
  let code;
  try {
    code = await new Promise(resolve => {
      const file = process.platform === 'win32' ? 'face-match.exe' : 'face-match';
      const child = spawn(path.join(folder, file), [], {
        cwd: folder, windowsHide: true, timeout: 20000, stdio: ['pipe', 'ignore', 'ignore']
      });
      const timer = setTimeout(() => child.kill(), 20000);
      child.on('error', () => resolve(3));
      child.once('close', status => { clearTimeout(timer); resolve(status); });
      child.stdin.on('error', () => child.kill());
      child.stdin.end(reference + '\n' + probe + '\n');
    });
  } finally { active--; }
  ensure(code !== 1, 'Face did not match. Retake the photo.', 403);
  ensure(code !== 2, 'Use a clear square portrait with exactly one face.', 400);
  ensure(code === 0, 'Face matching unavailable. Contact the teacher.', 503);
}
async function enroll(db, uid, body) {
  if (body.face_photo === undefined) return;
  if (body.face_photo === null) {
    await db.execute('DELETE FROM face_enrollments WHERE user_id=?', [uid]);
    return;
  }
  await match(body.face_photo);
  await db.execute('INSERT INTO face_enrollments(user_id,photo) VALUES(?,?) ON DUPLICATE KEY UPDATE photo=VALUES(photo)', [uid, body.face_photo]);
}
async function verify(req, aid) {
  const [row] = await query(
    'SELECT e.photo FROM attempts a JOIN tests t ON t.id=a.test_id JOIN face_tests f ON f.test_id=t.id ' +
    'LEFT JOIN face_enrollments e ON e.user_id=a.user_id WHERE a.id=? AND a.user_id=? AND t.is_open=1',
    [aid, req.user.id]);
  ensure(row, 'No such open face test.', 404);
  ensure(row.photo, 'Ask your teacher to enroll a photo.', 409);
  const photo = req.body.photo;
  ensure(typeof photo === 'string' && photo.length > 0, 'Take a camera photo.');
  ensure(photo !== row.photo, 'Take a new camera photo.', 403);
  await match(row.photo, photo);
  await query('INSERT INTO face_passes(attempt_id,token_hash) VALUES(?,?) ON DUPLICATE KEY UPDATE token_hash=VALUES(token_hash)', [aid, req.token]);
}
async function requirePass(aid, req) {
  const [row] = await query('SELECT a.id FROM attempts a JOIN face_tests f ON f.test_id=a.test_id ' +
    'LEFT JOIN face_passes p ON p.attempt_id=a.id AND p.token_hash=? WHERE a.id=? AND a.user_id=? AND p.attempt_id IS NULL',
    [req.token, aid, req.user.id]);
  ensure(!row, 'Face authentication required. Enter the test using the Windows camera dialog.', 403);
}
module.exports = { enroll, verify, requirePass };
