// PC speaker emulation: PIT channel 2 square wave, gated by port 61h.

import { TICK_MS, pitFrequency } from './rfts.js';

export const TIMING = {
  nominal: { label: 'Nominal', hint: 'Each tone lasts exactly n BIOS ticks (54.9 ms each)' },
  aligned: { label: 'Tick-aligned', hint: 'Like the real hardware: the first tone ends at the next tick boundary, so it is cut short by a random amount' },
};

const ZERO_TICK_MS = 1.6; // a 0-tick tone lasts only as long as the call overhead (~4.77 MHz XT)

/** Turn [freq, ticks] pairs into timed segments (ms). */
export function schedule(tones, { timing = 'nominal', repeat = 1, phase = Math.random() } = {}) {
  const segs = [];
  let t = 0;
  let first = true;
  for (let r = 0; r < repeat; r++) {
    for (const [f, ticks] of tones) {
      let dur = ticks === 0 ? ZERO_TICK_MS : ticks * TICK_MS;
      if (timing === 'aligned' && first && ticks > 0) dur -= phase * TICK_MS;
      if (ticks > 0) first = false;
      const pit = pitFrequency(f);
      segs.push({ start: t, dur, requested: f, hz: pit.hz, divisor: pit.divisor, ticks });
      t += dur;
    }
  }
  return { segs, total: t };
}

let ctx = null;
let current = null;

export function audioContext() {
  if (!ctx) ctx = new (window.AudioContext || window.webkitAudioContext)();
  if (ctx.state === 'suspended') ctx.resume();
  return ctx;
}

function buildChain(ac, { speaker = true, volume = 0.25 }) {
  const master = ac.createGain();
  master.gain.value = volume;
  let head = master;
  if (speaker) {
    // A 2¼" PC speaker cone: little bass, rolled-off highs, a small resonance.
    const hp = ac.createBiquadFilter(); hp.type = 'highpass'; hp.frequency.value = 180;
    const pk = ac.createBiquadFilter(); pk.type = 'peaking'; pk.frequency.value = 2600; pk.Q.value = 1.2; pk.gain.value = 5;
    const lp = ac.createBiquadFilter(); lp.type = 'lowpass'; lp.frequency.value = 7500;
    master.connect(hp); hp.connect(pk); pk.connect(lp);
    head = lp;
  }
  return { input: master, output: head };
}

function scheduleInto(ac, dest, segs, t0, opts) {
  const chain = buildChain(ac, opts);
  chain.output.connect(dest);
  const osc = ac.createOscillator();
  osc.type = 'square';
  const gate = ac.createGain();
  gate.gain.value = 0;
  osc.connect(gate); gate.connect(chain.input);
  for (const s of segs) {
    const a = t0 + s.start / 1000;
    osc.frequency.setValueAtTime(s.hz, a);
    gate.gain.setValueAtTime(1, a);
    gate.gain.setValueAtTime(0, a + s.dur / 1000);
  }
  const end = t0 + (segs.length ? (segs.at(-1).start + segs.at(-1).dur) / 1000 : 0);
  osc.start(t0);
  osc.stop(end + 0.05);
  return { osc, end };
}

/** Play a schedule. Returns a handle with { startedAt (AudioContext time), stop() }. */
export function play(segs, opts = {}) {
  stop();
  const ac = audioContext();
  const t0 = ac.currentTime + 0.03;
  const { osc, end } = scheduleInto(ac, ac.destination, segs, t0, opts);
  current = { osc, t0, end, stop: () => { try { osc.stop(); } catch { /* already stopped */ } } };
  osc.onended = () => { if (current && current.osc === osc) current = null; opts.onEnd?.(); };
  return current;
}

export function stop() {
  if (current) { current.stop(); current = null; }
}

export function now() { return ctx ? ctx.currentTime : 0; }

/** Render to a 16-bit mono WAV Blob. */
export async function renderWav(segs, opts = {}, sampleRate = 44100) {
  const total = segs.length ? segs.at(-1).start + segs.at(-1).dur : 0;
  const len = Math.ceil(((total + 120) / 1000) * sampleRate);
  const oac = new OfflineAudioContext(1, len, sampleRate);
  scheduleInto(oac, oac.destination, segs, 0.02, opts);
  const buf = await oac.startRendering();
  const data = buf.getChannelData(0);
  const out = new DataView(new ArrayBuffer(44 + data.length * 2));
  const str = (o, s) => [...s].forEach((c, i) => out.setUint8(o + i, c.charCodeAt(0)));
  str(0, 'RIFF'); out.setUint32(4, 36 + data.length * 2, true); str(8, 'WAVE');
  str(12, 'fmt '); out.setUint32(16, 16, true); out.setUint16(20, 1, true); out.setUint16(22, 1, true);
  out.setUint32(24, sampleRate, true); out.setUint32(28, sampleRate * 2, true);
  out.setUint16(32, 2, true); out.setUint16(34, 16, true);
  str(36, 'data'); out.setUint32(40, data.length * 2, true);
  for (let i = 0; i < data.length; i++) out.setInt16(44 + i * 2, Math.max(-1, Math.min(1, data[i])) * 0x7fff, true);
  return new Blob([out.buffer], { type: 'audio/wav' });
}

const NOTE_NAMES = ['C', 'C♯', 'D', 'D♯', 'E', 'F', 'F♯', 'G', 'G♯', 'A', 'A♯', 'B'];
export function noteName(hz) {
  const n = 12 * Math.log2(hz / 440) + 69;
  const r = Math.round(n);
  const cents = Math.round((n - r) * 100);
  return { name: `${NOTE_NAMES[((r % 12) + 12) % 12]}${Math.floor(r / 12) - 1}`, cents };
}
