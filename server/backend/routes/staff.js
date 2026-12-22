'use strict';
const router = require('express').Router();
const { route } = require('../http');
const { transaction, query } = require('../db');
const { ensure, username, id, bool } = require('../validation');
const { hashPassword } = require('../services/passwords');
const { saveAvatar } = require('../services/profiles');

router.get(
  '/',
  route(() =>
    query(
      "SELECT u.id,u.username,u.active,(SELECT avatar FROM user_profiles WHERE user_id=u.id) AS avatar,COALESCE(p.privilege,'teacher') AS privilege " +
        "FROM users u LEFT JOIN staff_access p ON p.user_id=u.id WHERE u.role='teacher' ORDER BY u.username"
    )
  )
);
function saveStaff(create) {
  return route(async (req) => {
    const b = req.body,
      name = username(b.username),
      active = bool(b.active);
    ensure(['admin', 'teacher', 'viewer'].includes(b.privilege), 'Choose a staff role.');
    const password = create || b.password ? await hashPassword(b.password) : null;
    return transaction(async (db) => {
      let uid;
      if (create) {
        const [result] = await db.execute(
          "INSERT INTO users(username,password_hash,role,active) VALUES(?,?,'teacher',?)",
          [name, password, active]
        );
        uid = result.insertId;
      } else {
        uid = id(req.params.id);
        const [admins] = await db.query(
          "SELECT user_id FROM staff_access WHERE privilege='admin' FOR UPDATE"
        );
        ensure(
          admins.some((a) => a.user_id === req.user.id),
          'Administrator access required.',
          403
        );
        ensure(
          uid !== req.user.id || (active && b.privilege === 'admin'),
          'Keep your own administrator account active.',
          409
        );
        ensure(!password || uid !== req.user.id, 'Use My profile to change your password.', 403);
        const [result] = await db.execute(
          "UPDATE users SET username=?,active=?,password_hash=COALESCE(?,password_hash) WHERE id=? AND role='teacher'",
          [name, active, password, uid]
        );
        ensure(result.affectedRows, 'Staff account not found.', 404);
        await db.execute('DELETE FROM sessions WHERE user_id=?', [uid]);
      }
      await db.execute(
        'INSERT INTO staff_access(user_id,privilege) VALUES(?,?) ON DUPLICATE KEY UPDATE privilege=VALUES(privilege)',
        [uid, b.privilege]
      );
      await saveAvatar(db, uid, b.avatar);
      return { id: uid };
    });
  });
}
router.post('/', saveStaff(true));
router.put('/:id', saveStaff(false));

module.exports = router;
