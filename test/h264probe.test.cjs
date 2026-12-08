'use strict';
/*
 * Tests fuer tools/h264probe.cjs (beta.17): reads SPS / PPS / avcC of an H.264 stream.
 *
 * The vectors below are REAL parameter sets written by libx264 (ffmpeg 8, testsrc2) and checked against ffprobe (profile, level, size, field order, bit
 * depth, has_b_frames, frame rate from the VUI) and against the option string x264 stores in every stream (cabac, ref, bframes, 8x8dct, cqm). Nothing here
 * was made up from the specification alone, except the one hand-built SPS with a scaling matrix (x264 only writes scaling matrices into the PPS); that one
 * was cross-checked with the header trace of ffmpeg ("-bsf:v trace_headers": same bit positions, same values).
 */
const test = require('node:test');
const assert = require('node:assert/strict');
const probe = require('../tools/h264probe.cjs');

const hex = (s) => Buffer.from(s, 'hex');

/** avcC record around one SPS and one PPS (length size 4) */
function avcc(spsHex, ppsHex) {
  const s = hex(spsHex), q = hex(ppsHex);
  return Buffer.concat([Buffer.from([1, s[1], s[2], s[3], 0xff, 0xe1, s.length >> 8, s.length & 255]), s, Buffer.from([1, q.length >> 8, q.length & 255]), q]);
}

/*
 * name: [SPS, PPS, expected]. fps is the frame rate the VUI announces (time_scale / (2 * num_units_in_tick)); ffprobe prints twice that as r_frame_rate.
 */
const VECTORS = {
  // what the factory radio sends to the cluster is Baseline 3.1; this is the same class of stream
  base31: ['6742c01fda0320f6c044000003000400000300c83c60ca80', '68ce0f2c80',
    { profile_idc: 66, profile: 'Constrained Baseline', level: '3.1', width: 800, height: 480, refs: 1, poc_type: 2, frame_mbs_only: 1, chroma_format_idc: 1, bit_depth: 8, fps: 25, reorder: 0, entropy: 'CAVLC', b_frames: false }],
  main40: ['674d4028eca02807b60220000003002000000781e30632c0', '68ebe3cb20',
    { profile_idc: 77, profile: 'Main', level: '4.0', width: 1280, height: 480, refs: 4, poc_type: 0, frame_mbs_only: 1, chroma_format_idc: 1, bit_depth: 8, fps: 30, reorder: 2, entropy: 'CABAC', b_frames: true }],
  high41b: ['67640029acd9407805bb0110000003001000000303c0f1831960', '68ebe3cb22c0',
    { profile_idc: 100, profile: 'High', level: '4.1', width: 1920, height: 720, refs: 4, poc_type: 0, frame_mbs_only: 1, chroma_format_idc: 1, bit_depth: 8, fps: 30, reorder: 2, entropy: 'CABAC', b_frames: true, transform_8x8_mode: 1 }],
  high31: ['6764001facb605a1ed8088000003000800000300f078c197', '68eac3cb22c0',
    { profile_idc: 100, profile: 'High', level: '3.1', width: 720, height: 480, refs: 2, poc_type: 2, frame_mbs_only: 1, chroma_format_idc: 1, bit_depth: 8, fps: 15, reorder: 0, entropy: 'CABAC', b_frames: false, transform_8x8_mode: 1 }],
  // 1080p is coded as 1088 rows with a bottom crop of 8: the size must come out as 1080
  crop1080: ['6742c028da01e0089f97011000000300100000030320f1832a', '68ce0fc8',
    { profile_idc: 66, profile: 'Constrained Baseline', level: '4.0', width: 1920, height: 1080, refs: 1, poc_type: 2, frame_mbs_only: 1, chroma_format_idc: 1, bit_depth: 8, fps: 25, reorder: 0, entropy: 'CAVLC', b_frames: false }],
  // interlaced (frame_mbs_only 0): the height counts field macroblock pairs
  interl: ['6764001eacd940a063f3e022000003000200000300643e28532c', '68fba3cb22c0',
    { profile_idc: 100, profile: 'High', level: '3.0', width: 640, height: 360, refs: 4, poc_type: 0, frame_mbs_only: 0, chroma_format_idc: 1, bit_depth: 8, fps: 25, reorder: 2, entropy: 'CABAC', b_frames: true }],
  y422: ['677a001ebcd940a02ff89c0440000003004000000c83c58b6580', '68ebe3cb22c0',
    { profile_idc: 122, profile: 'High 4:2:2', level: '3.0', width: 640, height: 360, refs: 4, chroma_format_idc: 2, bit_depth: 8, entropy: 'CABAC' }],
  y444: ['67f4001e919b281405ff1380880000030008000003019078b16cb0', '68ebe3c44844',
    { profile_idc: 244, profile: 'High 4:4:4 Predictive', level: '3.0', width: 640, height: 360, refs: 4, chroma_format_idc: 3, bit_depth: 8, entropy: 'CABAC' }],
  y10: ['676e001ea6cd940a02ff97011000000300100000030320f162d960', '68ebe3cb22c0',
    { profile_idc: 110, profile: 'High 10', level: '3.0', width: 640, height: 360, refs: 4, chroma_format_idc: 1, bit_depth: 10, entropy: 'CABAC' }],
  gray: ['6764001ef3650280bfe27016c80000030008000003019078b16cb0', '68ebe3cb22c0',
    { profile_idc: 100, profile: 'High', level: '3.0', width: 640, height: 360, refs: 4, chroma_format_idc: 0, bit_depth: 8, entropy: 'CABAC' }],
  // a VUI with NAL HRD parameters in front of the bitstream restriction: if the HRD block is read wrongly, "reorder" is wrong or the read fails
  hd60: ['67640020acb200a00b760220000003002000000f0c90001e848003d09c9a700f183248', '68ebccb22c',
    { profile_idc: 100, profile: 'High', level: '3.2', width: 1280, height: 720, refs: 3, poc_type: 2, frame_mbs_only: 1, chroma_format_idc: 1, bit_depth: 8, fps: 60, reorder: 0, entropy: 'CABAC', b_frames: false, transform_8x8_mode: 1 }],
  // x264 option cqm=jvt (confirmed by the option string in the stream): the matrix is sent in the PPS, not in the SPS
  cqm: ['6764001eacd940a02ff97011000003000100000300320f162d96', '68ebe3cb3002c0',
    { profile_idc: 100, profile: 'High', level: '3.0', width: 640, height: 360, refs: 4, fps: 25, reorder: 2, entropy: 'CABAC', b_frames: true, transform_8x8_mode: 1, scaling_matrix_pps: true }],
};

