// Keeps a complete copy of the game on the device so it opens without a connection.
const VERSION = 'dc5be6419f', CACHE = 'lethe-' + VERSION, ENGINES = 'lethe-engines';    // older engines stay, for runs begun with them
const FILES = ['./', 'brogue.js?v=' + VERSION, 'game.js?v=' + VERSION, 'view.js?v=' + VERSION, ...['sidebar', 'sheet', 'avatar', 'fx', 'sound', 'music'].map(n => n + '.js?v=' + VERSION), 'controls.js?v=' + VERSION, 'brogue.wasm?v=' + VERSION, 'tiles.png?v=' + VERSION,
  ...['wall', ...[-1, 0, 1, 2, 3, 4, 5].flatMap(k => ['a' + k, 'n' + k, 'm' + k]), ...[0, 1, 2, 3, 4, 5].map(k => 'ia' + k), ...Array.from({ length: 14 }, (_, k) => ['w' + k, 'iw' + k]).flat()].map(n => 'doll/' + n + '.webp?v=' + VERSION),
  'manifest.webmanifest', 'icon-180.png', 'icon-192.png', 'icon-512.png'];

addEventListener('install', e => e.waitUntil((async () => {
  const cache = await caches.open(CACHE);
  await cache.addAll(FILES.map(f => new Request(f, { cache: 'reload' })));   // all or nothing
  await skipWaiting();
})()));

addEventListener('activate', e => e.waitUntil((async () => {
  for (const name of await caches.keys()) if (name.startsWith('lethe-') && name !== CACHE && name !== ENGINES) await caches.delete(name);
  await clients.claim();
})()));

// The page itself comes from the network when there is one, so updates show at once.
// Everything it loads carries a version number and can safely come from the stored copy.
addEventListener('fetch', e => {
  if (e.request.method !== 'GET' || new URL(e.request.url).origin !== location.origin) return;
  e.respondWith(e.request.mode === 'navigate' ? page() : stored(e.request));
});
async function page() {
  const copy = await caches.match('./');
  try {
    const fresh = await fetch('./', { cache: 'no-store', signal: AbortSignal.timeout(copy ? 3000 : 30000) });
    if (fresh.ok || !copy) return fresh;
  } catch (error) { if (!copy) throw error; }
  return copy;
}
async function stored(request) {
  const have = await caches.match(request);
  if (have) return have;
  const got = await fetch(request);
  if (got.ok && request.url.includes('/engines/')) (await caches.open(ENGINES)).put(request, got.clone());
  return got;
}
