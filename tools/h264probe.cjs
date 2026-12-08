'use strict';
/*
 * Liest die Parametersaetze (SPS, PPS, avcC) eines H.264-Stroms / reads the parameter sets (SPS, PPS, avcC) of an H.264 stream (beta.17).
 *
 * Wozu / why: the picture the iPhone sends must be something the cluster's decoder can show. The factory stream of the radio is Baseline 3.1; what
 * the iPhone really sends (profile, level, size, number of reference frames, B-frames, CABAC, the frame rate it announces) was a guess until the
 * radio wrote the first bytes of the avcC record into its event log (event "video config", up to 96 bytes). tools/diagnose.cjs decodes them with
 * this file. No dependency, nothing is written. Truncated input is read as far as it goes and says so ("truncated").
 *
 * Honest: this reads what the stream SAYS about itself. Whether the decoder of the cluster accepts it is only shown by a drive.
 */

/** the bytes of a NAL unit without the header byte and without emulation prevention bytes (00 00 03 -> 00 00) */
function rbsp(nal) {
  const out = [];
  let zeros = 0;
  for (let i = 1; i < nal.length; i++) {
    const c = nal[i];
    if (zeros >= 2 && c === 3) { zeros = 0; continue; }
    out.push(c);
    zeros = c === 0 ? zeros + 1 : 0;
  }
  return Buffer.from(out);
}

class Bits {
  constructor(buf) { this.b = buf; this.pos = 0; }
  get left() { return this.b.length * 8 - this.pos; }
  bit() {
    if (this.pos >= this.b.length * 8) throw new RangeError('end of data');
    const v = (this.b[this.pos >> 3] >> (7 - (this.pos & 7))) & 1;
    this.pos++;
    return v;
  }
  u(n) { let v = 0; for (let i = 0; i < n; i++) v = v * 2 + this.bit(); return v; }
  ue() {
    let zeros = 0;
    while (this.bit() === 0) if (++zeros > 32) throw new RangeError('bad exp-golomb code');
    return 2 ** zeros - 1 + (zeros ? this.u(zeros) : 0);
  }
  se() { const k = this.ue(); return k & 1 ? (k + 1) / 2 : 0 - k / 2; }   // 0 - x: never -0
  /** more data before the trailing bits (rbsp_trailing_bits: a 1 and zeros up to the byte end)? */
  moreData() {
    let last = this.b.length * 8 - 1;
    while (last >= 0 && !((this.b[last >> 3] >> (7 - (last & 7))) & 1)) last--;
    return this.pos < last;
  }
}

const HIGH_PROFILES = new Set([100, 110, 122, 244, 44, 83, 86, 118, 128, 138, 139, 134, 135]);

function skipScalingList(r, size) {
  let last = 8, next = 8;
  for (let j = 0; j < size; j++) {
    if (next !== 0) { next = (last + r.se() + 256) % 256; }
    last = next === 0 ? last : next;
  }
}

function skipHrd(r) {
  const cpb = r.ue();
  r.u(4); r.u(4);
  for (let i = 0; i <= cpb; i++) { r.ue(); r.ue(); r.u(1); }
  r.u(5); r.u(5); r.u(5); r.u(5);
}

function readVui(r, sps) {
  const vui = {};
  sps.vui = vui;
  if (r.u(1)) { const idc = r.u(8); vui.aspect_ratio_idc = idc; if (idc === 255) { vui.sar_width = r.u(16); vui.sar_height = r.u(16); } }
  if (r.u(1)) vui.overscan_appropriate = r.u(1);
  if (r.u(1)) {
    vui.video_format = r.u(3);
    vui.full_range = r.u(1);
    if (r.u(1)) { vui.colour_primaries = r.u(8); vui.transfer = r.u(8); vui.matrix = r.u(8); }
  }
  if (r.u(1)) { r.ue(); r.ue(); }
  if (r.u(1)) {
    const units = r.u(32), scale = r.u(32), fixed = r.u(1);
    vui.timing = { num_units_in_tick: units, time_scale: scale, fixed_frame_rate: fixed, fps: units ? scale / (2 * units) : null };
  }
  const nal = r.u(1);
  if (nal) skipHrd(r);
  const vcl = r.u(1);
  if (vcl) skipHrd(r);
  if (nal || vcl) r.u(1);
  vui.pic_struct_present = r.u(1);
  if (r.u(1)) {
    vui.motion_vectors_over_pic_boundaries = r.u(1);
    vui.max_bytes_per_pic_denom = r.ue();
    vui.max_bits_per_mb_denom = r.ue();
    vui.log2_max_mv_length_horizontal = r.ue();
    vui.log2_max_mv_length_vertical = r.ue();
    vui.num_reorder_frames = r.ue();
    vui.max_dec_frame_buffering = r.ue();
  }
}

