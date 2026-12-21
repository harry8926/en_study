'use strict';
const { pool } = require('./index');
const { ensure, username } = require('../validation');
const { hashPassword } = require('../services/passwords');

async function init(name, password) {
  const [[server]] = await pool.query('SELECT VERSION() AS version');
  const match = /^(\d+)\.(\d+)\.(\d+)/.exec(server.version);
  ensure(
    match && (Number(match[1]) > 5 || (match[1] === '5' && match[2] === '7' && Number(match[3]) >= 8)),
    'This schema needs native JSON support. Use MySQL 5.7.42 or a compatible later release. Detected ' +
      server.version
  );
  const schema = require('fs').readFileSync(__dirname + '/schema.sql', 'utf8');
  for (const sql of schema.split(';')) if (sql.trim()) await pool.query(sql);
  const [teachers] = await pool.query("SELECT id FROM users WHERE role='teacher'");
  if (!teachers.length) {
    await pool.execute("INSERT INTO users(username,password_hash,role) VALUES(?,?,'teacher')", [
      username(name),
      await hashPassword(password),
    ]);
  }
  // Bootstrap once on a fresh install or upgrade. Never elevate later staff on re-init.
  const [admins] = await pool.query("SELECT user_id FROM staff_access WHERE privilege='admin'");
  if (!admins.length) {
    await pool.query(
      'INSERT INTO staff_access(user_id,privilege) ' +
        "SELECT id,'admin' FROM users WHERE role='teacher' AND active=1 ORDER BY id LIMIT 1"
    );
    await pool.query(
      "DELETE s FROM sessions s JOIN staff_access p ON p.user_id=s.user_id WHERE p.privilege='admin'"
    );
  }
  return server.version;
}

module.exports = { init };
