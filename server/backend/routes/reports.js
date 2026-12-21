'use strict';
const router = require('express').Router();
const { route } = require('../http');
const { ensure, id } = require('../validation');

const { report } = require('../services/reports');
const { table, csv, xlsx } = require('../services/exports');

router.get(
  '/reports/:id',
  route((req) => report(id(req.params.id)))
);
router.get('/reports/:id/:format', (req, res, next) => {
  Promise.resolve()
    .then(async () => {
      const tid = id(req.params.id),
        format = req.params.format;
      ensure(['xlsx', 'csv'].includes(format), 'Choose CSV or Excel.');
      const rows = table(await report(tid));
      res.attachment('test-' + tid + '.' + format).send(format === 'csv' ? csv(rows) : xlsx(rows));
    })
    .catch(next);
});

module.exports = router;
