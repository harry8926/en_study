'use strict';
function grade(prompt, transcript) {
  const words = (s) =>
    s
      .toLowerCase()
      .replace(/['’]/g, '')
      .match(/[a-z0-9]+/g) || [];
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

module.exports = { evaluate };
