'use strict';
const route = (fn) => (req, res, next) =>
  Promise.resolve()
    .then(() => fn(req))
    .then((body) => res.json(body || { ok: true }))
    .catch(next);

module.exports = { route };
