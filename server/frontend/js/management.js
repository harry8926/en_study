import { setupPicker, avatarImage, resize } from './profile.js';
import { $, node, run, list, card, button, local, testName } from './ui.js';
import { request, state } from './api.js';

import { readingExamples } from './examples.js';

export function setupManagement(show, reset) {
  const pickers = { member: setupPicker($('member')), student: setupPicker($('student')) };
  function accountCard(u, details, ...actions) {
    const item = card(u.username, details, ...actions);
    item.querySelector('h2').prepend(avatarImage(u.avatar));
    return item;
  }
  function passwordField(f, user) {
    const field = f.elements.password;
    field.required = !user;
    field.disabled = !!user && (state.staffUser.role !== 'admin' || user.id === state.staffUser.id);
    field.closest('label').hidden = field.disabled;
    f.querySelector('.passwordLabel').textContent = user ? 'Reset password (optional)' : 'Password';
    f.querySelector('.passwordHint').textContent = field.disabled ? '' : user
      ? 'Leave blank to keep the current password. A reset signs the user out.'
      : 'Use 10–128 characters.';
  }
  let enrollmentVersion = 0;
  $('enrollFile').onchange = run(async () => {
    const file = $('enrollFile').files[0];
    const version = ++enrollmentVersion;
    $('enrollPreview').hidden = true;
    if (!file) return;
    $('removeFace').checked = false;
    const jpeg = await resize(file, 192);
    if (version !== enrollmentVersion) return;
    if (jpeg.length > 36000) throw Error('Use a smaller enrollment photo.');
    $('enrollPreview').src = jpeg;
    $('enrollPreview').hidden = false;
  });
  $('removeFace').onchange = () => {
    if ($('removeFace').checked) {
      enrollmentVersion++;
      $('enrollFile').value = '';
      $('enrollPreview').hidden = true;
    }
  };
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
  function previewExample() {
    const sample = readingExamples[$('exampleLanguage').value];
    list('examplePreview', sample.sentences, (line) => node('li', line));
    $('exampleStatus').textContent = '';
  }
  $('exampleLanguage').onchange = previewExample;
  previewExample();
  $('loadExample').onclick = run(async () => {
    const sample = readingExamples[$('exampleLanguage').value];
    const form = $('plan');
    const status = $('exampleStatus');
    const submit = form.querySelector('button:not([type])');
    if (order.length && !confirm('Replace the current sentence selection and test name?')) return;
    $('loadExample').disabled = $('exampleLanguage').disabled = submit.disabled = true;
    status.textContent = 'Loading sentences…';
    try {
      const library = await request('/materials');
      const selected = [];
      for (const sentence of sample.sentences) {
        let item = library.find((m) => m.sentence === sentence);
        if (!item) {
          const material = { title: sample.title + ' · ' + (selected.length + 1), sentence, notes: '' };
          const result = await request('/admin/materials', 'POST', material);
          item = { ...material, id: result.id };
        }
        selected.push(item);
      }
      order = selected.map((m) => m.id);
      const cards = selected.concat(library.filter((m) => !order.includes(m.id)));
      list('prompts', cards, (m) => {
        const label = choice(m, m.sentence, true);
        const index = order.indexOf(m.id);
        if (index >= 0) {
          label.firstChild.checked = true;
          label.lastChild.textContent = ' ' + (index + 1) + '. ' + m.sentence;
        }
        return label;
      });
      $('prompts').scrollTop = 0;
      form.elements.title.value = sample.title;
      status.textContent = 'Five sentences selected. Choose the class and students below.';
    } finally {
      if (status.textContent === 'Loading sentences…') status.textContent = '';
      $('loadExample').disabled = $('exampleLanguage').disabled = submit.disabled = false;
    }
  });
  function testCard(t) {
    const archive = !!t.archived_at;
    const actions = [button('Report', () => show('reports', t.id))];
    function update(title, change) {
      return button(title, async () => {
        if (change.open === false && !confirm('Finish this test now? All started attempts will be submitted with their saved answers.')) return;
        if (change.archived && !confirm('Archive this closed test and preserve its report?')) return;
        await request('/admin/tests/' + t.id, 'PATCH', change);
        await show(archive ? 'archive' : 'tests');
      });
    }
    if (state.staffUser.role !== 'viewer') {
      if (archive) actions.push(update('Restore', { archived: false }));
      else {
        actions.push(update(t.is_open ? 'Finish test' : 'Open test', { open: !t.is_open }));
        if (!t.is_open) actions.push(update('Archive', { archived: true }), remove('tests', t.id));
      }
    }
    const description = archive
      ? 'Archived ' + local(t.archived_at) + ' by ' + t.archived_by
      : (t.start_at ? 'Start ' + local(t.start_at * 1000) + ' · ' : '') +
        (t.end_at ? 'End ' + local(t.end_at * 1000) + ' · ' : '') +
        (t.minutes ? t.minutes + ' min' : t.end_at ? 'Fixed end' : 'Unlimited') +
        ' · ' +
        (t.is_open ? 'Open' : 'Closed') +
        ' · ' +
        t.prompts.length +
        (t.prompts.length === 1 ? ' sentence' : ' sentences') +
        (t.face_required ? ' · Face authentication' : '');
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
      if (e.type === 'checkbox' && e.name === 'active') e.checked = !!data.active;
      else if (e.type === 'password') e.required = false;
      else if (e.name) e.value = data[e.name];
    }
    if (pickers[id]) {
      if (id === 'student') $('enrollStatus').textContent = data.face_enrolled ? 'Photo enrolled' : 'No photo enrolled';
      pickers[id](data.avatar);
      passwordField(f, data);
      f.elements.username.focus();
    } else f.elements[0].focus();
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
      if (id === 'plan') { $('examples').open = false; setTimeout(previewExample, 0); }
      if (id === 'student') {
        enrollmentVersion++;
        $('enrollPreview').hidden = true;
        $('enrollPreview').removeAttribute('src');
        $('enrollStatus').textContent = 'No photo enrolled';
      }
      if (pickers[id]) passwordField(f);
    };
    f.onsubmit = run(async () => {
      const k = f.dataset.id,
        data = Object.fromEntries(new FormData(f));
      if (pickers[id]) {
        data.active = f.elements.active.checked;
        data.avatar = f.querySelector('.avatarPicker').dataset.avatar;
      }
      if (id === 'student') {
        if ($('removeFace').checked) data.face_photo = null;
        else if ($('enrollFile').files.length) {
          if ($('enrollPreview').hidden) throw Error('Wait for a valid photo preview.');
          data.face_photo = $('enrollPreview').src;
        }
      }
      if (id === 'plan') {
        data.face_required = f.elements.face_required.checked;
        data.minutes = Number(data.minutes);
        for (const key of ['start_at', 'end_at']) {
          if (data[key]) data[key] = Math.floor(new Date(data[key]).getTime() / 1000);
          else delete data[key];
        }
        if (data.end_at && data.minutes) throw Error('Choose an end time or a duration.');
        if (data.end_at && data.start_at >= data.end_at) throw Error('End must be after start.');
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
        accountCard(
          u,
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
        (u) => choice(u, u.username + (u.face_enrolled ? ' · Face enrolled' : ''), false)
      );
      list(
        'plans',
        (await request('/admin/tests')).filter((t) => !t.archived_at),
        testCard
      );
    }
    if (name === 'users')
      list('accounts', await request('/admin/users'), (u) =>
        accountCard(
          u,
          (u.active ? 'Active' : 'Disabled') + (u.face_enrolled ? ' · Face enrolled' : ''),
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
