'use strict';
// Recipes ("deltas") for the SD package, from 0.5.0: how a changed file is made from the radio's own file.
// A recipe holds only the bytes that are new and the places of the bytes that stay; the file of the radio is not in it.
// Format (read by native/delphi-qnx/tool/pkg_tool.c):
//   "MST2DELTA1\n", u32 size of the input, 32 bytes SHA-256 of the input, u32 size of the result, 32 bytes SHA-256 of the result,
//   steps: 'C' u32 offset u32 length (copy from the input) | 'I' u32 length + bytes (insert), then 'E',
//   then 32 bytes SHA-256 of everything before (the recipe checks itself). All numbers little-endian.
const crypto = require('node:crypto');

const MAGIC = Buffer.from('MST2DELTA1\n', 'latin1');
const sha = (b) => crypto.createHash('sha256').update(b).digest();
const u32 = (n) => { const b = Buffer.alloc(4); b.writeUInt32LE(n); return b; };

// lines with their line end, so that joining them gives the file back byte for byte
function linesOf(buf) {
  const out = []; let start = 0;
  for (let i = 0; i < buf.length; i++) if (buf[i] === 10) { out.push(buf.subarray(start, i + 1)); start = i + 1; }
  if (start < buf.length) out.push(buf.subarray(start));
  return out;
}

// steps from a longest common subsequence of lines: a line that stays is copied from the input, everything else is inserted
function makeDelta(input, result) {
  const a = linesOf(input), b = linesOf(result), n = a.length, m = b.length;
  const eq = (i, j) => a[i].equals(b[j]);
  const t = Array.from({ length: n + 1 }, () => new Uint32Array(m + 1));
  for (let i = n - 1; i >= 0; i--) for (let j = m - 1; j >= 0; j--) t[i][j] = eq(i, j) ? t[i + 1][j + 1] + 1 : Math.max(t[i + 1][j], t[i][j + 1]);
  const offs = [0]; for (const l of a) offs.push(offs[offs.length - 1] + l.length);
  const steps = []; let i = 0, j = 0;
  const copy = (off, len) => { const last = steps[steps.length - 1]; if (last && last.op === 'C' && last.off + last.len === off) last.len += len; else steps.push({ op: 'C', off, len }); };
  const insert = (bytes) => { const last = steps[steps.length - 1]; if (last && last.op === 'I') last.bytes = Buffer.concat([last.bytes, bytes]); else steps.push({ op: 'I', bytes: Buffer.from(bytes) }); };
  while (j < m) {
    if (i < n && eq(i, j)) { copy(offs[i], a[i].length); i++; j++; }
    else if (i < n && t[i + 1][j] >= t[i][j + 1]) i++;
    else { insert(b[j]); j++; }
  }
  const parts = [MAGIC, u32(input.length), sha(input), u32(result.length), sha(result)];
  for (const s of steps) parts.push(s.op === 'C' ? Buffer.concat([Buffer.from('C'), u32(s.off), u32(s.len)]) : Buffer.concat([Buffer.from('I'), u32(s.bytes.length), s.bytes]));
  parts.push(Buffer.from('E'));
  const body = Buffer.concat(parts);
  const delta = Buffer.concat([body, sha(body)]);
  if (!applyDelta(delta, input).equals(result)) throw new Error('delta: the recipe does not give the result back');
  return delta;
}

// the same reading as the program on the radio; throws on anything that is not right
function applyDelta(delta, input) {
  const fail = (m) => { throw new Error(`delta: ${m}`); };
  if (delta.length < MAGIC.length + 4 + 32 + 4 + 32 + 1 + 32 || !delta.subarray(0, MAGIC.length).equals(MAGIC)) fail('not a recipe');
  const body = delta.subarray(0, delta.length - 32);
  if (!sha(body).equals(delta.subarray(delta.length - 32))) fail('damaged');
  let p = MAGIC.length;
  const inSize = body.readUInt32LE(p); p += 4; const inSha = body.subarray(p, p + 32); p += 32;
  if (input.length !== inSize || !sha(input).equals(inSha)) fail('the input is not the file this recipe was made for');
  const outSize = body.readUInt32LE(p); p += 4; const outSha = body.subarray(p, p + 32); p += 32;
  const out = []; let n = 0, ended = false;
  while (p < body.length && !ended) {
    const op = String.fromCharCode(body[p++]);
    if (op === 'E') ended = true;
    else if (op === 'C') { if (body.length - p < 8) fail('cut off'); const off = body.readUInt32LE(p), len = body.readUInt32LE(p + 4); p += 8; if (off > input.length || len > input.length - off) fail('copy outside the input'); out.push(input.subarray(off, off + len)); n += len; }
    else if (op === 'I') { if (body.length - p < 4) fail('cut off'); const len = body.readUInt32LE(p); p += 4; if (len > body.length - p) fail('insert outside the recipe'); out.push(body.subarray(p, p + len)); p += len; n += len; }
    else fail('unknown step');
  }
  if (!ended || p !== body.length) fail('no clean end');
  const result = Buffer.concat(out);
  if (n !== outSize || !sha(result).equals(outSha)) fail('the result is not the expected file');
  return result;
}

// the inserted bytes of a recipe, for the check "nothing of the radio's file is in it beyond changed lines"
function insertedBytes(delta) {
  const body = delta.subarray(0, delta.length - 32); let p = MAGIC.length + 72; const out = [];
  while (p < body.length) { const op = String.fromCharCode(body[p++]); if (op === 'E') break; if (op === 'C') p += 8; else { const len = body.readUInt32LE(p); p += 4; out.push(body.subarray(p, p + len)); p += len; } }
  return Buffer.concat(out);
}

module.exports = { makeDelta, applyDelta, insertedBytes };