for (const [name, [spsHex, ppsHex, want]] of Object.entries(VECTORS)) {
  test(`h264probe: real x264 parameter sets, ${name}`, () => {
    const d = probe.describeAvcC(avcc(spsHex, ppsHex));
    assert.equal(d.ok, true);
    assert.equal(d.truncated, false);
    assert.equal(d.length_size, 4);
    assert.equal(d.sps_count, 1);
    assert.equal(d.pps_count, 1);
    // the avcC header and the SPS must agree
    assert.equal(d.profile_idc, d.sps.profile_idc);
    assert.equal(d.level_idc, d.sps.level_idc);
    for (const [k, v] of Object.entries(want)) {
      if (k === 'transform_8x8_mode') assert.equal(d.pps.transform_8x8_mode, v, k);
      else if (k === 'scaling_matrix_pps') assert.equal(d.pps.scaling_matrix, v, k);
      else assert.equal(d[k], v, `${name}: ${k}`);
    }
    // the SPS alone (as found in a log, with or without start code) gives the same picture
    for (const text of [spsHex, '00000001' + spsHex, '000001' + spsHex]) {
      const s = probe.describeSpsHex(text);
      assert.equal(s.ok, true);
      assert.equal(s.width, want.width);
      assert.equal(s.height, want.height);
      assert.equal(s.level, want.level);
      assert.equal(s.profile, want.profile);
    }
  });
}

test('h264probe: the hex string of an avcC record is accepted as it stands in the radio log', () => {
  const buf = avcc(...VECTORS.high41b.slice(0, 2));
  const a = probe.describeAvcC(buf);
  const b = probe.describeAvcC(buf.toString('hex'));
  const c = probe.describeAvcC(buf.toString('hex').toUpperCase());
  assert.deepEqual(b, a);
  assert.deepEqual(c, a);
  assert.equal(probe.describeAvcC('zz').ok, false);
  assert.equal(probe.describeAvcC('0').ok, false);       // odd number of digits
  assert.equal(probe.describeAvcC('').ok, false);
  assert.equal(probe.describeAvcC(null).ok, false);
  assert.equal(probe.describeAvcC(Buffer.alloc(0)).ok, false);
  assert.equal(probe.describeAvcC(Buffer.from([2, 100, 0, 31, 0xff, 0xe1, 0, 0])).ok, false);   // configurationVersion must be 1
});

