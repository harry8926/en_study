'use strict';
const router = require('express').Router();
const { route } = require('../http');
const { query } = require('../db');
const { ensure, username } = require('../validation');
const { hashPassword } = require('../services/passwords');

const crypto = require('crypto');
const digest = (value) => crypto.createHash('sha256').update(value).digest('hex');

const limits = new Map();
setInterval(() => {
  for (const [ip, item] of limits) if (item.until < Date.now()) limits.delete(ip);
}, 60000).unref();
router.post(
  '/login',
  route(async (req) => {
    let limit = limits.get(req.ip);
    if (!limit || limit.until < Date.now())
      limits.set(req.ip, (limit = { count: 0, until: Date.now() + 60000 }));
    ensure(++limit.count <= 30, 'Too many requests. Try again in a minute.', 429);
    const [user] = await query(
      'SELECT u.*,p.privilege FROM users u LEFT JOIN staff_access p ON p.user_id=u.id WHERE u.username=?',
      [username(req.body.username)]
    );
    const hash = user ? user.password_hash : '0'.repeat(32) + ':' + '0'.repeat(128);
    const actual = await hashPassword(req.body.password, hash.split(':')[0]);
    ensure(
      crypto.timingSafeEqual(Buffer.from(hash), Buffer.from(actual)) && user && user.active,
      'Invalid credentials.',
      401
    );
    limit.count--;
    const token = crypto.randomBytes(32).toString('hex');
    await query('DELETE FROM sessions WHERE expires<=UTC_TIMESTAMP()');
    await query('INSERT INTO sessions VALUES(?,?,DATE_ADD(UTC_TIMESTAMP(),INTERVAL 8 HOUR))', [
      digest(token),
      user.id,
    ]);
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

module.exports = router;
