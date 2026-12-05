const CACHE='erim-strike-v1';
const ASSETS=['./','index.html','style.css','app.js','engine.js','engine.wasm','manifest.webmanifest','icons/icon.svg','icons/rust-map.svg','icons/icon-192.png','icons/icon-512.png','fonts/7cHqv4kjgoGqM7E3q-0c4A.ttf','fonts/7cHqv4kjgoGqM7E30-8c4A.ttf','fonts/7cHqv4kjgoGqM7E3t-4c4A.ttf','fonts/HTxwL3I-JCGChYJ8VI-L6OO_au7B47b1_3E.ttf','fonts/7cHpv4kjgoGqM7EPCw.ttf'];
self.addEventListener('install',event=>{event.waitUntil(caches.open(CACHE).then(cache=>cache.addAll(ASSETS)).then(()=>self.skipWaiting()));});
self.addEventListener('activate',event=>{event.waitUntil(caches.keys().then(keys=>Promise.all(keys.filter(key=>key.startsWith('erim-strike-')&&key!==CACHE).map(key=>caches.delete(key)))).then(()=>self.clients.claim()));});
self.addEventListener('fetch',event=>{if(event.request.method!=='GET'||new URL(event.request.url).origin!==self.location.origin)return;event.respondWith(caches.match(event.request).then(cached=>cached||fetch(event.request)));});
