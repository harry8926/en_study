import { $, node, run, list, card, button, local, testName } from './ui.js';
import { request, state } from './api.js';

export function setupManagement(show, reset) {
  let order = [];
  function choice(item, label, ordered) {
    const l = node('label', ''),
      c = document.createElement('input');
    c.type = 'checkbox';
    c.value = item.id;
    l.append(c, ' ' + label);
    if (ordered)
      c.onchange = () => {
        order = order.filter((v) => v !== item.id);
        if (c.checked) order.push(item.id);
        for (const input of $('prompts').querySelectorAll('input')) {
          const index = order.indexOf(Number(input.value));
          input.parentNode.lastChild.textContent =
            ' ' + (index < 0 ? '' : index + 1 + '. ') + input.dataset.label;
        }
      };
    c.dataset.label = label;
    return l;
  }
  function testCard(t) {
    const archive = !!t.archived_at;
    const actions = [button('Report', () => show('reports', t.id))];
    function update(title, change) {
      return button(title, async () => {
        if (change.archived && !confirm('Archive this closed test and preserve its report?')) return;
        await request('/admin/tests/' + t.id, 'PATCH', change);
        await show(archive ? 'archive' : 'tests');
      });
    }
    if (state.staffUser.role !== 'viewer') {
      if (archive) actions.push(update('Restore', { archived: false }));
      else {
        actions.push(update(t.is_open ? 'Close test' : 'Open test', { open: !t.is_open }));
        if (!t.is_open) actions.push(update('Archive', { archived: true }), remove('tests', t.id));
      }
    }
    const description = archive
      ? 'Archived ' + local(t.archived_at) + ' by ' + t.archived_by
      : (t.minutes ? t.minutes + ' min' : 'Unlimited') +
        ' · ' +
        (t.is_open ? 'Open' : 'Closed') +
        ' · ' +
        t.prompts.length +
        ' sentences';
    return card(testName(t), description, ...actions);
  }
  function remove(name, id) {
    return button('Delete', async () => {
      if (confirm('Delete this entry?')) {
        await request('/admin/' + name + '/' + id, 'DELETE');
        await show(name);
      }
    });
  }
  function edit(id, data) {
    const f = $(id);
    f.reset();
    f.dataset.id = data.id;
    for (const e of f.elements) {
      if (e.type === 'checkbox') e.checked = !!data.active;
      else if (e.type === 'password') e.required = false;
      else if (e.name) e.value = data[e.name];
    }
    f.elements[0].focus();
  }
  for (const [id, path] of [
    ['member', 'staff'],
    ['student', 'users'],
    ['material', 'materials'],
    ['plan', 'tests'],
  ]) {
    const f = $(id);
    f.onreset = () => {
      delete f.dataset.id;
      if (id === 'student' || id === 'member') f.elements.password.required = true;
    };
    f.onsubmit = run(async () => {
      const k = f.dataset.id,
        data = Object.fromEntries(new FormData(f));
      if (id === 'student' || id === 'member') data.active = f.elements.active.checked;
      if (id === 'plan') {
        data.minutes = Number(data.minutes);
        data.materials = order;
        data.students = Array.from($('people').querySelectorAll(':checked'), (c) => Number(c.value));
      }
      await request('/admin/' + path + (k ? '/' + k : ''), k ? 'PUT' : 'POST', data);
      f.reset();
      if (id === 'member' && Number(k) === state.staffUser.id) {
        reset();
        return;
      }
      await show(path);
    });
  }
  return async function openManagement(name) {
    if (name === 'staff') {
      list('members', await request('/admin/staff'), (u) =>
        card(
          u.username,
          u.privilege + ' · ' + (u.active ? 'Active' : 'Disabled'),
          button('Edit', () => edit('member', u))
        )
      );
    }
    if (name === 'archive')
      list(
        'archived',
        (await request('/admin/tests')).filter((t) => t.archived_at),
        testCard
      );
    if (name === 'tests') {
      order = [];
      list('prompts', await request('/materials'), (m) => choice(m, m.sentence, true));
      list(
        'people',
        (await request('/admin/users')).filter((u) => u.active),
        (u) => choice(u, u.username, false)
      );
      list(
        'plans',
        (await request('/admin/tests')).filter((t) => !t.archived_at),
        testCard
      );
    }
    if (name === 'users')
      list('accounts', await request('/admin/users'), (u) =>
        card(
          u.username,
          u.active ? 'Active' : 'Disabled',
          button('Edit', () => edit('student', u)),
          remove(name, u.id)
        )
      );
    if (name === 'materials')
      list('cards', await request('/materials'), (m) =>
        card(
          m.title,
          m.sentence + '  ' + m.notes,
          button('Edit', () => edit('material', m)),
          remove(name, m.id)
        )
      );
  };
}
