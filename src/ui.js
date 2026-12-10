// Tiny DOM helpers and shared controls.

export function h(tag, attrs = {}, ...children) {
  const el = document.createElement(tag);
  for (const [k, v] of Object.entries(attrs || {})) {
    if (v == null || v === false) continue;
    if (k === 'class') el.className = v;
    else if (k === 'style' && typeof v === 'object') Object.assign(el.style, v);
    else if (k.startsWith('on') && typeof v === 'function') el.addEventListener(k.slice(2).toLowerCase(), v);
    else if (k === 'html') el.innerHTML = v;
    else el.setAttribute(k, v === true ? '' : v);
  }
  for (const c of children.flat(Infinity)) {
    if (c == null || c === false) continue;
    el.append(c instanceof Node ? c : document.createTextNode(String(c)));
  }
  return el;
}

export const svgNS = 'http://www.w3.org/2000/svg';
export function s(tag, attrs = {}, ...children) {
  const el = document.createElementNS(svgNS, tag);
  for (const [k, v] of Object.entries(attrs || {})) {
    if (v == null || v === false) continue;
    if (k.startsWith('on') && typeof v === 'function') el.addEventListener(k.slice(2).toLowerCase(), v);
    else el.setAttribute(k, v);
  }
  for (const c of children.flat(Infinity)) if (c != null && c !== false) el.append(c instanceof Node ? c : document.createTextNode(String(c)));
  return el;
}

/** Segmented control. options: [{value, label, title}] */
export function segmented(options, value, onChange, { label } = {}) {
  const wrap = h('div', { class: 'seg', role: 'radiogroup', 'aria-label': label || '' });
  const btns = options.map((o) => {
    const b = h('button', {
      type: 'button', role: 'radio', title: o.title || '', 'aria-checked': String(o.value === value),
      onclick: () => { set(o.value); onChange(o.value); },
    }, o.label);
    b.dataset.value = o.value;
    return b;
  });
  function set(v) { btns.forEach((b) => b.setAttribute('aria-checked', String(b.dataset.value === String(v)))); }
  wrap.append(...btns);
  wrap.set = set;
  return label ? h('div', { class: 'ctl' }, h('span', { class: 'ctl-label' }, label), wrap) : wrap;
}

export function toggle(labelText, checked, onChange, { title, hotkey } = {}) {
  const input = h('input', { type: 'checkbox' });
  input.checked = !!checked;
  input.addEventListener('change', () => onChange(input.checked));
  const el = h('label', { class: 'toggle', title: title || '' }, input, h('span', { class: 'toggle-track' }, h('span', { class: 'toggle-thumb' })), h('span', {}, labelText), hotkey ? kbd(hotkey) : null);
  el.input = input;
  return el;
}

export function select(options, value, onChange, { label } = {}) {
  const sel = h('select', { onchange: (e) => onChange(e.target.value) },
    options.map((o) => h('option', { value: o.value, selected: o.value === value ? true : null }, o.label)));
  return label ? h('label', { class: 'ctl' }, h('span', { class: 'ctl-label' }, label), sel) : sel;
}

export function button(content, onClick, { title, variant = '', hotkey } = {}) {
  return h('button', { type: 'button', class: `btn ${variant}`, title: title || '', onclick: onClick }, content, hotkey ? kbd(hotkey) : null);
}

export function kbd(k) { return h('kbd', {}, k); }

export function icon(name, size = 16) {
  const paths = {
    image: 'M3 4h18v16H3z M3 16l5-5 4 4 3-3 6 6 M15 9.5a1.5 1.5 0 1 0 0-.01',
    font: 'M4 20L10 4h2l6 16 M6.5 14h9',
    sound: 'M4 9h4l5-4v14l-5-4H4z M16 8.5a5 5 0 0 1 0 7 M18.5 6a8.5 8.5 0 0 1 0 12',
    map: 'M12 2l2.4 6.9H21l-5.5 4.2 2.1 6.9L12 15.8 6.4 20l2.1-6.9L3 8.9h6.6z',
    text: 'M5 4h14 M5 9h14 M5 14h10 M5 19h7',
    data: 'M4 6c0-1.7 3.6-3 8-3s8 1.3 8 3-3.6 3-8 3-8-1.3-8-3z M4 6v12c0 1.7 3.6 3 8 3s8-1.3 8-3V6 M4 12c0 1.7 3.6 3 8 3s8-1.3 8-3',
    chip: 'M7 7h10v10H7z M9 3v4 M15 3v4 M9 17v4 M15 17v4 M3 9h4 M3 15h4 M17 9h4 M17 15h4',
    home: 'M3 11l9-8 9 8 M5 10v10h14V10',
    play: 'M7 4l13 8-13 8z',
    stop: 'M6 6h12v12H6z',
    download: 'M12 4v11 M7 10l5 5 5-5 M5 20h14',
    search: 'M11 4a7 7 0 1 0 0 14 7 7 0 0 0 0-14z M16.5 16.5L21 21',
    panel: 'M3 4h18v16H3z M15 4v16',
    help: 'M12 21a9 9 0 1 0 0-18 9 9 0 0 0 0 18z M9.5 9a2.5 2.5 0 1 1 3.5 2.3c-.6.3-1 .9-1 1.6V14 M12 17.5v.01',
    fit: 'M4 9V4h5 M20 9V4h-5 M4 15v5h5 M20 15v5h-5',
    plus: 'M12 5v14 M5 12h14',
    minus: 'M5 12h14',
    upload: 'M12 20V9 M7 14l5-5 5 5 M5 4h14',
    star: 'M12 3l2.6 5.6 6.1.7-4.5 4.2 1.2 6-5.4-3-5.4 3 1.2-6L3.3 9.3l6.1-.7z',
  };
  const el = s('svg', { viewBox: '0 0 24 24', width: size, height: size, fill: 'none', stroke: 'currentColor', 'stroke-width': 1.75, 'stroke-linecap': 'round', 'stroke-linejoin': 'round', class: 'icon', 'aria-hidden': 'true' });
  el.append(s('path', { d: paths[name] || '' }));
  if (name === 'play' || name === 'stop') el.setAttribute('fill', 'currentColor');
  return el;
}

export function fmtHex(n, w = 4) { return n.toString(16).toUpperCase().padStart(w, '0'); }
export function fmtBytes(n) { return n < 1024 ? `${n} B` : `${(n / 1024).toFixed(n < 10240 ? 1 : 0)} KB`; }

export function download(blob, name) {
  const a = h('a', { href: URL.createObjectURL(blob), download: name });
  document.body.append(a); a.click(); a.remove();
  setTimeout(() => URL.revokeObjectURL(a.href), 4000);
}

export function canvasToBlob(canvas) { return new Promise((r) => canvas.toBlob(r, 'image/png')); }

let toastTimer;
export function toast(msg) {
  let el = document.getElementById('toast');
  if (!el) { el = h('div', { id: 'toast', role: 'status', 'aria-live': 'polite' }); document.body.append(el); }
  el.textContent = msg;
  el.classList.add('show');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.classList.remove('show'), 1800);
}
