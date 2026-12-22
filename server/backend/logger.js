'use strict';

const fs = require('fs');
const path = require('path');
const net = require('net');
const settings = require('./db/config')();
const levels = ['debug', 'info', 'error', 'fatal'];
const threshold = levels.indexOf(settings.LOG_LEVEL);
const folder = path.join(__dirname, '../logs');
const file = path.join(folder, settings.LOG_FILE);
fs.mkdirSync(folder, { recursive: true, mode: 0o700 });
fs.closeSync(fs.openSync(file, 'a', 0o600));

function log(level, what, who = 'server', ip = '-') {
  if (levels.indexOf(level) < threshold) return;
  const line = JSON.stringify({ time: new Date().toISOString(), level, who, what, ip }) + '\n';
  try {
    fs.appendFileSync(file, line, { mode: 0o600 });
  } catch (error) {
    // Keep serving if disk space or permissions change after startup.
    process.stderr.write(line);
  }
}

function peer(req) {
  const ip = req.socket.remoteAddress || '-';
  const real = req.headers['x-real-ip'];
  if (settings.LOG_PROXY_IP === '1' && ['127.0.0.1', '::1', '::ffff:127.0.0.1'].includes(ip) &&
      typeof real === 'string' && net.isIP(real)) return real;
  return ip;
}

// Use known route names and numeric IDs only. Never copy a URL, query string or body into the log.
const route = /^\/api\/(?:login|session|materials|tests|attempts\/[1-9]\d{0,9}\/(?:enter|answers|status|result|clock|incidents|face)|admin\/(?:staff|users|materials|tests|monitor|logs|reports)(?:\/[1-9]\d{0,9}(?:\/(?:csv|xlsx))?)?)$/;
function requests(req, res, next) {
  const ip = peer(req);
  const target = route.test(req.path) ? req.path : req.path.startsWith('/api/') ? 'unknown API' : 'dashboard';
  const method = ['GET', 'POST', 'PUT', 'PATCH', 'DELETE', 'HEAD'].includes(req.method) ? req.method : 'OTHER';
  const record = (status) => {
    const read = method === 'GET' || method === 'HEAD';
    const level = status >= 400 ? 'error' : read && !/\/(csv|xlsx)$/.test(target) ? 'debug' : 'info';
    const who = (req.user && req.user.username) || req.logActor || 'anonymous';
    let action = '';
    if (status < 400 && method === 'POST' && target.endsWith('/status') &&
        ['received', 'started', 'ended', 'evaluating'].includes(req.body.stage)) action = ' ' + req.body.stage;
    if (status < 400 && method === 'PATCH' && target.startsWith('/api/admin/tests/')) {
      action = req.body.archived !== undefined ? (req.body.archived ? ' archive' : ' restore') :
        (req.body.open ? ' open' : ' close');
    }
    if (req.incident) action = ' ' + req.incident;
    log(req.incident && !/^(left|connection_restored) /.test(action.trim()) ? 'error' : level,
      method + ' ' + target + action + ' ' + status, who, ip);
  };
  res.once('finish', () => record(res.statusCode));
  res.once('close', () => { if (!res.writableFinished) record(499); });
  next();
}
module.exports = { log, requests };
