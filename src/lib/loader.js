// Loads the original game files, either from /game/ (served by Vite from the
// local, git-ignored game folder) or from files the user drops on the page.

export const GAME_FILES = [
  'RFTS.EXE', 'SETUP.EXE', 'EGA.PCX', 'CGA.PCX', 'HGC.PCX', 'HGC.FNT',
  'RFTS.INI', 'README.DOC', 'README1.DOC', 'README2.DOC', 'README3.DOC',
  'README.BAT', 'SOUND.BAT',
];
export const REQUIRED = ['RFTS.EXE'];

export async function loadFromServer(base = 'game/') {
  const files = new Map();
  await Promise.all(GAME_FILES.map(async (name) => {
    try {
      const r = await fetch(base + name);
      if (!r.ok) return;
      const buf = new Uint8Array(await r.arrayBuffer());
      // Vite's SPA fallback answers unknown paths with index HTML; reject that.
      if (buf.length > 15 && String.fromCharCode(...buf.subarray(0, 15)).toLowerCase().startsWith('<!doctype')) return;
      files.set(name, buf);
    } catch { /* missing */ }
  }));
  return files;
}

async function readEntry(entry, out) {
  if (entry.isFile) {
    const file = await new Promise((res, rej) => entry.file(res, rej));
    out.push(file);
  } else if (entry.isDirectory) {
    const reader = entry.createReader();
    let batch;
    do {
      batch = await new Promise((res, rej) => reader.readEntries(res, rej));
      for (const e of batch) await readEntry(e, out);
    } while (batch.length);
  }
}

/** Accepts a DataTransfer (drop) or FileList (input). Folders are walked. */
export async function loadFromDrop(source) {
  const list = [];
  if (source.items) {
    const entries = [...source.items].map((i) => i.webkitGetAsEntry?.()).filter(Boolean);
    for (const e of entries) await readEntry(e, list);
  } else {
    list.push(...source);
  }
  const files = new Map();
  for (const f of list) {
    const name = f.name.toUpperCase();
    if (GAME_FILES.includes(name)) files.set(name, new Uint8Array(await f.arrayBuffer()));
  }
  return files;
}
