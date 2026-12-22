'use strict';
const express = require('express');
const http = require('http');
const path = require('path');
const { spawn } = require('child_process');

const mode = process.argv[2];
if (!['windows', 'node', 'frontend'].includes(mode)) throw new Error('Choose windows, node or frontend.');
const port = Number(process.env.PORT || 18764);
const uiPort = Number(process.env.FRONTEND_PORT || 18765);
if (port === uiPort || ![port, uiPort].every(n => Number.isInteger(n) && n > 0 && n <= 65535))
  throw new Error('PORT and FRONTEND_PORT must be distinct ports in 1..65535.');

const app = express();
app.disable('x-powered-by');
app.use((req, res, next) => {
  res.set('Cache-Control', 'no-store');
  res.set('X-Content-Type-Options', 'nosniff');
  res.set('Content-Security-Policy', "default-src 'self'; img-src 'self' data:; frame-ancestors 'none'; base-uri 'none'");
  next();
});
app.use('/api', (req, res) => {
  const headers = {};
  for (const name of ['authorization', 'content-type', 'content-length', 'accept'])
    if (req.headers[name]) headers[name] = req.headers[name];
  const upstream = http.request({
    hostname: '127.0.0.1', port, path: req.originalUrl, method: req.method, headers
  }, response => {
    res.status(response.statusCode);
    for (const name of ['content-type', 'content-disposition', 'content-length', 'retry-after'])
      if (response.headers[name]) res.set(name, response.headers[name]);
    response.on('error', () => res.destroy());
    response.pipe(res);
  });
  upstream.on('error', () => {
    if (res.headersSent) res.destroy();
    else res.status(502).json({error: 'Classroom API unavailable. Check backend and PORT.'});
  });
  upstream.setTimeout(120000, () => upstream.destroy());
  res.on('close', () => upstream.destroy());
  req.pipe(upstream);
});
app.use(express.static(path.join(__dirname, 'frontend'), {cacheControl: false}));

let child, stopping = false;
function stop(code) {
  if (stopping) return;
  stopping = true;
  process.exitCode = code;
  server.close();
  if (child && child.exitCode === null && !child.signalCode) child.kill();
  setTimeout(() => {
    if (child && child.exitCode === null && !child.signalCode) child.kill('SIGKILL');
    process.exit(code);
  }, 3000).unref();
}
const server = app.listen(uiPort, '127.0.0.1', () => {
  if (mode !== 'frontend') {
    const native = mode === 'windows';
    const exe = native ? path.resolve(process.env.ENGLISH_SERVER_EXE ||
      path.join(__dirname, '../bin/server/EnglishServer.exe')) : process.execPath;
    child = spawn(exe, native ? [] : ['server.js'], {
      cwd: native ? path.dirname(exe) : __dirname, stdio: 'inherit'
    });
    child.on('error', err => {
      console.error('Cannot launch', exe, err.message);
      stop(1);
    });
    child.on('exit', code => stop(code === null ? 1 : code));
  }
  console.log('Dashboard http://127.0.0.1:' + uiPort + '/  API http://127.0.0.1:' + port + '/api/');
});
server.on('error', err => { console.error(err.message); stop(1); });
for (const signal of ['SIGINT', 'SIGTERM']) process.on(signal, () => stop(0));
