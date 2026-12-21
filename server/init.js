'use strict';
const { pool } = require('./backend/db');
const { init } = require('./backend/db/initialize');
init(process.env.ADMIN_USER || 'teacher', process.env.ADMIN_PASSWORD)
  .then((version) => console.log('MySQL', version, 'ready. Existing accounts were preserved.'))
  .catch((e) => {
    console.error(e.message);
    process.exitCode = 1;
  })
  .finally(() => pool.end());
