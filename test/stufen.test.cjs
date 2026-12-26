'use strict';
const test = require('node:test');
const assert = require('node:assert');
const { parse, report } = require('../tools/stufen.cjs');

const block = (k, c) => Object.entries(c).map(([n, v]) => `s${k}_${n}=${v}`).join('\n');

test('stufen: a stage without faults beats a faster one with faults', () => {
  const text = ['# mst2-eu stage v1 stufen t=1', 'stage_now=2',
    block(1, { seconds: 300, pictures: 4500, decoded: 4500, faults: 0, program_ends: 0, gaps: 4400, gap_sum_ms: 290000, gaps_over_200ms: 3, out_bytes: 90000000, work_ms_sum: 90000, gap_max_ms: 240 }),
    block(2, { seconds: 300, pictures: 7500, decoded: 7500, faults: 1, program_ends: 1, gaps: 7400, gap_sum_ms: 290000, gaps_over_200ms: 1, out_bytes: 90000000, work_ms_sum: 60000, gap_max_ms: 4000 }),
    block(4, { seconds: 20, pictures: 600, faults: 0, program_ends: 0 })].join('\n');
  const r = report(text);
  assert.strictEqual(Object.keys(parse(text)).length, 3);
  assert.strictEqual(r.best.stage, 1);
  assert.ok(r.lines.some((l) => l.includes('zu kurz')));
  assert.ok(r.lines.some((l) => l.startsWith('Am besten lief: 1: eigenes Programm')));
});

test('stufen: among clean stages the one with more pictures per second wins', () => {
  const r = report([block(0, { seconds: 120, pictures: 2400 }), block(4, { seconds: 120, pictures: 1200 })].join('\n'));
  assert.strictEqual(r.best.stage, 0);
});

test('stufen: nothing long enough gives no verdict, an empty file says so', () => {
  assert.strictEqual(report(block(3, { seconds: 10, pictures: 100 })).best, null);
  assert.strictEqual(report('').best, null);
});