test('h264probe: a record cut off anywhere is read as far as it goes and never throws', () => {
  for (const [name, [spsHex, ppsHex]] of Object.entries(VECTORS)) {
    const full = avcc(spsHex, ppsHex);
    for (let n = 0; n <= full.length; n++) {
      const d = probe.describeAvcC(full.subarray(0, n));
      if (n < 7) { assert.equal(d.ok, false, `${name} ${n}`); continue; }
      assert.equal(d.ok, true, `${name} ${n}`);
      // profile and level come from the first bytes, whatever follows is missing
      assert.equal(d.profile_idc, full[1]);
      assert.equal(d.level_idc, full[3]);
      assert.equal(d.truncated, n < full.length, `${name} ${n}`);
      // a size is only given when the SPS was read down to the cropping fields
      if (n === full.length) assert.ok(d.width > 0 && d.height > 0);
    }
  }
});

test('h264probe: a cut-off SPS yields the fields that were readable before the cut', () => {
  const [spsHex, ppsHex] = VECTORS.hd60;
  const full = avcc(spsHex, ppsHex);
  // keep the SPS up to 12 bytes: the size fields are complete, the VUI is cut inside its timing block, so the frame rate is not known
  const sps = hex(spsHex);
  const cut = Buffer.concat([Buffer.from([1, sps[1], sps[2], sps[3], 0xff, 0xe1, 0, 12]), sps.subarray(0, 12)]);
  const d = probe.describeAvcC(cut);
  assert.equal(d.ok, true);
  assert.equal(d.truncated, true);
  assert.equal(d.width, 1280);
  assert.equal(d.height, 720);
  assert.equal(d.fps, null);
  assert.equal(d.b_frames, false);      // POC type 2 cannot reorder, so this is known even without the VUI
  assert.ok(full.length > cut.length);
});

test('h264probe: Baseline can never have B-frames, other profiles only say so in the VUI', () => {
  assert.equal(probe.describeAvcC(avcc(...VECTORS.base31.slice(0, 2))).b_frames, false);
  assert.equal(probe.describeAvcC(avcc(...VECTORS.main40.slice(0, 2))).b_frames, true);
  // High profile, POC type 0, SPS cut before the VUI: it does not say
  const [spsHex, ppsHex] = VECTORS.main40;
  const sps = hex(spsHex);
  const cut = Buffer.concat([Buffer.from([1, sps[1], sps[2], sps[3], 0xff, 0xe1, 0, 14]), sps.subarray(0, 14)]);
  const d = probe.describeAvcC(cut);
  assert.equal(d.b_frames, null);
  void ppsHex;
});

test('h264probe: scaling matrix inside the SPS is skipped correctly (hand-built SPS, cross-checked with the ffmpeg header trace)', () => {
  // High, level 3.1, 4:2:0, seq_scaling_matrix_present=1: list 0 = use default (delta -8 ends it), list 1 = 16 explicit deltas, lists 2..5 absent,
  // list 6 = 64 deltas, list 7 absent; POC type 2, 2 reference frames, 80 x 45 macroblocks, no cropping, no VUI
  const d = probe.describeSpsHex('6764001fad846549249249249049fffffffffffffffd6c05005b90');
  assert.equal(d.ok, true);
  assert.equal(d.truncated, false);
  assert.equal(d.sps.scaling_matrix, true);
  assert.equal(d.width, 1280);
  assert.equal(d.height, 720);
  assert.equal(d.refs, 2);
  assert.equal(d.poc_type, 2);
  assert.equal(d.level, '3.1');
});

test('h264probe: rbsp() removes emulation prevention bytes and nothing else', () => {
  assert.deepEqual([...probe.rbsp(Buffer.from([0x67, 0, 0, 3, 1]))], [0, 0, 1]);
  assert.deepEqual([...probe.rbsp(Buffer.from([0x67, 0, 0, 3, 0, 0, 3]))], [0, 0, 0, 0]);
  assert.deepEqual([...probe.rbsp(Buffer.from([0x67, 0, 3, 1]))], [0, 3, 1]);        // only one zero before: the 3 is data
  assert.deepEqual([...probe.rbsp(Buffer.from([0x67, 0, 0, 3]))], [0, 0]);
  assert.deepEqual([...probe.rbsp(Buffer.from([0x67, 5, 6, 7]))], [5, 6, 7]);
  assert.deepEqual([...probe.rbsp(Buffer.from([0x67]))], []);
});

