'use strict';
/* Puts the files for the SD card together: the owner's own firmware in, a ZIP for the card out. Everything happens in memory, nothing is sent anywhere. */
const CLUSTER = '2G0920790B';
const sameCluster = (text) => text.toUpperCase().replace(/[^0-9A-Z]/g, '') === CLUSTER;
class CardError extends Error { constructor(code, detail) { super(detail || code); this.code = code; } }

/* Reads the wanted files out of a tar.gz stream and stops as soon as it has them all. */
async function filesFromArchive(file, wanted, progress) {
  const found = new Map();
  let done = 0;
  const counted = file.stream().pipeThrough(new TransformStream({ transform(part, out) { done += part.length; progress(done / file.size); out.enqueue(part); } }));
  const reader = counted.pipeThrough(new DecompressionStream('gzip')).getReader();
  let rest = new Uint8Array(0);
  const take = async (n, keep) => {
    const out = keep ? new Buffer(n) : null;
    let have = 0;
    while (have < n) {
      if (!rest.length) { const next = await reader.read(); if (next.done) return have === 0 ? null : Promise.reject(new CardError('archive')); rest = next.value; continue; }
      const k = Math.min(rest.length, n - have);
      if (out) out.set(rest.subarray(0, k), have);
      rest = rest.subarray(k); have += k;
    }
    return out || true;
  };
  const text = (b, p, n) => { const s = b.subarray(p, p + n).toString('latin1'); const e = s.indexOf('\0'); return e < 0 ? s : s.slice(0, e); };
  try {
    while (found.size < wanted.size) {
      const head = await take(512, true);
      if (!head || head.every((v) => v === 0)) break;
      if (text(head, 257, 5) !== 'ustar') throw new CardError('archive');
      const prefix = text(head, 345, 155), name = `${prefix ? `${prefix}/` : ''}${text(head, 0, 100)}`.replace(/^\.\//, ''), size = parseInt(text(head, 124, 12).trim() || '0', 8);
      if (!(size >= 0)) throw new CardError('archive');
      const keep = wanted.has(name) && size < 64 * 1024 * 1024;
      const data = size ? await take(size, keep) : null;
      if (size && !data) throw new CardError('archive');
      if (keep) found.set(name, data);
      if (size % 512) await take(512 - size % 512, false);
    }
  } catch (error) { throw error instanceof CardError ? error : new CardError('archive', error.message); } finally { reader.cancel().catch(() => {}); }
  return found;
}

/* A plain ZIP without compression. */
function zip(files) {
  const { crc32 } = requireModule('tools/crc-neutral.cjs');
  const parts = [], table = [];
  let at = 0;
  const now = new Date(), time = now.getHours() << 11 | now.getMinutes() << 5 | now.getSeconds() >> 1, date = (now.getFullYear() - 1980) << 9 | (now.getMonth() + 1) << 5 | now.getDate();
  for (const [name, data] of files) {
    const n = Buffer.from(name), crc = crc32(data), head = new DataView(new ArrayBuffer(30)), entry = new DataView(new ArrayBuffer(46));
    head.setUint32(0, 0x04034b50, true); head.setUint16(4, 20, true); head.setUint16(6, 0x800, true); head.setUint16(10, time, true); head.setUint16(12, date, true);
    head.setUint32(14, crc, true); head.setUint32(18, data.length, true); head.setUint32(22, data.length, true); head.setUint16(26, n.length, true);
    entry.setUint32(0, 0x02014b50, true); entry.setUint16(4, 20, true); entry.setUint16(6, 20, true); entry.setUint16(8, 0x800, true); entry.setUint16(12, time, true); entry.setUint16(14, date, true);
    entry.setUint32(16, crc, true); entry.setUint32(20, data.length, true); entry.setUint32(24, data.length, true); entry.setUint16(28, n.length, true); entry.setUint32(42, at, true);
    parts.push(new Uint8Array(head.buffer), n, data); table.push(new Uint8Array(entry.buffer), n); at += 30 + n.length + data.length;
  }
  const size = table.reduce((s, b) => s + b.length, 0), end = new DataView(new ArrayBuffer(22));
  end.setUint32(0, 0x06054b50, true); end.setUint16(8, files.length, true); end.setUint16(10, files.length, true); end.setUint32(12, size, true); end.setUint32(16, at, true);
  return new Blob([...parts, ...table, new Uint8Array(end.buffer)], { type: 'application/zip' });
}

/* extbin, stdf: the two files of the firmware (File or Blob). Returns the list [name, data] of the files for the card. */
async function makeCard(extbin, stdf, cluster, progress = () => {}) {
  if (!sameCluster(cluster)) throw new CardError('cluster');
  disk.clear();
  for (const [name, data] of Object.entries(ASSETS)) disk.set(`/${name}`, Uint8Array.fromBase64 ? Buffer.from(Uint8Array.fromBase64(data)) : Buffer.from(atob(data), 'latin1'));
  const target = JSON.parse(disk.get('/target.json').toString()), fs = nodeModules['node:fs'], stage = requireModule('tools/build-stage.cjs');
  const same = (data, want) => data && data.length === want.bytes && S256(data) === want.sha256;
  const image = Buffer.from(new Uint8Array(await stdf.arrayBuffer()));
  if (!same(image, target.systemImages.stdf)) throw new CardError('stdf');
  const inputs = ['cfg/iap2.cfg', 'hmi/HMI/runHMI.sh', 'hmi/HMI/config/bundles.properties', 'bin/MediaHandler', 'usr/bin/mm-ipod', 'bin/NavigationServer'].map((n) => `extbin/apps.tmp/${n}`);
  const found = await filesFromArchive(extbin, new Set(inputs), progress);
  for (const name of inputs) if (!same(found.get(name), target.requiredEntries.find((e) => e.path === name))) throw new CardError('extbin', name);
  for (const [name, data] of found) disk.set(`/fw/${name}`, data);
  disk.set('/fw/STDF.bin', image);
  stage.build({ target, firmwareRoot: '/fw/extbin/apps.tmp', stdf: '/fw/STDF.bin', nativeDir: '/payload', hmiJar: '/payload/mst2-eu-rgi-hmi.jar', output: '/card/mod', startPath: 'kette' });
  // copies of the four original files, for an uninstall without the backup (they come from the owner's own firmware)
  for (const name of inputs.slice(0, 3)) fs.writeFileSync(`/card/mod/stock/${name.split('/').pop()}`, found.get(name));
  const marker = Buffer.from('##  core managers\n'), want = target.systemImages.stdf.procmanCore;
  for (let p = image.indexOf(marker); p >= 0; p = image.indexOf(marker, p + 1)) { const data = Buffer.from(image.subarray(p, image.indexOf(0xff, p))); if (same(data, want)) { fs.writeFileSync('/card/mod/stock/procman_core.cfg', data); break; } }
  for (const [name, data] of [...disk]) if (name.startsWith('/root/')) disk.set(`/card/${name.slice(6)}`, data);
  return [...disk].filter(([name]) => name.startsWith('/card/')).map(([name, data]) => [name.slice(6), data]).sort((a, b) => (a[0] < b[0] ? -1 : 1));
}
