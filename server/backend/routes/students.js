'use strict';
const router = require('express').Router();
const { route } = require('../http');
const { transaction, query } = require('../db');
const { ensure, username, id, bool } = require('../validation');
const { hashPassword } = require('../services/passwords');
const { enroll } = require('../services/faces');
const { saveAvatar } = require('../services/profiles');

router.get(
  '/users',
  route(() => query("SELECT id,username,active,EXISTS(SELECT 1 FROM face_enrollments WHERE user_id=users.id) AS face_enrolled,(SELECT avatar FROM user_profiles WHERE user_id=users.id) AS avatar FROM users WHERE role='student' ORDER BY username"))
);
router.post(
  '/users',
  route(async ({ body }) => transaction(async (db) => {
    const [result] = await db.execute(
      "INSERT INTO users(username,password_hash,role,active) VALUES(?,?,'student',?)",
      [
        username(body.username),
        await hashPassword(body.password),
        body.active === undefined ? true : bool(body.active),
      ]
    );
    await enroll(db, result.insertId, body);
    await saveAvatar(db, result.insertId, body.avatar);
    return { id: result.insertId };
  }))
);
router.put(
  '/users/:id',
  route(async ({ params, body, user }) => {
    const uid = id(params.id);
    ensure(!body.password || user.role === 'admin', 'Administrator access required to reset passwords.', 403);
    const password = body.password ? await hashPassword(body.password) : null;
    await transaction(async (db) => {
      const [result] = await db.execute(
        "UPDATE users SET username=?,active=?,password_hash=COALESCE(?,password_hash) WHERE id=? AND role='student'",
        [username(body.username), bool(body.active), password, uid]
      );
      ensure(result.affectedRows, 'Student not found.', 404);
      await enroll(db, uid, body);
      await saveAvatar(db, uid, body.avatar);
      await db.execute('DELETE FROM sessions WHERE user_id=?', [uid]);
    });
  })
);
router.delete(
  '/users/:id',
  route(async (req) => {
    const result = await query("DELETE FROM users WHERE role='student' AND id=?", [id(req.params.id)]);
    ensure(result.affectedRows, 'Student not found.', 404);
  })
);

module.exports = router;
