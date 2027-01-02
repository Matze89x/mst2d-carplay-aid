'use strict';
/* The further languages of the menu: the Java file in the repository is exactly what the text files give, and every language is complete. */
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const { build, read, TARGET } = require('../tools/menu-languages.cjs');

test('MenuLanguages.java is what the text files give', () => {
  assert.equal(fs.readFileSync(TARGET, 'utf8'), build());
});

test('every language has every text, and the fixed words stay', () => {
  const { codes, keys, tables } = read();
  assert.equal(codes.length, 24);
  assert.equal(keys.length, 123);
  const at = (key) => keys.indexOf(key);
  for (const code of codes) {
    assert.equal(tables[code].length, keys.length, code);
    for (const key of ['setting.cluster', 'ui.exit_hint']) assert.match(tables[code][at(key)], /CarPlay/, code + ' ' + key);
    assert.match(tables[code][at('logs.saved')], /logs-from-menu \/$/, code);
    assert.match(tables[code][at('short.layout')], /Waze/, code);
    assert.match(tables[code][at('short.long_text')], /3/, code);
  }
});

// 0.5.3.5: a row of the radio has two halves. A name that stands beside a value must fit into the left half, a value into the right one; longer
// texts were cut off in a car. The numbers are characters: a name of 22 narrow letters fitted on the photos, one of 22 wide letters did not.
test('names beside a value and the values themselves are short enough for the row of the radio, in all 27 languages', () => {
  const path = require('node:path');
  const catalog = fs.readFileSync(path.join(__dirname, '..', 'third_party', 'tetesh-mod-menu', 'src', 'mst2', 'eu', 'menu', 'MenuCatalog.java'), 'utf8');
  const plain = (text) => text.replace(/\\u([0-9a-fA-F]{4})/g, (all, hex) => String.fromCharCode(parseInt(hex, 16)));
  const twoHalves = [...catalog.matchAll(/\{"\w+", "([\w.]+)", "(choice|value)", /g)].map((m) => m[1]);
  assert.equal(twoHalves.length, 22, 'rows with a value on the right');
  const own = {};
  for (const m of catalog.matchAll(/\{"([\w.]+)", "((?:[^"\\]|\\.)*)", "((?:[^"\\]|\\.)*)", "((?:[^"\\]|\\.)*)"\},/g)) own[m[1]] = [plain(m[2]), plain(m[3]), plain(m[4])];
  const { codes, keys, tables } = read();
  const all = { de: (key) => own[key][0], en: (key) => own[key][1], pl: (key) => own[key][2] };
  for (const code of codes) all[code] = (key) => tables[code][keys.indexOf(key)];
  assert.equal(Object.keys(all).length, 27);
  const values = keys.filter((key) => /^choice\./.test(key));
  assert.equal(values.length, 33, 'values with words');   // 0.5.3.21: Small, Large
  for (const code of Object.keys(all)) {
    for (const key of twoHalves) {
      const text = all[code](key);
      assert.ok(typeof text === 'string' && text.length > 0 && text.length <= 20, `${code} ${key}: "${text}" is longer than 20 characters`);
    }
    for (const key of values) {
      const text = all[code](key);
      assert.ok(typeof text === 'string' && text.length > 0 && text.length <= 18, `${code} ${key}: "${text}" is longer than 18 characters`);
    }
  }
});
