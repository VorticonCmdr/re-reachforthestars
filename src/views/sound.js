import { h, s, segmented, toggle, button, icon, download, fmtHex } from '../ui.js';
import { schedule, play, stop, now, renderWav, noteName, TIMING } from '../lib/speaker.js';
import { SFX, SILENT_SFX, TICK_MS } from '../lib/rfts.js';

const FMIN = 120, FMAX = 4200;
const fy = (hz, H) => H - ((Math.log2(hz) - Math.log2(FMIN)) / (Math.log2(FMAX) - Math.log2(FMIN))) * H;

function audioOpts(prefs) {
  return { speaker: prefs.get('snd.speaker', true), volume: prefs.get('snd.volume', 0.3), timing: prefs.get('snd.timing', 'nominal') };
}

/** Piano-roll SVG with an optional playhead. */
function pianoRoll(sched, { width = 720, height = 220, axes = true, minMs = 0 } = {}) {
  const padL = axes ? 54 : 4, padB = axes ? 22 : 4, padT = 8, padR = 8;
  const W = width - padL - padR, H = height - padT - padB;
  const total = Math.max(sched.total, minMs, 1);
  const tx = (ms) => padL + (ms / total) * W;
  const svg = s('svg', { viewBox: `0 0 ${width} ${height}`, class: 'roll', preserveAspectRatio: 'none', role: 'img', 'aria-label': 'Tone timeline' });
  const g = s('g', {});
  if (axes) {
    for (const hz of [125, 250, 500, 1000, 2000, 4000]) {
      const y = padT + fy(hz, H);
      g.append(s('line', { x1: padL, x2: width - padR, y1: y, y2: y, class: 'roll-grid' }));
      g.append(s('text', { x: padL - 8, y: y + 4, class: 'roll-label', 'text-anchor': 'end' }, hz >= 1000 ? `${hz / 1000}k` : hz));
    }
    // BIOS tick grid
    for (let t = 0, i = 0; t <= total + 0.01; t += TICK_MS, i++) {
      g.append(s('line', { x1: tx(t), x2: tx(t), y1: padT, y2: padT + H, class: i % 5 ? 'roll-tick' : 'roll-tick major' }));
    }
    const step = total > 1500 ? 500 : total > 600 ? 200 : 100;
    for (let t = 0; t <= total; t += step) g.append(s('text', { x: tx(t), y: height - 6, class: 'roll-label', 'text-anchor': 'middle' }, `${t} ms`));
  }
  sched.segs.forEach((sg, i) => {
    const x = tx(sg.start), w = Math.max(2, tx(sg.start + sg.dur) - x);
    const y = padT + fy(sg.hz, H);
    g.append(s('rect', { x, y: y - 4, width: w, height: 8, rx: 2, class: 'roll-note', 'data-i': i },
      s('title', {}, `${Math.round(sg.hz)} Hz · ${noteName(sg.hz).name} · ${sg.ticks} tick${sg.ticks === 1 ? '' : 's'} (${sg.dur.toFixed(1)} ms)`)));
  });
  const head = s('line', { x1: padL, x2: padL, y1: padT, y2: padT + H, class: 'roll-head', style: 'display:none' });
  svg.append(g, head);
  let raf = 0;
  svg.animate = (handle) => {
    cancelAnimationFrame(raf);
    const notes = [...svg.querySelectorAll('.roll-note')];
    const step = () => {
      const ms = (now() - handle.t0) * 1000;
      if (ms > sched.total + 30) { head.style.display = 'none'; notes.forEach((n) => n.classList.remove('on')); return; }
      head.style.display = ms >= 0 ? '' : 'none';
      head.setAttribute('x1', tx(Math.max(0, ms))); head.setAttribute('x2', tx(Math.max(0, ms)));
      sched.segs.forEach((sg, i) => notes[i]?.classList.toggle('on', ms >= sg.start && ms < sg.start + sg.dur));
      raf = requestAnimationFrame(step);
    };
    raf = requestAnimationFrame(step);
  };
  svg.stopAnim = () => { cancelAnimationFrame(raf); head.style.display = 'none'; };
  return svg;
}

function audioToolbar(app, onChange, extra = []) {
  const p = app.prefs;
  const vol = h('input', { type: 'range', min: 0, max: 1, step: 0.01, value: p.get('snd.volume', 0.3), 'aria-label': 'Volume',
    oninput: (e) => { p.set('snd.volume', +e.target.value); } });
  return [
    h('div', { class: 'tb-group' },
      segmented(Object.entries(TIMING).map(([k, v]) => ({ value: k, label: v.label, title: v.hint })), p.get('snd.timing', 'nominal'),
        (v) => { p.set('snd.timing', v); onChange(); }, { label: 'Timing' }),
      toggle('Speaker cone', p.get('snd.speaker', true), (v) => { p.set('snd.speaker', v); }, { title: 'Filter the square wave the way a small PC speaker does' }),
    ),
    h('label', { class: 'ctl vol' }, icon('sound'), vol),
    ...extra,
  ];
}

