'use strict';
/* What tools/build-stage.cjs needs of Node.js, for a browser: Buffer, crypto (SHA-256), path and a file system that exists only in memory. */
const S256 = (() => {
  const K = new Uint32Array(64), H = new Uint32Array(8);
  let n = 0;
  for (let c = 2; n < 64; c += 1) {
    let prime = true;
    for (let i = 2; i * i <= c; i += 1) if (c % i === 0) { prime = false; break; }
    if (!prime) continue;
    const frac = (x) => ((x - Math.floor(x)) * 4294967296) >>> 0;
    if (n < 8) H[n] = frac(Math.sqrt(c));
    K[n] = frac(Math.cbrt(c));
    n += 1;
  }
  return (data) => {
    const h = Uint32Array.from(H), w = new Uint32Array(64);
    const length = data.length, padded = new Uint8Array((((length + 8) >> 6) + 1) * 64);
    padded.set(data); padded[length] = 0x80;
    const view = new DataView(padded.buffer);
    view.setUint32(padded.length - 8, Math.floor(length / 536870912)); view.setUint32(padded.length - 4, (length << 3) >>> 0);
    for (let p = 0; p < padded.length; p += 64) {
      for (let i = 0; i < 16; i += 1) w[i] = view.getUint32(p + 4 * i);
      for (let i = 16; i < 64; i += 1) {
        const x = w[i - 15], y = w[i - 2];
        w[i] = (w[i - 16] + ((x >>> 7 | x << 25) ^ (x >>> 18 | x << 14) ^ x >>> 3) + w[i - 7] + ((y >>> 17 | y << 15) ^ (y >>> 19 | y << 13) ^ y >>> 10)) | 0;
      }
      let [a, b, c, d, e, f, g, q] = h;
      for (let i = 0; i < 64; i += 1) {
        const t = (q + ((e >>> 6 | e << 26) ^ (e >>> 11 | e << 21) ^ (e >>> 25 | e << 7)) + (e & f ^ ~e & g) + K[i] + w[i]) | 0;
        const u = (((a >>> 2 | a << 30) ^ (a >>> 13 | a << 19) ^ (a >>> 22 | a << 10)) + (a & b ^ a & c ^ b & c)) | 0;
        q = g; g = f; f = e; e = (d + t) | 0; d = c; c = b; b = a; a = (t + u) | 0;
      }
      [a, b, c, d, e, f, g, q].forEach((v, i) => { h[i] += v; });
    }
    return Array.from(h, (v) => v.toString(16).padStart(8, '0')).join('');
  };
})();

class Buffer extends Uint8Array {
  static from(value, encoding) {
    if (typeof value !== 'string') { const out = new Buffer(value.length); out.set(value); return out; }
    if (encoding === 'latin1' || encoding === 'ascii') { const out = new Buffer(value.length); for (let i = 0; i < value.length; i += 1) out[i] = value.charCodeAt(i); return out; }
    return Buffer.from(new TextEncoder().encode(value));
  }
  static alloc(n) { return new Buffer(n); }
  static byteLength(text) { return new TextEncoder().encode(text).length; }
  static concat(list) { const out = new Buffer(list.reduce((n, b) => n + b.length, 0)); let p = 0; for (const b of list) { out.set(b, p); p += b.length; } return out; }
  toString(encoding) {
    if (encoding === 'latin1' || encoding === 'ascii') { let out = ''; for (let i = 0; i < this.length; i += 8192) out += String.fromCharCode.apply(null, Uint8Array.prototype.subarray.call(this, i, i + 8192)); return out; }
    return new TextDecoder('utf-8', { ignoreBOM: true }).decode(this);
  }
  indexOf(what, from = 0) {
    if (typeof what === 'number') return super.indexOf(what, from);
    for (let i = super.indexOf(what[0], from); i >= 0; i = super.indexOf(what[0], i + 1)) {
      let k = 1; while (k < what.length && this[i + k] === what[k]) k += 1;
      if (k === what.length) return i;
    }
    return -1;
  }
  includes(what) { return this.indexOf(what) >= 0; }
  equals(other) { return this.length === other.length && this.every((v, i) => v === other[i]); }
  copy(target, at = 0) { target.set(this, at); return this.length; }
  readUInt16LE(p) { return this[p] | this[p + 1] << 8; }
  readUInt32LE(p) { return (this[p] | this[p + 1] << 8 | this[p + 2] << 16 | this[p + 3] << 24) >>> 0; }
}

const disk = new Map();     // name -> Buffer
const tidy = (name) => { const out = []; for (const part of name.split('/')) { if (part === '..') out.pop(); else if (part && part !== '.') out.push(part); } return `/${out.join('/')}`; };
const has = (name) => disk.has(tidy(name)) || [...disk.keys()].some((k) => k.startsWith(`${tidy(name)}/`));
const nodeModules = {
  'node:crypto': { createHash: () => { const parts = []; return { update(b) { parts.push(typeof b === 'string' ? Buffer.from(b) : b); return this; }, digest: () => S256(parts.length === 1 ? parts[0] : Buffer.concat(parts)) }; } },
  'node:path': { join: (...p) => tidy(p.join('/')), dirname: (p) => tidy(`${p}/..`), resolve: tidy, relative: (a, b) => b, sep: '/' },
  'node:child_process': { spawnSync: () => ({ error: true }) },
  'node:fs': {
    readFileSync(name, encoding) { const data = disk.get(tidy(name)); if (!data) throw new Error(`missing file: ${name}`); return encoding ? data.toString(encoding) : data; },
    existsSync: has,
    statSync(name) { const data = disk.get(tidy(name)); if (!data) throw new Error(`missing file: ${name}`); return { size: data.length, mtimeMs: 0, isFile: () => true }; },
    readdirSync: () => [],
    mkdirSync() {},
    writeFileSync(name, data) { disk.set(tidy(name), typeof data === 'string' ? Buffer.from(data) : Buffer.from(data)); },
    renameSync(a, b) { for (const k of [...disk.keys()]) if (k.startsWith(`${tidy(a)}/`)) { disk.set(tidy(b) + k.slice(tidy(a).length), disk.get(k)); disk.delete(k); } },
    rmSync(name) { for (const k of [...disk.keys()]) if (k === tidy(name) || k.startsWith(`${tidy(name)}/`)) disk.delete(k); },
  },
};
const process = { env: {}, pid: 1, stderr: { write() {} } };
