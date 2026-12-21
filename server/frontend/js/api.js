export const state = { token: '', staffUser: null, page: 'monitor' };
export async function fetchApi(path, options = {}) {
  const token = state.token;
  const res = await fetch('/api' + path, {
    ...options,
    headers: { ...options.headers, Authorization: 'Bearer ' + token },
  });
  if (token !== state.token) throw Error('The active session changed.');
  if (res.status === 401) document.dispatchEvent(new Event('sessionexpired'));
  if (!res.ok) throw Error((await res.json()).error);
  return res;
}
export async function request(path, method = 'GET', body) {
  const res = await fetchApi(path, {
    method,
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify(body),
  });
  return res.json();
}