/** one SPS NAL unit (with its header byte 0x67 or similar). Returns {ok, ...}; on a cut-off unit ok stays true for what was read and truncated is set. */
function parseSps(nal) {
  if (!nal || nal.length < 5 || (nal[0] & 0x1f) !== 7) return { ok: false, error: 'not an SPS' };
  const sps = { ok: true, truncated: false, profile_idc: nal[1], constraint_flags: nal[2], level_idc: nal[3] };
  // rbsp() drops the first byte it is given. Bytes 1..3 (profile, constraint flags, level) are fixed fields and never need emulation prevention, so
  // handing it the unit from byte 3 on drops the level byte and leaves exactly the RBSP that starts with seq_parameter_set_id.
  const q = new Bits(rbsp(nal.subarray(3)));
  try {
    sps.id = q.ue();
    sps.chroma_format_idc = 1;
    sps.bit_depth = 8;
    if (HIGH_PROFILES.has(sps.profile_idc)) {
      sps.chroma_format_idc = q.ue();
      if (sps.chroma_format_idc === 3) sps.separate_colour_plane = q.u(1);
      sps.bit_depth = 8 + q.ue();
      q.ue();
      q.u(1);
      if (q.u(1)) {
        sps.scaling_matrix = true;
        const n = sps.chroma_format_idc !== 3 ? 8 : 12;
        for (let i = 0; i < n; i++) if (q.u(1)) skipScalingList(q, i < 6 ? 16 : 64);
      }
    }
    sps.log2_max_frame_num = q.ue() + 4;
    sps.poc_type = q.ue();
    if (sps.poc_type === 0) sps.log2_max_poc_lsb = q.ue() + 4;
    else if (sps.poc_type === 1) {
      q.u(1); q.se(); q.se();
      const cycle = q.ue();
      for (let i = 0; i < cycle; i++) q.se();
    }
    sps.max_num_ref_frames = q.ue();
    sps.gaps_in_frame_num_allowed = q.u(1);
    const wMbs = q.ue() + 1, hMapUnits = q.ue() + 1;
    sps.frame_mbs_only = q.u(1);
    if (!sps.frame_mbs_only) sps.mb_adaptive_frame_field = q.u(1);
    sps.direct_8x8_inference = q.u(1);
    let crop = [0, 0, 0, 0];
    if (q.u(1)) crop = [q.ue(), q.ue(), q.ue(), q.ue()];
    const cropX = sps.chroma_format_idc === 0 ? 1 : (sps.chroma_format_idc === 3 ? 1 : 2);
    const cropY = (sps.chroma_format_idc === 1 ? 2 : 1) * (2 - sps.frame_mbs_only);
    sps.width = wMbs * 16 - cropX * (crop[0] + crop[1]);
    sps.height = (2 - sps.frame_mbs_only) * hMapUnits * 16 - cropY * (crop[2] + crop[3]);
    sps.cropped = crop.some((v) => v);
    if (q.u(1)) readVui(q, sps);
  } catch (e) {
    if (!(e instanceof RangeError)) throw e;
    sps.truncated = true;
  }
  return sps;
}

