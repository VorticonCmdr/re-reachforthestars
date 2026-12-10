import { defineConfig } from 'vite';
import fs from 'node:fs';
import path from 'node:path';

// The original game files live in ./game (git-ignored, not redistributed).
// Vite's dev server serves them from the project root automatically; this
// plugin does the same for `vite preview`, so a production build can still
// read /game/* locally. Without the folder, the viewer accepts drag-and-drop.
const GAME_DIR = path.resolve(import.meta.dirname, 'game');

function serveGameFolder() {
  const handler = (req, res, next) => {
    const url = decodeURIComponent((req.url || '').split('?')[0]);
    if (!url.startsWith('/game/')) return next();
    const file = path.resolve(GAME_DIR, url.slice('/game/'.length));
    if (!file.startsWith(GAME_DIR + path.sep) || !fs.existsSync(file) || !fs.statSync(file).isFile()) {
      res.statusCode = 404;
      return res.end();
    }
    res.setHeader('Content-Type', 'application/octet-stream');
    fs.createReadStream(file).pipe(res);
  };
  return {
    name: 'serve-game-folder',
    configurePreviewServer(server) { server.middlewares.use(handler); },
  };
}

export default defineConfig({
  base: './', // relative asset paths, so the build also works under a GitHub Pages subpath
  plugins: [serveGameFolder()],
  server: { open: '/viewer.html' },
  preview: { open: '/viewer.html' },
  build: {
    rollupOptions: {
      input: {
        viewer: path.resolve(import.meta.dirname, 'viewer.html'),
        play: path.resolve(import.meta.dirname, 'port/play.html'),
      },
    },
  },
});
