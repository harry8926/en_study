'use strict';
const { readingLanguage } = require('../services/grading');
const router = require('express').Router();
const { route } = require('../http');
const { query } = require('../db');
const { ensure, id, text } = require('../validation');

function material(b) {
  const sentence = text(b.sentence, 240);
  ensure(readingLanguage(sentence), 'Enter an English, Russian or Mandarin sentence.');
  return [text(b.title, 80), sentence, text(b.notes || '', 600, true)];
}
router.post(
  '/materials',
  route(async ({ body }) => {
    const result = await query('INSERT INTO materials(title,sentence,notes) VALUES(?,?,?)', material(body));
    return { id: result.insertId };
  })
);
router.put(
  '/materials/:id',
  route(async ({ params, body }) => {
    const result = await query(
      'UPDATE materials SET title=?,sentence=?,notes=? WHERE id=?',
      material(body).concat(id(params.id))
    );
    ensure(result.affectedRows, 'Material not found.', 404);
  })
);
router.delete(
  '/materials/:id',
  route(async (req) => {
    const result = await query('DELETE FROM materials WHERE id=?', [id(req.params.id)]);
    ensure(result.affectedRows, 'Material not found.', 404);
  })
);

module.exports = router;
