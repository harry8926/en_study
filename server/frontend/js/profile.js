import { $, node, run } from './ui.js';
import { request, state } from './api.js';

function portrait(female) {
  const shape = female
    ? '<path fill="#452f48" d="M16 66V36a24 26 0 0 1 48 0v30Z"/>'
    : '<path fill="#2c304a" d="M21 36V21q0-12 21-12l18 4-2 23Z"/>';
  const svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 80 80">
    <rect width="80" height="80" fill="${female ? '#ffe4dc' : '#dcecff'}"/>${shape}
    <circle cx="40" cy="85" r="31" fill="${female ? '#ae4569' : '#4156ae'}"/>
    <path fill="#f3b78e" d="M34 46h12v10a6 6 0 0 1-12 0Z"/>
    <path fill="#ffceaa" d="M24 32Q39 29 44 20Q47 27 56 32V36a16 17 0 0 1-32 0Z"/>
    <circle cx="34" cy="36" r="1.6"/><circle cx="46" cy="36" r="1.6"/>
    <path d="M36 43q4 4 8 0" fill="none" stroke="#9c4939" stroke-width="1.6"/>
  </svg>`;
  return 'data:image/svg+xml,' + encodeURIComponent(svg);
}
const defaults = { male: portrait(false), female: portrait(true) };

export function avatarImage(value) {
  const img = document.createElement('img');
  img.alt = '';
  img.className = 'avatar';
  img.src = typeof value === 'string' && value.startsWith('data:image/jpeg;base64,')
    ? value : value === 'female' ? defaults.female : defaults.male;
  return img;
}

export async function resize(file, size = 128) {
  if (!['image/jpeg', 'image/png', 'image/webp'].includes(file.type) || file.size > 5242880)
    throw Error('Choose a JPEG, PNG or WebP photo up to 5 MB.');
  const bitmap = await createImageBitmap(file);
  const canvas = document.createElement('canvas');
  canvas.width = canvas.height = size;
  const ctx = canvas.getContext('2d');
  ctx.fillStyle = 'white';
  ctx.fillRect(0, 0, 128, 128);
  const side = Math.min(bitmap.width, bitmap.height);
  ctx.drawImage(bitmap, (bitmap.width-side)/2, (bitmap.height-side)/2, side, side, 0, 0, size, size);
  bitmap.close();
  return canvas.toDataURL('image/jpeg', 0.8);
}

export function setupPicker(form) {
  const box = node('div', '', 'avatarPicker');
  const preview = node('div', '', 'portraitPreview');
  const file = document.createElement('input');
  file.type = 'file';
  file.accept = 'image/jpeg,image/png,image/webp';
  const label = node('label', 'Upload photo');
  label.append(file);
  box.append(preview);
  const save = form.querySelector('button');
  let version = 0;
  function select(value) {
    version++;
    save.disabled = false;
    file.value = '';
    box.dataset.avatar = value || 'male';
    preview.replaceChildren(avatarImage(value));
    for (const b of box.querySelectorAll('button'))
      b.setAttribute('aria-pressed', String(b.value === box.dataset.avatar));
  }
  for (const key of ['male', 'female']) {
    const b = node('button', '', 'quiet');
    b.type = 'button';
    b.value = key;
    b.append(avatarImage(key), key === 'male' ? 'Male' : 'Female');
    b.onclick = () => select(key);
    box.append(b);
  }
  file.onchange = run(async () => {
    if (!file.files.length) return;
    const ticket = ++version;
    save.disabled = true;
    try {
      const photo = await resize(file.files[0]);
      if (ticket === version) select(photo);
    } finally {
      if (ticket === version) save.disabled = false;
    }
  });
  box.append(label);
  form.querySelector('h2').after(box);
  form.addEventListener('reset', () => select('male'));
  select('male');
  return select;
}

export function setupProfile() {
  const photo = $('portrait'), passwords = $('passwordChange');
  const select = setupPicker(photo);
  const result = (form, text) => (form.querySelector('[role=status]').textContent = text);
  photo.onsubmit = run(async () => {
    const avatar = photo.querySelector('.avatarPicker').dataset.avatar;
    await request('/profile', 'PUT', { avatar });
    state.staffUser.avatar = avatar;
    $('identity').querySelector('img').replaceWith(avatarImage(avatar));
    result(photo, 'Profile photo saved.');
  });
  passwords.onsubmit = run(async () => {
    const { currentPassword, newPassword, confirm } = Object.fromEntries(new FormData(passwords));
    if (newPassword !== confirm) throw Error('The new passwords do not match.');
    await request('/password', 'PUT', { currentPassword, newPassword });
    passwords.reset();
    result(passwords, 'Password changed. Other sessions signed out.');
  });
  return () => {
    result(photo, '');
    result(passwords, '');
    select(state.staffUser.avatar);
  };
}
