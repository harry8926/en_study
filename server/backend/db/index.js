'use strict';
const mysql = require('mysql2/promise');

const env = require('./config')();
const pool = mysql.createPool({
  host: env.DB_HOST || '127.0.0.1',
  port: Number(env.DB_PORT || 3306),
  socketPath: env.DB_SOCKET || undefined,
  database: env.DB_NAME || 'english_practice',
  user: env.DB_USER || 'english',
  password: env.DB_PASSWORD,
  charset: 'UTF8MB4_UNICODE_CI',
  timezone: 'Z',
  connectionLimit: 10,
  queueLimit: 100,
});

// MySQL DATETIME uses the server session clock. Keep it aligned with the driver's UTC decoding.
pool.on('connection', (connection) => connection.query("SET time_zone = '+00:00'"));

async function transaction(fn) {
  const db = await pool.getConnection();
  try {
    await db.beginTransaction();
    const result = await fn(db);
    await db.commit();
    return result;
  } catch (e) {
    await db.rollback();
    throw e;
  } finally {
    db.release();
  }
}

const query = async (sql, args = []) => (await pool.execute(sql, args))[0];

module.exports = { pool, query, transaction };
