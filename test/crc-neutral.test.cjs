'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const zlib = require('node:zlib');
const { crc32, forgeFour, neutralize, activeLines, comparableLines, shrinkAlignment, shrinkShell } = require('../tools/crc-neutral.cjs');

// Eine Referenz-CRC32 unabhaengig von unserer Tabelle: Node bringt zlib mit / reference CRC32 independent of our table
function reference(buffer) { return zlib.crc32(buffer) >>> 0; }

function shellOriginal() {
  const lines = ['#!/bin/sh', '# ' + '='.repeat(60), '# Startskript / start script', '# ' + '='.repeat(60), '', '', '', ''];
  lines.push('BOOTCLASSPATH="/ifs1/a.jxe:/ifs1/b.jxe"', '', '', 'PARAMETERS="$PARAMETERS -Xbootclasspath:$BOOTCLASSPATH"', '', '', '', 'exec run "$PARAMETERS"', '');
  return Buffer.from(lines.join('\n'), 'latin1');
}
function shellCandidate(original) {
  return Buffer.from(original.toString('latin1').replace('b.jxe"', 'b.jxe:/extbin/apps/mst2-eu-carplay-maps/mst2-eu-rgi-hmi.jar"'), 'latin1');
}
function procmanOriginal() {
  return Buffer.from([
    '# procman', ' -f  Alpha                -n"alpha"                        -p25 -c0',
    ' -f  MediaHandler           -n"mediahandler"             -l20 -x10 -p12 -c0         -a"-c../cfg/MHConfig.cfg"',
    ' -f  Beta                   -n"beta"                     -r   -c0', ' -f  Gamma                  -n"gamma"                    -c0         -a"-t"', '',
  ].join('\n'), 'latin1');
}
function procmanCandidate(original) {
  return Buffer.from(original.toString('latin1').replace(
    ' -f  MediaHandler           -n"mediahandler"             -l20 -x10 -p12 -c0         -a"-c../cfg/MHConfig.cfg"',
    ' -f  env                    -n"mediahandler"             -l20 -x10 -p12 -c0         -a"LD_PRELOAD=/extbin/apps/x/libx.so" -a"MediaHandler" -a"-c../cfg/MHConfig.cfg"'), 'latin1');
}

test('crc32 agrees with the reference implementation', () => {
  for (const text of ['', 'a', '123456789', 'x'.repeat(5000)]) assert.equal(crc32(Buffer.from(text)), reference(Buffer.from(text)));
  assert.equal(crc32(Buffer.from('123456789')), 0xcbf43926);
});

test('forgeFour reaches any target CRC without changing the length', () => {
  const data = Buffer.from('first part of a file ....XXXX and the rest of it\n', 'latin1');
  for (const target of [0, 1, 0x46c6d4ca, 0xffffffff, 0x3f65e978]) {
    const copy = Buffer.from(data);
    forgeFour(copy, 24, target).copy(copy, 24);
    assert.equal(copy.length, data.length);
    assert.equal(reference(copy), target);
  }
});

test('neutralize keeps length and CRC32 of a shell file and changes only the wanted line', () => {
  const original = shellOriginal();
  const candidate = shellCandidate(original);
  assert.ok(candidate.length > original.length, 'the change must make the file longer for this test to mean anything');
  const result = neutralize(original, candidate, 'shell');
  assert.equal(result.length, original.length);
  assert.equal(reference(result), reference(original));
  assert.deepEqual(comparableLines(result.toString('latin1'), 'shell'), comparableLines(candidate.toString('latin1'), 'shell'));
  assert.match(result.toString('latin1'), /\n#crc-neutral [.A-Za-z0-9]+\S{4}\n$/);
  assert.ok(result.toString('latin1').includes('mst2-eu-rgi-hmi.jar'));
});

test('neutralize keeps length and CRC32 of a process list and only squeezes alignment spaces', () => {
  const original = procmanOriginal();
  const candidate = procmanCandidate(original);
  const result = neutralize(original, candidate, 'procman');
  assert.equal(result.length, original.length);
  assert.equal(reference(result), reference(original));
  assert.deepEqual(comparableLines(result.toString('latin1'), 'procman'), comparableLines(candidate.toString('latin1'), 'procman'));
  assert.ok(result.toString('latin1').includes('-a"LD_PRELOAD=/extbin/apps/x/libx.so"'));
});

test('the four correction bytes are printable and avoid quote and backslash characters', () => {
  const result = neutralize(shellOriginal(), shellCandidate(shellOriginal()), 'shell').toString('latin1');
  const tail = result.slice(result.lastIndexOf('#crc-neutral '), -1);
  for (const ch of tail.slice(-4)) assert.match(ch, /^[\x21-\x7e]$/);
  assert.doesNotMatch(tail.slice(-4), /["'\\]/);
});

test('neutralize works for an unchanged file as well (identity candidate)', () => {
  const original = shellOriginal();
  const result = neutralize(original, original, 'shell');
  assert.equal(result.length, original.length);
  assert.equal(reference(result), reference(original));
});

test('neutralize refuses when there is no room instead of changing the length', () => {
  const original = Buffer.from('#!/bin/sh\nA=1\n', 'latin1');
  const candidate = Buffer.from('#!/bin/sh\nA=1\nB="' + 'x'.repeat(200) + '"\n', 'latin1');
  assert.throws(() => neutralize(original, candidate, 'shell'), /not enough room/);
  assert.throws(() => neutralize(original, candidate, 'unknown'), /unknown kind/);
});

test('shrinkAlignment leaves quoted spaces, comment lines and leading spaces alone', () => {
  const text = ' -f  A      -n"a  b"      -c0\n#   comment    with    spaces\n';
  const out = shrinkAlignment(text, 100);
  assert.equal(out, ' -f A -n"a  b" -c0\n#   comment    with    spaces\n');
  assert.equal(shrinkAlignment(text, 0), text);
  assert.deepEqual(activeLines(out).map((l) => l.trim()), ['-f A -n"a  b" -c0']);
});

test('shrinkShell shortens decoration lines and blank runs but keeps every active line', () => {
  const text = '#' + '#'.repeat(40) + '\n\n\n\n\nA=1\n\n\nB=2\n';
  const out = shrinkShell(text, 30);
  assert.ok(out.length <= text.length - 30);
  assert.deepEqual(activeLines(out), ['A=1', 'B=2']);
  assert.equal(shrinkShell(text, 0), text);
});
