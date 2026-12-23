'use strict';
function readingLanguage(text) {
  if (/[㐀-鿿]/.test(text)) return 'zh';
  if (/[А-Яа-яЁё]/.test(text)) return 'ru';
  return /[a-z]/i.test(text) ? 'en' : '';
}

function words(s) {
  return s.toLowerCase().replace(/ё/g, 'е').replace(/['’\u0301]/g, '')
    .match(/[a-zа-я0-9]+|[㐀-鿿]/g) || [];
}

function grade(prompt, transcript) {
  const target = words(prompt),
    heard = words(transcript);
  let row = heard.map((_, i) => i + 1);
  row.unshift(0);
  target.forEach((word, i) => {
    const next = [i + 1];
    heard.forEach((w, j) => next.push(Math.min(row[j + 1] + 1, next[j] + 1, row[j] + Number(w !== word))));
    row = next;
  });
  return {
    prompt,
    transcript,
    score: Math.max(0, Math.round(100 * (1 - row[heard.length] / target.length))),
  };
}
function evaluate(prompts, answers) {
  const details = answers.map((answer, i) => grade(prompts[i], answer));
  const score = Math.round(details.reduce((sum, d) => sum + d.score, 0) / details.length);
  return { details, score };
}

module.exports = { evaluate, readingLanguage };
