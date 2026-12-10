// sound.js -- the PC-speaker sound effects (sfx.c), via WebAudio.
//
// sfx.c drives the speaker with tone(freq, ticks); ticks are ~1/18.2 s BIOS
// ticks. Here each tone is a short square-wave beep, scheduled back-to-back so
// multi-tone effects play as sequences. The AudioContext is created lazily on
// the first user gesture (enable()), so importing this module is side-effect
// free and safe under node (where there is no AudioContext: every call no-ops).

let ctx = null;
let when = 0;                       // next free scheduling time
const TICK = 0.055;                 // seconds per BIOS tick (~18.2 Hz)

export function enable() {
  if (ctx) return;
  try {
    const AC = (typeof window !== 'undefined') && (window.AudioContext || window.webkitAudioContext);
    if (AC) ctx = new AC();
  } catch { /* no audio available */ }
}

// tone(freq Hz, duration in BIOS ticks). A 0-tick tone is a short click.
function tone(freq, ticks) {
  if (!ctx) return;
  if (ctx.state === 'suspended') ctx.resume();
  const t0 = Math.max(ctx.currentTime, when);
  const dur = Math.max(0.012, ticks * TICK);
  const osc = ctx.createOscillator();
  const g = ctx.createGain();
  osc.type = 'square';
  osc.frequency.value = Math.max(20, Math.min(freq, 8000));
  g.gain.value = 0.05;
  osc.connect(g); g.connect(ctx.destination);
  osc.start(t0); osc.stop(t0 + dur);
  when = t0 + dur;
}
const trunc = Math.trunc;

// Each effect ported tone-for-tone from sfx.c.
export function sfx_warble() { tone(440, 1); tone(220, 1); tone(440, 1); tone(220, 1); }
export function sfx_fanfare() { tone(440, 6); tone(586, 18); }
export function sfx_trill() { tone(3000, 1); tone(2000, 1); tone(3000, 1); }
export function sfx_growl() { for (let i = 0; i < 10; i++) tone(trunc(1305480 / (i * i * 15 + 7913)), trunc(i / 2) + 1); }
export function sfx_call() { tone(586, 1); tone(879, 6); tone(586, 1); tone(879, 9); }
export function sfx_steps() { for (let i = 0; i < 5; i++) tone(trunc(1305480 / (50 * i + 742)), 2); }
export function sfx_blip() { for (let f = 2000; f < 2500; f += 400) tone(f, 1); }
export function sfx_zap() { tone(3518, 2); for (let i = 1; i < 10; i++) tone(trunc(1305480 / (i * i * 50 + 371)), 0); }
export function sfx_ping() { tone(879, 4); }
export function sfx_high_ping() { tone(1759, 3); }
export function buzz(n = 1) { for (let i = 0; i < n; i++) { tone(440, 2); tone(220, 2); } }
export function sfx_double_buzz() { buzz(2); }
