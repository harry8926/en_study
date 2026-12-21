'use strict';
const router = require('express').Router();
const { route } = require('../http');
const { transaction, query } = require('../db');
const { ensure, username, id, bool } = require('../validation');
const { hashPassword } = require('../services/passwords');

router.get(
  '/users',
  route(() => query("SELECT id,username,active FROM users WHERE role='student' ORDER BY username"))
);
router.post(
  '/users',
  route(async ({ body }) => {
    const result = await query(
      "INSERT INTO users(username,password_hash,role,active) VALUES(?,?,'student',?)",
      [
        username(body.username),
        await hashPassword(body.password),
        body.active === undefined ? true : bool(body.active),
      ]
    );
    return { id: result.insertId };
  })
);
router.put(
  '/users/:id',
  route(async ({ params, body }) => {
    const uid = id(params.id);
    const password = body.password ? await hashPassword(body.password) : null;
    await transaction(async (db) => {
      const [result] = await db.execute(
        "UPDATE users SET username=?,active=?,password_hash=COALESCE(?,password_hash) WHERE id=? AND role='student'",
        [username(body.username), bool(body.active), password, uid]
      );
      ensure(result.affectedRows, 'Student not found.', 404);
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