// ---------------------------------------------------------------- single SFX
export function mountSfx({ stageEl, toolbarEl, app, asset }) {
  const fx = asset.data.sfx;
  const st = { repeat: 1, handle: null };
  let sched, roll;

  const playBtn = h('button', { type: 'button', class: 'play-big', title: 'Play (Space)', onclick: () => toggle_() }, icon('play', 22));
  const durEl = h('span', {});
  const rollWrap = h('div', { class: 'roll-wrap' });
  const tableWrap = h('div', {});

  function compute() {
    sched = schedule(fx.tones, { timing: app.prefs.get('snd.timing', 'nominal'), repeat: st.repeat });
    roll = pianoRoll(sched, { width: 900, height: 260 });
    rollWrap.replaceChildren(roll);
    durEl.textContent = `${sched.segs.length} tone${sched.segs.length > 1 ? 's' : ''} · ${sched.total.toFixed(0)} ms`;
    tableWrap.replaceChildren(h('table', { class: 'data-table' },
      h('thead', {}, h('tr', {}, ['#', 'Requested', 'PIT divisor', 'Actual', 'Note', 'Ticks', 'ms'].map((t) => h('th', {}, t)))),
      h('tbody', {}, sched.segs.map((sg, i) => {
        const nn = noteName(sg.hz);
        return h('tr', {},
          h('td', { class: 'muted' }, i + 1), h('td', {}, `${sg.requested} Hz`), h('td', { class: 'mono' }, `${sg.divisor} (0x${fmtHex(sg.divisor)})`),
          h('td', {}, `${sg.hz.toFixed(1)} Hz`), h('td', {}, nn.name, h('span', { class: 'muted' }, ` ${nn.cents >= 0 ? '+' : ''}${nn.cents}¢`)),
          h('td', {}, sg.ticks), h('td', {}, sg.dur.toFixed(1)));
      }))));
  }

  function toggle_() {
    if (st.handle) { stop(); return; }
    const opts = audioOpts(app.prefs);
    compute();
    st.handle = play(sched.segs, { ...opts, onEnd: () => { st.handle = null; playBtn.replaceChildren(icon('play', 22)); playBtn.classList.remove('playing'); roll.stopAnim(); } });
    playBtn.replaceChildren(icon('stop', 20)); playBtn.classList.add('playing');
    roll.animate(st.handle);
  }

  const extra = [];
  if (fx.repeatable) {
    extra.push(h('div', { class: 'tb-group' }, segmented([1, 2, 5].map((n) => ({ value: String(n), label: `n = ${n}` })), '1', (v) => { st.repeat = +v; compute(); }, { label: 'buzz(n)' })));
  }
  toolbarEl.append(...audioToolbar(app, compute, extra), h('div', { class: 'tb-spacer' }),
    button([icon('download'), 'WAV'], async () => download(await renderWav(sched.segs, audioOpts(app.prefs)), `rfts-${fx.id}-${fx.name.toLowerCase().replace(/\W+/g, '-')}.wav`), { title: 'Render this effect to a WAV file' }));

  stageEl.append(h('div', { class: 'page sound-page' },
    h('div', { class: 'sfx-hero' }, playBtn, h('div', {},
      h('div', { class: 'eyebrow' }, `PC speaker · ${fx.addr}`), h('h2', {}, fx.name), h('div', { class: 'muted' }, durEl, ` · called from ${fx.calls} site${fx.calls > 1 ? 's' : ''}`))),
    h('div', { class: 'card' }, rollWrap),
    h('p', { class: 'lede' }, fx.note),
    h('div', { class: 'card' }, tableWrap),
  ));
  compute();

  app.inspector([
    { title: 'Effect', rows: [['Entry', fx.addr], ['Image offset', `0x${fmtHex(0x12a10 + parseInt(fx.addr.slice(5), 16), 5)}`], ['Call sites', fx.calls], ['Tones', fx.tones.length]] },
    { title: 'How it plays', body: h('p', { class: 'note' },
      'Each tone sets PIT channel 2 to 1193180 / f, turns the speaker on through port 61h, then waits for n BIOS timer ticks (18.2 per second) before turning it off. Durations are therefore quantised to 54.9 ms, and the first tone of each effect is cut short by a random amount, because it ends at the next timer tick.') },
    { title: 'Global switch', body: h('p', { class: 'note' }, 'Every tone checks the word at DGROUP:2998 (probably the SETUP “Sound” option) before it switches the speaker on. With sound off, the effects still take the same time; they are just silent.') },
  ]);

  return {
    destroy: () => { stop(); roll?.stopAnim(); },
    onKey: (e) => { if (e.key === ' ') { toggle_(); return true; } return false; },
  };
}

