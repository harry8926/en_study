import { $, node, run, stages, local, testName } from './ui.js';
import { request, state, fetchApi } from './api.js';

let report = null,
  reportVersion = 0;

function renderReport() {
  const body = $('results'),
    summary = $('totals');
  body.replaceChildren();
  summary.replaceChildren();
  $('excel').disabled = $('csv').disabled = !report;
  if (!report) {
    $('noRows').textContent = 'Select an available test to view its report.';
    return;
  }
  for (const [key, value] of Object.entries(report.totals)) {
    const card = node('span', '');
    card.append(node('strong', value), key[0].toUpperCase() + key.slice(1));
    summary.append(card);
  }
  for (const r of report.students) {
    if ($('attendance').value && r.attendance !== $('attendance').value) continue;
    const tr = node('tr', ''),
      attendance = node('td', '');
    attendance.append(node('span', r.attendance, 'badge ' + r.attendance));
    tr.append(
      node('td', r.rank || '—'),
      node('td', r.student),
      attendance,
      node('td', r.started_at ? local(r.started_at) : '—'),
      node('td', r.ended_at ? local(r.ended_at) : '—'),
      node('td', r.duration || '—'),
      node('td', r.timed_out ? 'Time expired · Submitted' : stages[r.stage]),
      node('td', r.score === null ? '—' : r.score)
    );
    body.append(tr);
  }
  $('noRows').textContent = body.children.length ? '' : 'No students match this filter.';
}
async function loadReport() {
  const id = $('reportTest').value,
    version = ++reportVersion;
  report = null;
  renderReport();
  if (!id) return;
  const data = await request('/admin/reports/' + id);
  if (version === reportVersion && state.page === 'reports' && state.token) {
    report = data;
    renderReport();
  }
}
$('reportTest').onchange = $('refreshReport').onclick = run(loadReport);
$('attendance').onchange = renderReport;
for (const [id, format] of [
  ['excel', 'xlsx'],
  ['csv', 'csv'],
]) {
  $(id).onclick = run(async () => {
    const test = report.test.id;
    const res = await fetchApi('/admin/reports/' + test + '/' + format);
    const url = URL.createObjectURL(await res.blob()),
      link = node('a', '');
    link.href = url;
    link.download = 'test-' + test + '.' + format;
    link.click();
    setTimeout(() => URL.revokeObjectURL(url), 30000);
  });
}

export async function openReports(selected) {
  const tests = await request('/admin/tests');
  $('attendance').value = '';
  $('reportTest').replaceChildren(
    ...tests.map(
      (t) =>
        new Option(testName(t) + ' · ' + (t.archived_at ? 'Archived' : t.is_open ? 'Open' : 'Closed'), t.id)
    )
  );
  if (selected) $('reportTest').value = selected;
  return loadReport();
}
export function clearReport() {
  reportVersion++;
  report = null;
  $('totals').replaceChildren();
}
