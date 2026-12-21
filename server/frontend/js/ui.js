export const $ = (id) => document.getElementById(id);
export const stages = {
  assigned: 'Assigned',
  entered: 'Entered',
  received: 'Data received',
  started: 'Started',
  ended: 'Ended',
  evaluating: 'Evaluating',
  submitted: 'Submitted',
};
export function node(tag, text, cls = '') {
  const n = document.createElement(tag);
  n.className = cls;
  n.textContent = text;
  return n;
}
export function run(fn) {
  return async (event) => {
    if (event) event.preventDefault();
    $('error').hidden = true;
    try {
      await fn(event);
    } catch (e) {
      $('error').textContent = e.message;
      $('error').hidden = false;
    }
  };
}
export function button(title, fn) {
  const b = node('button', title, 'quiet');
  b.type = 'button';
  b.onclick = run(fn);
  return b;
}
export function list(container, items, render) {
  const n = $(container);
  n.replaceChildren();
  if (!items.length) n.append(node('p', 'No entries yet.'));
  items.forEach((item) => n.append(render(item)));
}
export function card(title, details, ...actions) {
  const div = node('article', '', 'card');
  div.append(node('h2', title), node('p', details));
  actions.forEach((a) => div.append(a, ' '));
  return div;
}
export const local = (t) => new Date(t).toLocaleString();
export function testName(t) {
  return '#' + t.id + ' · ' + (t.class_name ? t.class_name + ' · ' : '') + t.title;
}
