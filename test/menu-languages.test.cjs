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
  assert.equal(keys.length, 113);
  const at = (key) => keys.indexOf(key);
  for (const code of codes) {
    assert.equal(tables[code].length, keys.length, code);
    for (const key of ['setting.mediascreen', 'setting.cluster', 'short.nowplaying', 'ui.exit_hint']) assert.match(tables[code][at(key)], /CarPlay/, code + ' ' + key);
    assert.match(tables[code][at('short.mediascreen')], /MEDIA.*iPhon/, code);
    assert.match(tables[code][at('logs.saved')], /logs-from-menu \/$/, code);
    assert.match(tables[code][at('short.layout')], /Waze/, code);
    assert.match(tables[code][at('short.long_text')], /3/, code);
  }
});