/** one PPS NAL unit */
function parsePps(nal) {
  if (!nal || nal.length < 3 || (nal[0] & 0x1f) !== 8) return { ok: false, error: 'not a PPS' };
  const pps = { ok: true, truncated: false };
  const r = new Bits(rbsp(nal));
  try {
    pps.id = r.ue();
    pps.sps_id = r.ue();
    pps.entropy = r.u(1) ? 'CABAC' : 'CAVLC';
    pps.bottom_field_pic_order = r.u(1);
    pps.slice_groups = r.ue() + 1;
    if (pps.slice_groups > 1) { pps.flmo = true; return pps; }   // slice groups (FMO): the rest is not read, it is not what a phone sends
    pps.num_ref_idx_l0_default = r.ue() + 1;
    pps.num_ref_idx_l1_default = r.ue() + 1;
    pps.weighted_pred = r.u(1);
    pps.weighted_bipred_idc = r.u(2);
    pps.pic_init_qp = 26 + r.se();
    pps.pic_init_qs = 26 + r.se();
    pps.chroma_qp_index_offset = r.se();
    pps.deblocking_filter_control = r.u(1);
    pps.constrained_intra_pred = r.u(1);
    pps.redundant_pic_cnt_present = r.u(1);
    if (r.moreData()) {
      pps.transform_8x8_mode = r.u(1);
      pps.scaling_matrix = r.u(1) === 1;   // the lists themselves are not read: whether a matrix is sent at all is what matters
    }
  } catch (e) {
    if (!(e instanceof RangeError)) throw e;
    pps.truncated = true;
  }
  return pps;
}

/** the avcC record (ISO 14496-15): [1, profile, compat, level, 0xfc|(lengthSize-1), 0xe0|numSps, (len16, sps)*, numPps, (len16, pps)*, extension?]. Cut-off input is read as far as it goes. */
function parseAvcC(buf) {
  if (!Buffer.isBuffer(buf) || buf.length < 7 || buf[0] !== 1) return { ok: false, error: 'not an avcC record' };
  const out = { ok: true, truncated: false, profile_idc: buf[1], compat: buf[2], level_idc: buf[3], length_size: (buf[4] & 3) + 1, sps: [], pps: [] };
  let at = 6;
  const nSps = buf[5] & 0x1f;
  for (let i = 0; i < nSps; i++) {
    if (at + 2 > buf.length) { out.truncated = true; return out; }
    const n = (buf[at] << 8) | buf[at + 1];
    at += 2;
    if (at + n > buf.length) { out.sps.push(buf.subarray(at)); out.truncated = true; return out; }
    out.sps.push(buf.subarray(at, at + n));
    at += n;
  }
  if (at >= buf.length) { out.truncated = true; return out; }
  const nPps = buf[at++];
  for (let i = 0; i < nPps; i++) {
    if (at + 2 > buf.length) { out.truncated = true; return out; }
    const n = (buf[at] << 8) | buf[at + 1];
    at += 2;
    if (at + n > buf.length) { out.pps.push(buf.subarray(at)); out.truncated = true; return out; }
    out.pps.push(buf.subarray(at, at + n));
    at += n;
  }
  if (at < buf.length) out.extension = buf.subarray(at).toString('hex');
  return out;
}

const PROFILE_NAMES = { 66: 'Baseline', 77: 'Main', 88: 'Extended', 100: 'High', 110: 'High 10', 122: 'High 4:2:2', 244: 'High 4:4:4 Predictive', 44: 'CAVLC 4:4:4 Intra' };

/** profile name; with constraint_set1 a Baseline stream is "Constrained Baseline" */
function profileName(idc, flags) {
  if (idc === 66 && flags & 0x40) return 'Constrained Baseline';
  if (idc === 100 && flags & 0x0c) return 'Constrained High';
  return PROFILE_NAMES[idc] || `profile ${idc}`;
}

/** level_idc 31 -> "3.1", 40 -> "4.0"; level 1b is level_idc 9, or level_idc 11 with constraint_set3 in Baseline/Main/Extended */
function levelText(idc, flags, profile) {
  if (idc === 9) return '1b';
  if (idc === 11 && (flags & 0x10) && (profile === 66 || profile === 77 || profile === 88)) return '1b';
  return (idc / 10).toFixed(1);
}

/**
 * A readable summary of an avcC record (Buffer, hex string, or a NAL unit sequence is NOT accepted: only avcC).
 * b_frames: true = the stream says it reorders pictures (B-frames or the like), false = it cannot (Baseline, or POC type 2, or no reordering announced),
 * null = it does not say (profile allows B-frames, POC type 0/1, no bitstream restriction in the VUI).
 */