test('h264probe: Exp-Golomb codes (ue/se) and the end of data', () => {
  const bitsOf = (text) => {
    const clean = text.replace(/ /g, '');
    const padded = clean + '0'.repeat((8 - (clean.length % 8)) % 8);
    const out = [];
    for (let i = 0; i < padded.length; i += 8) out.push(parseInt(padded.slice(i, i + 8), 2));
    return Buffer.from(out);
  };
  // codeNum 0..8 as in the H.264 spec table 9-2
  const codes = ['1', '010', '011', '00100', '00101', '00110', '00111', '0001000', '0001001'];
  const r = new probe.Bits(bitsOf(codes.join('')));
  codes.forEach((c, i) => assert.equal(r.ue(), i, c));
  // se: codeNum 1 -> +1, 2 -> -1, 3 -> +2, 4 -> -2
  const s = new probe.Bits(bitsOf('010 011 00100 00101 1'));
  assert.deepEqual([s.se(), s.se(), s.se(), s.se(), s.se()], [1, -1, 2, -2, 0]);
  // u(): plain bits incl. 32 bit values
  const u = new probe.Bits(Buffer.from([0xff, 0xff, 0xff, 0xff, 0x80]));
  assert.equal(u.u(32), 0xffffffff);
  assert.equal(u.u(1), 1);
  assert.throws(() => new probe.Bits(Buffer.from([0])).u(9), RangeError);
  assert.throws(() => new probe.Bits(Buffer.alloc(8)).ue(), RangeError);     // no 1 anywhere
});

test('h264probe: level and profile names', () => {
  assert.equal(probe.levelText(31, 0, 66), '3.1');
  assert.equal(probe.levelText(40, 0, 100), '4.0');
  assert.equal(probe.levelText(51, 0, 100), '5.1');
  assert.equal(probe.levelText(9, 0, 100), '1b');
  assert.equal(probe.levelText(11, 0x10, 66), '1b');
  assert.equal(probe.levelText(11, 0, 66), '1.1');
  assert.equal(probe.levelText(11, 0x10, 100), '1.1');         // constraint_set3 means something else outside Baseline/Main/Extended
  assert.equal(probe.profileName(66, 0x40), 'Constrained Baseline');
  assert.equal(probe.profileName(66, 0x00), 'Baseline');
  assert.equal(probe.profileName(77, 0x40), 'Main');
  assert.equal(probe.profileName(100, 0x00), 'High');
  assert.equal(probe.profileName(100, 0x0c), 'Constrained High');
  assert.equal(probe.profileName(33, 0), 'profile 33');
});

test('h264probe: PPS with slice groups (FMO) is flagged and not misread', () => {
  // pps id 0, sps id 0, CAVLC, no bottom field order, num_slice_groups_minus1 = 1
  const w = Buffer.from([0x68, 0b11_0_0_010_1, 0b1000_0000]);   // 1(id) 1(sps) 0 0 010(=1) 1... padded
  const p = probe.parsePps(w);
  assert.equal(p.ok, true);
  assert.equal(p.slice_groups, 2);
  assert.equal(p.flmo, true);
  assert.equal(probe.parsePps(Buffer.from([0x67, 1, 2, 3])).ok, false);
  assert.equal(probe.parseSps(Buffer.from([0x68, 66, 0, 31, 0x80])).ok, false);
  assert.equal(probe.parseSps(Buffer.from([0x67, 66])).ok, false);
});

test('h264probe: avcC with several parameter sets and an extension', () => {
  const [s1, p1] = VECTORS.base31, [s2, p2] = VECTORS.high31;
  const a = hex(s1), b = hex(s2), c = hex(p1), d = hex(p2);
  const rec = Buffer.concat([
    Buffer.from([1, a[1], a[2], a[3], 0xff, 0xe2, 0, a.length]), a, Buffer.from([0, b.length]), b,
    Buffer.from([2, 0, c.length]), c, Buffer.from([0, d.length]), d,
    Buffer.from([0xfd, 0xf8, 0xf8, 0x00]),
  ]);
  const r = probe.parseAvcC(rec);
  assert.equal(r.ok, true);
  assert.equal(r.truncated, false);
  assert.equal(r.sps.length, 2);
  assert.equal(r.pps.length, 2);
  assert.equal(r.extension, 'fdf8f800');
  // the first SPS is the one that gets described
  assert.equal(probe.describeAvcC(rec).width, 800);
});
