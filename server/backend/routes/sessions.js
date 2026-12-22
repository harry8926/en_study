'use strict';
const router = require('express').Router();
const { route } = require('../http');
const { query, transaction } = require('../db');
const { ensure, username } = require('../validation');
const { hashPassword } = require('../services/passwords');
const { saveAvatar } = require('../services/profiles');

const crypto = require('crypto');
const digest = (value) => crypto.createHash('sha256').update(value).digest('hex');

const limits = new Map();
setInterval(() => {
  for (const [ip, item] of limits) if (item.until < Date.now()) limits.delete(ip);
}, 60000).unref();
function throttle(req) {
  let limit = limits.get(req.ip);
  if (!limit || limit.until < Date.now())
    limits.set(req.ip, (limit = { count: 0, until: Date.now() + 60000 }));
  ensure(++limit.count <= 30, 'Too many requests. Try again in a minute.', 429);
  return limit;
}
router.post(
  '/login',
  route(async (req) => {
    const limit = throttle(req);
    const name = username(req.body.username);
    req.logActor = 'unverified:' + name;
    const [user] = await query(
      'SELECT u.*,p.privilege FROM users u LEFT JOIN staff_access p ON p.user_id=u.id WHERE u.username=?',
      [name]
    );
    const hash = user ? user.password_hash : '0'.repeat(32) + ':' + '0'.repeat(128);
    const actual = await hashPassword(req.body.password, hash.split(':')[0]);
    ensure(
      crypto.timingSafeEqual(Buffer.from(hash), Buffer.from(actual)) && user && user.active,
      'Invalid credentials.',
      401
    );
    req.logActor = user.username;
    limit.count--;
    const token = crypto.randomBytes(32).toString('hex');
    await query('DELETE FROM sessions WHERE expires<=UTC_TIMESTAMP()');
    // A concurrent reset must invalidate a login still checking the previous password.
    const session = await query(
      'INSERT INTO sessions SELECT ?,id,DATE_ADD(UTC_TIMESTAMP(),INTERVAL 8 HOUR) ' +
        'FROM users WHERE id=? AND active=1 AND BINARY password_hash=?',
      [digest(token), user.id, hash]
    );
    ensure(session.affectedRows, 'Invalid credentials.', 401);
    return { token, id: user.id, role: user.privilege || user.role, username: user.username };
  })
);
router.use((req, res, next) => {
  const match = /^Bearer ([0-9a-f]{64})$/.exec(req.get('Authorization') || '');
  if (!match) return res.status(401).json({ error: 'Please sign in.' });
  req.token = digest(match[1]);
  query(
    'SELECT u.id,u.username,COALESCE(p.privilege,u.role) AS role FROM sessions s JOIN users u ON s.user_id=u.id LEFT JOIN staff_access p ON p.user_id=u.id WHERE s.token_hash=? AND s.expires>UTC_TIMESTAMP() AND u.active=1',
    [req.token]
  )
    .then(([user]) => {
      if (!user) return res.status(401).json({ error: 'Sign in again to continue.' });
      req.user = user;
      next();
    })
    .catch(next);
});
router.delete(
  '/session',
  route(async (req) => {
    await query('DELETE FROM sessions WHERE token_hash=?', [req.token]);
  })
);

router.get('/profile', route(async ({ user }) => {
  const [row] = await query('SELECT avatar FROM user_profiles WHERE user_id=?', [user.id]);
  return { avatar: row ? row.avatar : 'male' };
}));
router.put('/profile', route(async ({ user, body }) => {
  ensure(body.avatar !== undefined, 'Choose an avatar.');
  await transaction((db) => saveAvatar(db, user.id, body.avatar));
}));
router.put('/password', route(async (req) => {
  const limit = throttle(req);
  const { currentPassword, newPassword } = req.body;
  const uid = req.user.id;
  const [user] = await query('SELECT password_hash FROM users WHERE id=?', [uid]);
  const hash = user.password_hash;
  const actual = await hashPassword(currentPassword, hash.split(':')[0]);
  ensure(crypto.timingSafeEqual(Buffer.from(actual), Buffer.from(hash)), 'Incorrect current password.', 403);
  limit.count--;
  ensure(newPassword !== currentPassword, 'Choose a different password.');
  const next = await hashPassword(newPassword);
  await transaction(async (db) => {
    const [result] = await db.execute(
      'UPDATE users SET password_hash=? WHERE id=? AND BINARY password_hash=?', [next, uid, hash]
    );
    ensure(result.affectedRows, 'Password changed. Sign in again.', 409);
    await db.execute('DELETE FROM sessions WHERE user_id=? AND token_hash<>?', [uid, req.token]);
  });
}));
module.exports = router;
