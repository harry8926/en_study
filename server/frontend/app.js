import { $, run } from './js/ui.js';
import { request, state } from './js/api.js';
import { openMonitor, monitor, closeDetail, clearMonitor } from './js/monitor.js';
import { refreshLogs, clearLogs } from './js/logs.js';
import { openReports, clearReport } from './js/reports.js';
import { setupManagement } from './js/management.js';
const openManagement = setupManagement(show, reset);

function reset() {
  state.token = '';
  state.staffUser = null;
  clearMonitor();
  clearReport();
  clearLogs();
  $('member').reset();
  $('identity').textContent = 'Staff';
  for (const id of [
    'members',
    'archived',
    'results',
    'totals',
    'accounts',
    'reportTest',
    'details',
    'plans',
    'people',
    'prompts',
    'cards',
    'filter',
  ])
    $(id).replaceChildren();
  $('desk').hidden = true;
  $('login').hidden = false;
  $('logout').hidden = true;
  $('details').hidden = true;
  $('student').reset();
  $('material').reset();
  $('plan').reset();
}
document.addEventListener('sessionexpired', reset);

async function show(name, selected) {
  state.page = name;
  closeDetail();
  document.querySelectorAll('section').forEach((n) => (n.hidden = n.id !== name));
  document
    .querySelectorAll('nav button')
    .forEach((b) => b.classList.toggle('active', b.dataset.page === name));
  if (name === 'monitor') return openMonitor();
  if (name === 'logs') return refreshLogs();
  if (name === 'reports') return openReports(selected);
  return openManagement(name);
}

$('login').onsubmit = run(async () => {
  const data = Object.fromEntries(new FormData($('login')));
  $('login').reset();
  const user = await request('/login', 'POST', data);
  state.token = user.token;
  if (!['teacher', 'admin', 'viewer'].includes(user.role)) {
    await request('/session', 'DELETE');
    reset();
    throw Error('Use the Windows app for student access.');
  }
  state.staffUser = user;
  $('identity').textContent = user.username + ' · ' + user.role;
  for (const b of document.querySelectorAll('nav button')) {
    b.hidden =
      b.dataset.page === 'staff'
        ? user.role !== 'admin'
        : user.role === 'viewer' && ['users', 'materials', 'tests'].includes(b.dataset.page);
  }
  $('login').hidden = true;
  $('desk').hidden = false;
  $('logout').hidden = false;
  await show('monitor');
});
$('logout').onclick = run(async () => {
  try {
    await request('/session', 'DELETE');
  } finally {
    reset();
  }
});

for (const b of document.querySelectorAll('nav button')) b.onclick = run(() => show(b.dataset.page));

setInterval(() => {
  if (state.token && !document.hidden) {
    if (state.page === 'monitor') run(monitor)();
    if (state.page === 'logs') run(refreshLogs)();
  }
}, 2000);