function describeAvcC(input) {
  const buf = typeof input === 'string' ? (/^([0-9a-f]{2})+$/i.test(input) ? Buffer.from(input, 'hex') : null) : input;
  const avc = parseAvcC(buf);
  if (!avc.ok) return { ok: false, error: avc.error };
  const out = { ok: true, truncated: avc.truncated, profile_idc: avc.profile_idc, profile: profileName(avc.profile_idc, avc.compat), level_idc: avc.level_idc, level: levelText(avc.level_idc, avc.compat, avc.profile_idc), length_size: avc.length_size, sps_count: avc.sps.length, pps_count: avc.pps.length, extension: avc.extension || null };
  const sps = avc.sps.length ? parseSps(avc.sps[0]) : null;
  const pps = avc.pps.length ? parsePps(avc.pps[0]) : null;
  if (sps && sps.ok) {
    out.sps = sps;
    out.width = sps.width; out.height = sps.height;
    out.refs = sps.max_num_ref_frames;
    out.poc_type = sps.poc_type;
    out.frame_mbs_only = sps.frame_mbs_only;
    out.chroma_format_idc = sps.chroma_format_idc;
    out.bit_depth = sps.bit_depth;
    out.fps = sps.vui && sps.vui.timing ? sps.vui.timing.fps : null;
    out.reorder = sps.vui && sps.vui.num_reorder_frames !== undefined ? sps.vui.num_reorder_frames : null;
    if (sps.truncated) out.truncated = true;
  }
  if (pps && pps.ok) { out.pps = pps; out.entropy = pps.entropy; if (pps.truncated) out.truncated = true; }
  if (avc.profile_idc === 66 || (sps && sps.ok && sps.profile_idc === 66)) out.b_frames = false;
  else if (out.reorder !== null && out.reorder !== undefined) out.b_frames = out.reorder > 0;
  else if (sps && sps.ok && sps.poc_type === 2) out.b_frames = false;
  else out.b_frames = null;
  return out;
}

/** strips a start code (00 00 00 01 / 00 00 01) from the front of a NAL unit given as hex; returns a Buffer or null */
function nalFromHex(hex) {
  if (!/^([0-9a-f]{2})+$/i.test(hex || '')) return null;
  let nal = Buffer.from(hex, 'hex');
  if (nal.length > 4 && nal[0] === 0 && nal[1] === 0 && nal[2] === 0 && nal[3] === 1) nal = nal.subarray(4);
  else if (nal.length > 3 && nal[0] === 0 && nal[1] === 0 && nal[2] === 1) nal = nal.subarray(3);
  return nal;
}

/** an avcC record (length size 4) around one SPS and one PPS given as hex; null when one of them is missing or not hex */
function buildAvcC(spsHex, ppsHex) {
  const s = nalFromHex(spsHex), q = nalFromHex(ppsHex);
  if (!s || !q || s.length < 4 || !q.length) return null;
  return Buffer.concat([Buffer.from([1, s[1], s[2], s[3], 0xff, 0xe1, s.length >> 8, s.length & 255]), s, Buffer.from([1, q.length >> 8, q.length & 255]), q]);
}

/** a SPS given as hex (with or without the start code 00 00 00 01) */
function describeSpsHex(hex) {
  const nal = nalFromHex(hex);
  if (!nal) return { ok: false, error: 'no hex' };
  const sps = parseSps(nal);
  if (!sps.ok) return sps;
  return { ok: true, truncated: sps.truncated, profile_idc: sps.profile_idc, profile: profileName(sps.profile_idc, sps.constraint_flags), level_idc: sps.level_idc, level: levelText(sps.level_idc, sps.constraint_flags, sps.profile_idc), width: sps.width, height: sps.height, refs: sps.max_num_ref_frames, poc_type: sps.poc_type, sps };
}

module.exports = { rbsp, Bits, parseSps, parsePps, parseAvcC, describeAvcC, describeSpsHex, buildAvcC, nalFromHex, profileName, levelText };
