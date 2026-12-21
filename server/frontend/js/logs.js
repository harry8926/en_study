import { $, stages, node, local } from './ui.js';
import { request, state } from './api.js';

let logs = [],
  loadingLogs = false;
function renderLogs() {
  const q = $('logSearch').value.toLowerCase().trim();
  const body = $('logRows');
  body.replaceChildren();
  for (const r of logs) {
    if (![r.class_name, r.student_name, r.title].some((v) => v && v.toLowerCase().includes(q))) continue;
    const tr = node('tr', '');
    for (const value of [
      r.class_name || '—',
      r.student_name,
      r.title,
      local(r.started_at),
      r.ended_at ? local(r.ended_at) : '—',
    ])
      tr.append(node('td', value));
    const status = node('td', '');
    status.append(
      node('span', r.timed_out ? 'Time expired · Submitted' : stages[r.stage], 'badge ' + r.stage)
    );
    tr.append(status, node('td', r.score === null ? '—' : r.score));
    body.append(tr);
  }
  $('noLogs').hidden = !!body.children.length;
}
$('logSearch').oninput = renderLogs;
export async function refreshLogs() {
  if (loadingLogs) return;
  loadingLogs = true;
  const session = state.token;
  try {
    const data = await request('/admin/logs');
    if (session === state.token && state.page === 'logs') {
      logs = data;
      renderLogs();
    }
  } finally {
    loadingLogs = false;
  }
}

export function clearLogs() {
  logs = [];
  $('logRows').replaceChildren();
  $('logSearch').value = '';
}
