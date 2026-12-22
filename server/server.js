'use strict';
const { log } = require('./backend/logger');
const app = require('./backend/app');
const { expireDue } = require('./backend/services/attempts');

app.locals.expireDue = expireDue;

if (require.main === module) {
  const host = process.env.HOST || '127.0.0.1',
    port = Number(process.env.PORT || 18764);
  async function sweep() {
    try {
      await expireDue();
    } catch (e) {
      log('error', 'Deadline check failed');
      console.error('Deadline check failed', e.code || e.name);
    }
    setTimeout(sweep, 1000).unref();
  }
  sweep();
  process.on('uncaughtExceptionMonitor', () => log('fatal', 'Uncaught server exception'));
  const server = app.listen(port, host, () => {
    log('info', 'Server started on port ' + server.address().port);
    console.log('English Practice on http://' + host + ':' + port);
  });
  server.once('error', (err) => {
    log('fatal', 'Listener failed ' + (err.code || ''));
    console.error('Listener failed', err.code);
    process.exit(1);
  });
  for (const signal of ['SIGINT', 'SIGTERM']) process.once(signal, () => {
    log('info', 'Server stopping');
    server.close(() => process.exit(0));
  });
}
module.exports = app;
