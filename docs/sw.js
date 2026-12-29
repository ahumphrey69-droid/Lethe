// Keeps a complete copy of the game on the device so it opens without a connection.
const VERSION = '8d3c7d231d', CACHE = 'lethe-' + VERSION;
// The recording does not change with the version, so an update does not fetch it again. A new recording gets a new name.
const TUNES = 'lethe.tunes', TUNE = 'music/crossing-1.mp3';
const FILES = ['./', 'brogue.js?v=' + VERSION, 'game.js?v=' + VERSION, 'view.js?v=' + VERSION, ...['title', 'sidebar', 'sheet', 'avatar', 'fx', 'sound', 'music'].map(n => n + '.js?v=' + VERSION), 'controls.js?v=' + VERSION, 'brogue.wasm?v=' + VERSION, 'tiles.png?v=' + VERSION,
  ...['wall', ...Array.from({ length: 13 }, (_, k) => k - 1).flatMap(k => ['a' + k, 'n' + k, 'm' + k]), ...Array.from({ length: 12 }, (_, k) => 'ia' + k), ...Array.from({ length: 26 }, (_, k) => ['w' + k, 'iw' + k]).flat(), ...Array.from({ length: 7 }, (_, k) => ['k' + k + 'b', 'k' + k + 'f', 'ik' + k]).flat()].map(n => 'doll/' + n + '.webp?v=' + VERSION),
  ...['cave', 'cave-tall', 'name', 'face', 'top', 'low', 'boat', 'boat-lit'].map(n => 'title/' + n + '.webp?v=' + VERSION),
  'manifest.webmanifest', 'icon-river-180.png', 'icon-river-192.png', 'icon-river-512.png'];

addEventListener('install', e => e.waitUntil((async () => {
  const cache = await caches.open(CACHE);
  try { const kept = await caches.open(TUNES); if (!await kept.match(TUNE)) await kept.add(TUNE); } catch {}        // the first tune stands in for it
  await cache.addAll(FILES.map(f => new Request(f, { cache: 'reload' })));   // all or nothing
  await skipWaiting();
})()));

addEventListener('activate', e => e.waitUntil((async () => {
  for (const name of await caches.keys()) if (name.startsWith('lethe-') && name !== CACHE) await caches.delete(name);
  const kept = await caches.open(TUNES); for (const old of await kept.keys()) if (!old.url.endsWith(TUNE)) await kept.delete(old);
  await clients.claim();
})()));

// The page itself comes from the network when there is one, so updates show at once.
// Everything it loads carries a version number and can safely come from the stored copy.
addEventListener('fetch', e => {
  if (new URL(e.request.url).origin !== location.origin) return;
  if (e.request.url.endsWith('/old/ready')) { e.respondWith(new Response('yes')); return; }
  if (/\/old\/\d+\//.test(e.request.url)) { e.respondWith(earlier(e.request)); return; }
  if (e.request.method !== 'GET') return;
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
// An earlier build, for a run that began with it: kept from the first time it is opened.
async function earlier(request) {
  const kept = await caches.open('lethe.old'), have = await kept.match(request.url, { ignoreSearch: true });
  if (have) return request.method === 'HEAD' ? new Response(null, { status: 200 }) : have;
  const got = await fetch(request);
  if (got.ok && request.method === 'GET') await kept.put(request.url, got.clone());
  return got;
}
async function stored(request) {
  const have = await caches.match(request);
  if (have) return have;
  const got = await fetch(request);
  return got;
}
