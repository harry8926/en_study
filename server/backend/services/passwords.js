'use strict';
const crypto = require('crypto');
const scrypt = require('util').promisify(crypto.scrypt);

const { ensure } = require('../validation');

async function hashPassword(password, salt = crypto.randomBytes(16).toString('hex')) {
  ensure(
    typeof password === 'string' && password.length >= 10 && password.length <= 128,
    'Use a password of 10–128 characters.'
  );
  const key = await scrypt(password, salt, 64);
  return salt + ':' + key.toString('hex');
}

module.exports = { hashPassword };
