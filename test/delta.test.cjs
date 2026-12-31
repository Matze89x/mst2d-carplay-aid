'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const crypto = require('node:crypto');
const { spawnSync } = require('node:child_process');
const { makeDelta, applyDelta, insertedBytes } = require('../tools/delta.cjs');

const stock = Buffer.from(['# head ====', 'alpha  one', 'beta   two', 'gamma three', '', 'delta four', 'last line without end'].join('\n'), 'latin1');
const changed = Buffer.from(['# head =', 'alpha  one', 'beta OURS two', 'gamma three', 'delta four', 'OUR NEW LINE', 'last line without end', '#pad .xyz'].join('\n'), 'latin1');
const sha = (b) => crypto.createHash('sha256').update(b).digest('hex');

test('a recipe gives the changed file back, and the way back gives the stock file', () => {
  const d = makeDelta(stock, changed), r = makeDelta(changed, stock);
  assert.ok(applyDelta(d, stock).equals(changed));
  assert.ok(applyDelta(r, changed).equals(stock));
});

test('a recipe holds none of the lines that stay', () => {
  const ins = insertedBytes(makeDelta(stock, changed)).toString('latin1');
  for (const kept of ['alpha  one', 'gamma three', 'delta four']) assert.ok(!ins.includes(kept), kept);
  assert.ok(ins.includes('OUR NEW LINE'));
});

test('a recipe refuses another input, a changed byte and a cut-off end', () => {
  const d = makeDelta(stock, changed);
  const other = Buffer.from(stock); other[3] ^= 1;
  assert.throws(() => applyDelta(d, other), /not the file this recipe was made for/);
  for (let i = 0; i < d.length; i++) { const bad = Buffer.from(d); bad[i] ^= 0x20; assert.throws(() => applyDelta(bad, stock), /delta:/, `byte ${i}`); }
  for (let n = 0; n < d.length; n++) assert.throws(() => applyDelta(d.subarray(0, n), stock), /delta:/, `length ${n}`);
});

// the program that runs on the radio, built for this computer: it must read the same recipes and refuse the same faults
const cc = ['cc', 'gcc', 'clang'].find((c) => spawnSync(c, ['--version']).status === 0);
test('the program of the package reads the recipes of the builder', { skip: !cc && 'no C compiler on this computer' }, () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'pkgtool-'));
  try {
    const tool = path.join(dir, 'pkgtool');
    const built = spawnSync(cc, ['-O1', '-Wall', '-Wextra', '-Werror', '-o', tool, path.join(__dirname, '../native/delphi-qnx/tool/pkg_tool.c')]);
    assert.equal(built.status, 0, String(built.stderr));
    const f = (name, data) => { const p = path.join(dir, name); fs.writeFileSync(p, data); return p; };
    const run = (...a) => spawnSync(tool, a, { encoding: 'utf8' });
    const sIn = f('in', stock), d = makeDelta(stock, changed), sD = f('d', d), out = path.join(dir, 'out');
    // sha: sizes around the block borders of SHA-256
    for (const n of [0, 1, 55, 56, 63, 64, 65, 119, 120, 128, 1000, 70000]) { const b = Buffer.alloc(n, 0x61); const r = run('sha', f('s', b)); assert.equal(r.stdout, `${n} ${sha(b)}\n`, `size ${n}`); }
    // apply
    let r = run('apply', sD, sIn, out);
    assert.equal(r.status, 0, r.stdout); assert.equal(r.stdout, `${changed.length} ${sha(changed)}\n`); assert.ok(fs.readFileSync(out).equals(changed));
    assert.equal(run('same', out, f('c', changed)).status, 0); assert.equal(run('same', out, sIn).status, 1);
    // the way back
    fs.rmSync(out); r = run('apply', f('r', makeDelta(changed, stock)), f('c', changed), out); assert.equal(r.status, 0); assert.ok(fs.readFileSync(out).equals(stock));
    // refusals: nothing is written
    fs.rmSync(out);
    const other = Buffer.from(stock); other[3] ^= 1;
    assert.equal(run('apply', sD, f('o', other), out).status, 3); assert.ok(!fs.existsSync(out));
    for (let i = 0; i < d.length; i++) { const bad = Buffer.from(d); bad[i] ^= 0x20; const s = run('apply', f('b', bad), sIn, out).status; assert.ok(s === 4 || s === 3 || s === 6, `byte ${i}: exit ${s}`); assert.ok(!fs.existsSync(out), `byte ${i}`); }
    for (const n of [0, 5, 11, 50, 83, 84, d.length - 33, d.length - 1]) { assert.equal(run('apply', f('b', d.subarray(0, n)), sIn, out).status, 4, `length ${n}`); assert.ok(!fs.existsSync(out)); }
    assert.equal(run('apply', sD, path.join(dir, 'missing'), out).status, 5);
    assert.equal(run().status, 2); assert.equal(run('sha').status, 2);
  } finally { fs.rmSync(dir, { recursive: true, force: true }); }
});

// The libraries of the package are larger than the buffer for the recipes (1 MiB): checksum and comparison read files of any size piece by piece.
// (Found by the card rehearsal of 0.5.0: the installer refused its own video library, 1.38 MB.)
test('the program of the package computes checksums of large files and compares them', { skip: !cc && 'no C compiler on this computer' }, () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'pkgtool-big-'));
  try {
    const tool = path.join(dir, 'pkgtool');
    const built = spawnSync(cc, ['-O1', '-Wall', '-Wextra', '-Werror', '-o', tool, path.join(__dirname, '../native/delphi-qnx/tool/pkg_tool.c')]);
    assert.equal(built.status, 0, String(built.stderr));
    for (const n of [0, 1, 63, 64, 65535, 65536, 65537, 1048576, 1048577, 1381056, 3000001]) {
      const data = Buffer.alloc(n);
      for (let i = 0; i < n; i += 1) data[i] = (i * 31 + (i >> 9) + n) & 255;
      const a = path.join(dir, 'a'); const b = path.join(dir, 'b');
      fs.writeFileSync(a, data); fs.writeFileSync(b, data);
      const sha = spawnSync(tool, ['sha', a]);
      assert.equal(String(sha.stdout), `${n} ${crypto.createHash('sha256').update(data).digest('hex')}\n`, `size ${n}`);
      assert.equal(spawnSync(tool, ['same', a, b]).status, 0, `same, size ${n}`);
      if (n > 0) {
        const other = Buffer.from(data); other[n - 1] ^= 1; fs.writeFileSync(b, other);
        assert.equal(spawnSync(tool, ['same', a, b]).status, 1, `last byte differs, size ${n}`);
      }
      fs.writeFileSync(b, Buffer.concat([data, Buffer.from([0])]));
      assert.equal(spawnSync(tool, ['same', a, b]).status, 1, `one byte longer, size ${n}`);
    }
    assert.equal(spawnSync(tool, ['same', path.join(dir, 'a'), path.join(dir, 'missing')]).status, 5);
    assert.equal(spawnSync(tool, ['sha', path.join(dir, 'missing')]).status, 5);
  } finally { fs.rmSync(dir, { recursive: true, force: true }); }
});
