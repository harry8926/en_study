'use strict';

const fs = require('fs');
const path = require('path');
const keys = ['DB_HOST', 'DB_PORT', 'DB_NAME', 'DB_USER', 'DB_PASSWORD', 'DB_SOCKET', 'LOG_LEVEL', 'LOG_FILE', 'LOG_PROXY_IP'];

function databaseConfig(file = path.join(__dirname, '../../server.conf'), env = process.env) {
  let data = '';
  try {
    data = fs.readFileSync(file, 'utf8');
  } catch (error) {
    if (error.code !== 'ENOENT') throw error;
  }
  const settings = Object.create(null);
  data.replace(/^\uFEFF/, '').split(/\r?\n/).forEach((line, index) => {
    if (/^[ \t]*(#|$)/.test(line)) return;
    const eq = line.indexOf('=');
    const key = line.slice(0, eq).trim();
    if (eq < 1 || !keys.includes(key) || key in settings || line.includes('\0')) {
      throw Error('Invalid or duplicate setting in server.conf at line ' + (index + 1));
    }
    const value = line.slice(eq + 1);
    settings[key] = key === 'DB_PASSWORD' ? value : value.trim();
  });
  for (const key of keys) {
    if (env[key] !== undefined) settings[key] = env[key];
  }
  const port = settings.DB_PORT === undefined ? '3306' : settings.DB_PORT;
  if (!/^[1-9][0-9]{0,4}$/.test(port) || Number(port) > 65535) throw Error('Invalid DB_PORT.');
  for (const key of ['DB_HOST', 'DB_USER', 'DB_NAME']) {
    if (settings[key] === '') throw Error('Empty ' + key + '.');
  }
  settings.LOG_LEVEL = (settings.LOG_LEVEL === undefined ? 'info' : settings.LOG_LEVEL).toLowerCase();
  settings.LOG_FILE = settings.LOG_FILE === undefined ? 'server.log' : settings.LOG_FILE;
  settings.LOG_PROXY_IP = settings.LOG_PROXY_IP === undefined ? '0' : settings.LOG_PROXY_IP;
  if (!['debug', 'info', 'error', 'fatal'].includes(settings.LOG_LEVEL)) throw Error('Invalid LOG_LEVEL.');
  if (!/^[a-zA-Z0-9_-]{1,60}\.log$/.test(settings.LOG_FILE)) throw Error('Invalid LOG_FILE.');
  if (!['0', '1'].includes(settings.LOG_PROXY_IP)) throw Error('Invalid LOG_PROXY_IP.');
  return settings;
}

module.exports = databaseConfig;
