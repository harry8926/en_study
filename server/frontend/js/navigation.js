import { $, run } from './ui.js';

export function setupNavigation(show) {
  const nav = $('navigation');
  const toggle = $('menuToggle');
  const links = nav.querySelectorAll('a');

  function close() {
    toggle.setAttribute('aria-expanded', 'false');
  }

  function setRole(role) {
    close();
    for (const link of links) {
      const page = link.hash.slice(1);
      link.hidden = page === 'staff' ? role !== 'admin'
        : role === 'viewer' && ['users', 'materials', 'tests'].includes(page);
    }
    for (const group of nav.children) group.hidden = !group.querySelector('a:not([hidden])');
  }

  function select(page) {
    close();
    for (const link of links) {
      if (link.hash === '#' + page) link.setAttribute('aria-current', 'page');
      else link.removeAttribute('aria-current');
    }
  }

  toggle.onclick = () => {
    toggle.setAttribute('aria-expanded', String(toggle.getAttribute('aria-expanded') !== 'true'));
  };
  nav.onkeydown = (event) => {
    if (event.key === 'Escape' && toggle.offsetWidth) {
      close();
      toggle.focus();
    }
  };
  for (const link of links) {
    link.onclick = run(() => {
      if (toggle.offsetWidth) toggle.focus();
      return show(link.hash.slice(1));
    });
  }
  return { close, select, setRole };
}
