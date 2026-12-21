'use strict';
function ensure(condition, message, status = 400) {
  if (!condition) throw Object.assign(new Error(message), { status });
}
function username(value) {
  ensure(
    typeof value === 'string' && /^[a-zA-Z0-9._-]{1,40}$/.test(value),
    'Use 1–40 letters, numbers, dots, underscores or hyphens.'
  );
  return value.toLowerCase();
}

function text(value, max, optional = false) {
  ensure(
    typeof value === 'string' &&
      (optional || value.trim()) &&
      value.length <= max &&
      !/[\x00-\x1f]/.test(value),
    'Check text length and remove line breaks.'
  );
  return value.trim();
}
function id(value) {
  ensure(/^[1-9]\d{0,9}$/.test(String(value)) && Number(value) <= 2147483647, 'Invalid ID.');
  return Number(value);
}
function ids(values) {
  ensure(Array.isArray(values) && values.length && values.length <= 100, 'Select 1–100 items.');
  const result = values.map(id);
  ensure(new Set(result).size === result.length, 'Duplicate ID.');
  return result;
}
function bool(value) {
  ensure(typeof value === 'boolean', 'Expected true or false.');
  return value;
}

module.exports = { ensure, username, text, id, ids, bool };
