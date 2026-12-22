'use strict';
const { log } = require('./backend/logger');
const { pool } = require('./backend/db');
const { init } = require('./backend/db/initialize');
init(process.env.ADMIN_USER || 'teacher', process.env.ADMIN_PASSWORD)
  .then((version) => {
    log('info', 'Database initialized');
    console.log('MySQL', version, 'ready. Existing accounts were preserved.');
  })
  .catch((e) => {
    log('fatal', 'Database initialization failed');
    console.error(e.message);
    process.exitCode = 1;
  })
  .finally(() => pool.end());
