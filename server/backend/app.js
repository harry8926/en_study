'use strict';
const express = require('express');

const app = express();
app.disable('x-powered-by');
app.use(require('./logger').requests);
app.use((req, res, next) => {
  res.set('Cache-Control', 'no-store');
  res.set('X-Content-Type-Options', 'nosniff');
  res.set('Content-Security-Policy', "default-src 'self'; img-src 'self' data:; frame-ancestors 'none'; base-uri 'none'");
  next();
});
app.use(express.static(__dirname + '/../frontend'));
app.use(express.json({ limit: '64kb', strict: true }));
const api = express.Router();
app.use('/api', api);

api.use((req, res, next) => {
  if (
    ['POST', 'PUT', 'PATCH'].includes(req.method) &&
    (!req.is('application/json') || !req.body || Array.isArray(req.body))
  )
    return res.status(400).json({ error: 'Expected a JSON object.' });
  next();
});

// Login is public. The session router authenticates all subsequent requests.
api.use(require('./routes/sessions'));
api.use(require('./routes/classroom'));

const teacher = express.Router();
api.use(
  '/admin',
  (req, res, next) => {
    const role = req.user.role;
    if (role === 'admin' || role === 'teacher') return next();
    if (role === 'viewer' && req.method === 'GET' && /^\/(tests|monitor|logs|reports)(\/|$)/.test(req.path))
      return next();
    res.status(403).json({ error: 'Insufficient privileges.' });
  },
  teacher
);
teacher.use(
  '/staff',
  (req, res, next) =>
    req.user.role === 'admin' ? next() : res.status(403).json({ error: 'Administrator access required.' }),
  require('./routes/staff')
);
teacher.use(require('./routes/students'));
teacher.use(require('./routes/materials'));
teacher.use(require('./routes/tests'));
teacher.use(require('./routes/monitor'));
teacher.use(require('./routes/reports'));

app.use((req, res) => res.status(404).json({ error: 'Not found.' }));
app.use((err, req, res, next) => {
  if (err.code === 'ER_DUP_ENTRY') return res.status(409).json({ error: 'Already exists.' });
  if (err.code === 'ER_ROW_IS_REFERENCED_2')
    return res.status(409).json({ error: 'Student has assignments. Disable the account to keep history.' });
  if (err.status && err.status < 500)
    return res.status(err.status).json({ error: err.type ? 'Invalid JSON or request size.' : err.message });
  console.error('Request failed', err.code || err.name);
  res.status(500).json({ error: 'Server error. Check database configuration.' });
});

module.exports = app;