// ---------------------------------------------------------------- soundboard
export function mountSoundboard({ stageEl, toolbarEl, app }) {
  let sel = 0;
  const cards = [];
  let playing = null;

  function playCard(i) {
    const fx = SFX[i];
    const opts = audioOpts(app.prefs);
    const sched = schedule(fx.tones, { timing: opts.timing });
    cards.forEach((c) => c.el.classList.remove('playing'));
    const c = cards[i];
    c.el.classList.add('playing');
    const roll = pianoRoll(sched, { width: 260, height: 70, axes: false, minMs: 1100 });
    c.rollWrap.replaceChildren(roll);
    playing = play(sched.segs, { ...opts, onEnd: () => c.el.classList.remove('playing') });
    roll.animate(playing);
    select_(i);
  }
  function select_(i) {
    sel = i;
    cards.forEach((c, k) => c.el.classList.toggle('selected', k === i));
    cards[i].el.focus({ preventScroll: false });
  }

  const grid = h('div', { class: 'sfx-grid' }, SFX.map((fx, i) => {
    const sched = schedule(fx.tones, { timing: 'nominal' });
    const rollWrap = h('div', { class: 'mini-roll' }, pianoRoll(sched, { width: 260, height: 70, axes: false, minMs: 1100 }));
    const el = h('div', { class: 'sfx-card', tabindex: '0', role: 'button', 'aria-label': `Play ${fx.name}`,
      onclick: () => playCard(i),
      ondblclick: () => app.navigate(fx.id),
    },
      h('div', { class: 'sfx-card-head' },
        h('span', { class: 'sfx-num' }, i < 9 ? i + 1 : i === 9 ? 0 : ''),
        h('div', { class: 'grow' }, h('div', { class: 'sfx-name' }, fx.name), h('div', { class: 'sfx-addr' }, `${fx.addr} · ${sched.total.toFixed(0)} ms`)),
        h('button', { type: 'button', class: 'btn icon-btn subtle', title: 'Open details', onclick: (e) => { e.stopPropagation(); app.navigate(fx.id); } }, '→')),
      rollWrap);
    cards.push({ el, rollWrap });
    return el;
  }));

  toolbarEl.append(...audioToolbar(app, () => {}), h('div', { class: 'tb-spacer' }), h('span', { class: 'muted small' }, 'Keys 1–9, 0 play · ←/→ select · Space replays · Enter opens'));
  stageEl.append(h('div', { class: 'page' },
    h('div', { class: 'page-head' }, h('div', { class: 'eyebrow' }, 'Sound'), h('h2', {}, 'PC speaker sound board'),
      h('p', { class: 'lede' }, 'Reach for the Stars has no music and no digitised sound. Every sound effect is a short run of square-wave tones on the PC speaker, written as plain C calls in a single code segment (12A1). All 12 effects that make a sound are reconstructed below from their machine code.')),
    grid,
    h('div', { class: 'card muted-card' }, h('strong', {}, `${SILENT_SFX.length} silent stubs. `),
      'The same segment also holds empty functions, and the game calls them at real events: ', h('span', { class: 'mono' }, SILENT_SFX.map((a) => `12A1:${a}`).join('  ')),
      '. These look like sound hooks that were never filled in. One of them (12A1:032E) is called from 10 places.'),
  ));

  app.inspector([
    { title: 'Sound hardware', rows: [['Device', 'PC speaker (PIT ch. 2)'], ['Waveform', 'Square, 1 bit'], ['Clock', '1 193 180 Hz'], ['Time base', 'BIOS tick, 54.9 ms'], ['Effects', `${SFX.length} audible + ${SILENT_SFX.length} stubs`]] },
    { title: 'Tip', body: h('p', { class: 'note' }, 'Switch Timing to “Tick-aligned” to hear the jitter of the original: the first tone of each effect is a different length every time.') },
  ]);

  return {
    destroy: () => stop(),
    onKey: (e) => {
      if (/^[0-9]$/.test(e.key)) { const i = e.key === '0' ? 9 : +e.key - 1; if (SFX[i]) playCard(i); return true; }
      if (e.key === ' ') { playCard(sel); return true; }
      if (e.key === 'ArrowRight') { select_(Math.min(SFX.length - 1, sel + 1)); return true; }
      if (e.key === 'ArrowLeft') { select_(Math.max(0, sel - 1)); return true; }
      if (e.key === 'Enter') { app.navigate(SFX[sel].id); return true; }
      return false;
    },
  };
}
