'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const crypto = require('node:crypto');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const read = (name) => fs.readFileSync(path.join(__dirname, '..', 'tools', 'release', name), 'utf8');

test('release page: SHA-256 and Buffer of the browser part give the same as Node.js', () => {
  const page = vm.runInNewContext(`${read('shim.js')}; ({ S256, Buffer })`, { TextEncoder, TextDecoder });
  for (const n of [0, 1, 55, 56, 63, 64, 65, 1000, 70000]) {
    const data = crypto.randomBytes(n);
    assert.equal(page.S256(data), crypto.createHash('sha256').update(data).digest('hex'), `${n} bytes`);
    assert.equal(page.Buffer.from(data).toString('latin1'), data.toString('latin1'));
  }
  const text = page.Buffer.from('abc\u017c##  core', 'utf8');
  assert.equal(text.toString('utf8'), 'abc\u017c##  core');
  assert.equal(text.indexOf(page.Buffer.from('##  core')), 5);
  assert.equal(page.Buffer.from([1, 2, 0xfe, 0xff]).readUInt32LE(0), 0xfffe0201);
});

test('release page: only the cluster this build is made for is accepted', () => {
  const same = vm.runInNewContext(`${read('shim.js')}; ${read('card.js')}; sameCluster`, { TextEncoder, TextDecoder });
  for (const good of ['2G0 920 790 B', '2g0920790b', '2G0-920-790-B']) assert.equal(same(good), true, good);
  for (const bad of ['', '5NA 920 791', '2G0 920 790', '2G0 920 790 A', '3G0 920 790 E']) assert.equal(same(bad), false, bad);
});

test('release page: every text exists in both languages, and the card script has LF line endings', () => {
  const html = read('make-card.html'), block = /const TEXT = (\{[\s\S]*?\n?\} \});/.exec(html);
  assert.ok(block);
  const text = vm.runInNewContext(`(${block[1]})`);
  assert.deepEqual(Object.keys(text.en), Object.keys(text.pl));
  for (const m of html.matchAll(/data-t="([^"]+)"/g)) assert.ok(text.en[m[1]], m[1]);
  assert.equal(text.en.steps.length, text.pl.steps.length);
  assert.ok(!read('delphi.sh').includes('\r'));
});
