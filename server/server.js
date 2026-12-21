'use strict';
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
      console.error('Deadline check failed', e.code || e.name);
    }
    setTimeout(sweep, 1000).unref();
  }
  sweep();
  app.listen(port, host, () => console.log('English Practice on http://' + host + ':' + port));
}
module.exports = app;
