import { $, stages, node, button, local, testName } from './ui.js';
import { request, state } from './api.js';

let current = 0;

async function detail() {
  const id = current;
  const item = await request('/admin/monitor/' + id);
  if (id !== current || !state.token || state.page !== 'monitor') return;
  const el = $('details');
  el.hidden = false;
  el.replaceChildren(
    button('Close', () => {
      current = 0;
      el.hidden = true;
    }),
    node('h2', 'Attempt history')
  );
  for (const e of item.events) el.append(node('p', local(e.recorded) + ' · ' + stages[e.stage]));
  if (item.result)
    for (const d of item.result.details)
      el.append(node('b', d.score + '/100 · ' + d.prompt), node('p', d.transcript || 'No words recognized'));
}
let attempts = [],
  polling = false;
for (const [value, title] of Object.entries(stages)) $('statusFilter').add(new Option(title, value));

function renderMonitor() {
  const test = $('filter').value,
    stage = $('statusFilter').value;
  const search = $('studentSearch').value.trim().toLowerCase();
  const rows = attempts.filter(
    (r) =>
      (!test || String(r.test_id) === test) &&
      (!stage || r.stage === stage) &&
      r.username.toLowerCase().includes(search)
  );
  const finished = rows.filter((r) => r.score !== null);
  const average = finished.length
    ? Math.round(finished.reduce((sum, r) => sum + r.score, 0) / finished.length)
    : '—';
  $('summary').replaceChildren();
  for (const [name, value] of [
    ['Assignments', rows.length],
    ['Submitted', finished.length],
    ['Average final score', average],
  ]) {
    const block = node('span', '');
    block.append(node('strong', value), name);
    $('summary').append(block);
  }
  $('empty').hidden = rows.length !== 0;
  $('empty').textContent = attempts.length
    ? 'No assignments match these filters.'
    : 'No assignments yet. Create a test to get started.';
  const focused = document.activeElement.dataset.attempt;
  $('live').replaceChildren();
  for (const r of rows) {
    const tr = node('tr', '');
    const status = node('td', '');
    status.append(node('span', stages[r.stage], 'badge ' + r.stage));
    const progress = node('td', ''),
      bar = node('progress', '');
    bar.max = r.total;
    bar.value = r.answered;
    bar.setAttribute('aria-label', 'Saved answers');
    const group = node('div', '', 'progress');
    group.append(bar, r.answered + ' / ' + r.total);
    progress.append(group);
    const final = r.score !== null,
      value = final ? r.score : r.live_score;
    const score = node('td', ''),
      mark = node('div', '', final ? 'score final' : 'score');
    if (value == null) mark.textContent = '—';
    else mark.append(node('strong', value), node('span', final ? 'Final' : 'Live'));
    score.append(mark);
    const td = node('td', '');
    const action = button('Details', async () => {
      current = r.id;
      await detail();
      $('details').scrollIntoView();
    });
    action.dataset.attempt = r.id;
    action.setAttribute('aria-label', 'Details for ' + r.username + ' · ' + r.title);
    td.append(action);
    tr.append(
      node('td', r.username),
      node('td', r.title),
      status,
      progress,
      score,
      node('td', local(r.updated)),
      td
    );
    $('live').append(tr);
    if (focused === String(r.id)) action.focus({ preventScroll: true });
  }
  if (!rows.some((r) => r.id === current)) {
    current = 0;
    $('details').hidden = true;
  }
}
export async function monitor() {
  if (polling) return;
  polling = true;
  const session = state.token;
  try {
    const rows = await request('/admin/monitor');
    if (session !== state.token || state.page !== 'monitor') return;
    if (JSON.stringify(attempts) !== JSON.stringify(rows) || !rows.length) {
      attempts = rows;
      renderMonitor();
    }
    $('last').className = 'online';
    $('last').textContent = 'Every 2 seconds · Updated ' + new Date().toLocaleTimeString();
    if (current) await detail();
  } catch (error) {
    $('last').className = 'stale';
    $('last').textContent = 'Refresh failed · Showing last known values';
    throw error;
  } finally {
    polling = false;
  }
}

$('filter').onchange = $('statusFilter').onchange = $('studentSearch').oninput = renderMonitor;

export async function openMonitor() {
  $('statusFilter').value = '';
  $('studentSearch').value = '';
  const tests = await request('/admin/tests');
  $('filter').replaceChildren(
    new Option('All tests', ''),
    ...tests.filter((t) => !t.archived_at).map((t) => new Option(testName(t), t.id))
  );
  renderMonitor();
  return monitor();
}
export function closeDetail() {
  current = 0;
  $('details').hidden = true;
}
export function clearMonitor() {
  closeDetail();
  attempts = [];
  $('live').replaceChildren();
  $('summary').replaceChildren();
}
