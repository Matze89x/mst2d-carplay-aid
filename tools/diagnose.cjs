#!/usr/bin/env node
'use strict';
/*
 * Diagnose der zurueckgebrachten Lauf-Ordner (ab beta.15) / diagnosis of the returned run folders (from beta.15).
 *
 *   node tools/diagnose.cjs <ordner> [<ordner> ...] [--lang de|en|both] [--json] [--write-conf <datei>] [--tables] [--variant w|tetesh]
 *
 * <ordner>: ein Lauf-Ordner (sd_lauf<N>_<KENNUNG>) oder ein Ordner, der solche Lauf-Ordner enthaelt (zum Beispiel der Ordner "logs" der SD-Karte).
 * Gelesen werden die Dateien, die der Dauer-Logger der Karte kopiert (hook_mst2-eu-*, journal_boot.txt, herzschlag.txt, ...). Nichts wird veraendert.
 * Ausgabe: je Lauf eine Tabelle der Schritte der Kette (Telefon -> CarPlay -> Bild -> Videoteil -> Kombi) mit PASS / FAIL / UNKNOWN und der ERSTE Schritt,
 * der nicht geklappt hat. Mit dem Mitschnitt des Werksstroms (hook_mst2-eu-factory-ts.log) zusaetzlich die daraus abgeleiteten Zahlen und eine fertige
 * Datei mst2-eu-ts.conf (--write-conf), die auf der Karte im Ordner mst2d-carplay-aid liegt und den Strom ohne neuen Bau umstellt.
 *
 * Ab beta.17 zusaetzlich der Abschnitt "Bildqualitaet" (Schritte q1..q11): was das iPhone sendet (Profil, Groesse, Bildrate aus der SPS im Ereignisprotokoll, gelesen von
 * tools/h264probe.cjs), ob es in den Kanal passt, ob etwas verloren ging und wieder gut gemacht wurde, ob die Warteschlange ueberlief. docs/BILDQUALITAET.md.
 * Since beta.17 also the section "picture quality" (steps q1..q11): what the iPhone sends (profile, size, frame rate from the SPS in the event log), whether it fits the channel,
 * whether anything was lost and made good again, whether the queue overflowed.
 *
 * Ehrlich: Das Werkzeug liest nur, was die Teile im Radio gezaehlt haben. Ob das Kombi das Bild zeigt, sieht nur ein Mensch (immer "UNKNOWN" im Werkzeug).
 * Honest: the tool only reads what the parts in the radio counted. Whether the cluster shows the picture is only seen by a person (always UNKNOWN here).
 */

const fs = require('node:fs');
const path = require('node:path');
const probe = require('./h264probe.cjs');

const PASS = 'PASS', FAIL = 'FAIL', UNKNOWN = 'UNKNOWN', SKIP = 'SKIP';

// ---------------------------------------------------------------- reading

function readText(file) {
  try {
    const buf = fs.readFileSync(file);
    return buf.length > 4 * 1024 * 1024 ? buf.subarray(0, 4 * 1024 * 1024).toString('latin1') : buf.toString('latin1');
  } catch { return null; }
}

/** "# mst2-eu stage v1 <part> t=<ms>" + name=value lines */
function parseStage(text) {
  if (typeof text !== 'string') return null;
  const lines = text.split(/\r?\n/);
  const head = /^# mst2-eu stage v1 (\w+) t=(\d+)/.exec(lines[0] || '');
  if (!head) return null;
  const values = {};
  for (const line of lines.slice(1)) {
    const m = /^([a-z0-9_]+)=(\d+)$/.exec(line.trim());
    if (m) values[m[1]] = Number(m[2]);
  }
  return { part: head[1], t: Number(head[2]), values };
}

/** "t=<ms> <part> <text>[ <number>]"; hex events: "... n=<len> hex=<hex>" */
function parseEvents(text) {
  const events = [];
  if (typeof text !== 'string') return events;
  for (const raw of text.split(/\r?\n/)) {
    const m = /^t=(\d+) (\w+) (.*)$/.exec(raw);
    if (!m) continue;
    let body = m[3], number = null, hex = null;
    const h = /^(.*?) n=(\d+) hex=([0-9a-f]*)$/.exec(body);
    if (h) { body = h[1]; hex = h[3]; number = Number(h[2]); }
    else {
      const n = /^(.*[^\d\s]) (\d+)$/.exec(body);
      if (n) { body = n[1]; number = Number(n[2]); }
    }
    events.push({ t: Number(m[1]), part: m[2], text: body.trim(), number, hex });
  }
  return events;
}

function parseJournal(text) {
  if (typeof text !== 'string') return null;
  const m = /^J1 ([POT]) (\d\d) (.) ([0-9A-F]{4})\n?$/.exec(text.replace(/\r/g, ''));
  if (!m) return { valid: false, raw: text.trim().slice(0, 40) };
  let h = 0x5a5a;
  const head = `J1 ${m[1]} ${m[2]} ${m[3]} `;
  for (let i = 0; i < head.length; i++) h = (h * 31 + head.charCodeAt(i)) & 0xffff;
  return { valid: h.toString(16).toUpperCase().padStart(4, '0') === m[4], phase: m[1], boots: Number(m[2]), reason: m[3] };
}

/** beta.18 (dcc_ap.h): "A1 <level 0-3|X> <cap> <strikes> <open> <starts> <check>" - the levels of the CarPlay hooks; same check value rule as the C code (start 0xA5A5) */
function parseApJournal(text) {
  if (typeof text !== 'string') return null;
  const raw = text.replace(/\r/g, '');
  const m = /^A1 ([0-3X]) ([0-3]) (\d) ([01]) (\d\d) ([0-9A-F]{4})\n?$/.exec(raw);
  if (!m) return { valid: false, raw: raw.trim().slice(0, 40) };
  let h = 0xa5a5;
  const head = `A1 ${m[1]} ${m[2]} ${m[3]} ${m[4]} ${m[5]} `;
  for (let i = 0; i < head.length; i++) h = (h * 31 + head.charCodeAt(i)) & 0xffff;
  return { valid: h.toString(16).toUpperCase().padStart(4, '0') === m[6], level: m[1], cap: Number(m[2]), strikes: Number(m[3]), open: m[4] === '1', starts: Number(m[5]) };
}

/** beta.18: lines "s<starts> t=<ms> L<level> <text>[ <number>]" of /persistence/mst2-eu-ap.log (older file first) */
function parseApLog(...texts) {
  const lines = [];
  for (const text of texts) {
    if (typeof text !== 'string') continue;
    for (const raw of text.split(/\r?\n/)) {
      const m = /^s(\d+) t=(\d+) L([0-3X]) (.*)$/.exec(raw);
      if (!m) continue;
      const n = /^(.*[^\d\s]) (\d+)$/.exec(m[4]);
      lines.push({ starts: Number(m[1]), t: Number(m[2]), level: m[3], text: (n ? n[1] : m[4]).trim(), number: n ? Number(n[2]) : null });
    }
  }
  return lines;
}

/** seconds of a run from the heartbeat cycle: 5 s for the first 120 cycles, then 15 s (see delphi_aktion.sh.vorlage) */
function cycleSeconds(cycle) { return cycle <= 120 ? cycle * 5 : 600 + (cycle - 120) * 15; }

function loadRun(dir) {
  const files = fs.readdirSync(dir);
  const get = (name) => readText(path.join(dir, name));
  const run = { dir, name: path.basename(dir), stage: {}, events: [], guardNotes: [], files };
  const m = /^sd_lauf(\d+)_([0-9A-Fa-f]+)$/.exec(run.name);
  run.number = m ? Number(m[1]) : null;
  run.id = m ? m[2] : null;
  for (const f of files) {
    const s = /^hook_mst2-eu-stage-(\w+)\.txt$/.exec(f);
    if (s) { const parsed = parseStage(get(f)); if (parsed) run.stage[parsed.part] = parsed; }
  }
  run.events = parseEvents(get('hook_mst2-eu-stage-events.log'));
  const guard = get('hook_mst2-eu-rgi.log');
  if (guard) for (const line of guard.split(/\r?\n/)) { const g = /^guard (\w+): (.*)$/.exec(line); if (g) run.guardNotes.push({ part: g[1], text: g[2] }); }
  run.guardRaw = guard;
  const hb = /Zyklus=(\d+) von (\d+)/.exec(get('herzschlag.txt') || '');
  if (hb) { run.cycle = Number(hb[1]); run.cycleMax = Number(hb[2]); run.seconds = cycleSeconds(run.cycle); }
  run.journal = parseJournal(get('journal_boot.txt'));
  run.apJournal = parseApJournal(get('journal_ap.txt'));
  run.apLog = parseApLog(get('protokoll_ap_alt.txt'), get('protokoll_ap.txt'));
  run.factoryText = get('hook_mst2-eu-factory-ts.log');
  run.hasAnyHook = files.some((f) => /^hook_mst2-eu-/.test(f));
  run.hasStage = Object.keys(run.stage).length > 0;
  return run;
}

function findRuns(inputs) {
  const runs = [];
  const seen = new Set();
  const add = (dir) => { const real = path.resolve(dir); if (!seen.has(real)) { seen.add(real); try { runs.push(loadRun(real)); } catch { /* unreadable */ } } };
  const looksLikeRun = (dir) => { try { return fs.readdirSync(dir).some((f) => /^(herzschlag\.txt|hook_mst2-eu-.*|START_.*\.txt|journal_boot\.txt|journal_ap\.txt)$/.test(f)); } catch { return false; } };
  const walk = (dir, depth) => {
    if (looksLikeRun(dir)) { add(dir); return; }
    if (depth <= 0) return;
    let entries = [];
    try { entries = fs.readdirSync(dir, { withFileTypes: true }); } catch { return; }
    for (const e of entries) if (e.isDirectory()) walk(path.join(dir, e.name), depth - 1);
  };
  for (const input of inputs) walk(input, 4);
  runs.sort((a, b) => (a.number ?? 1e9) - (b.number ?? 1e9) || a.name.localeCompare(b.name));
  return runs;
}

// ---------------------------------------------------------------- the factory capture -> profile

const median = (a) => { if (!a.length) return null; const s = [...a].sort((x, y) => x - y); return s[s.length >> 1]; };
const mode = (a) => { const c = new Map(); for (const v of a) c.set(v, (c.get(v) || 0) + 1); let best = null, n = 0; for (const [v, k] of c) if (k > n || (k === n && v > best)) { best = v; n = k; } return best; };

function hexBytes(hex) { return /^([0-9a-f]{2})+$/i.test(hex || '') ? Buffer.from(hex, 'hex') : null; }

/** PAT packet -> PID of the PMT (first program != 0); PMT packet -> {pcr, streams:[{type,pid}], descriptorBytes} */
function readPat(packet) {
  if (!packet || packet.length < 188 || packet[0] !== 0x47) return null;
  let at = 4;
  if (packet[3] & 0x20) at += 1 + packet[4];
  at += 1 + packet[at];
  if (packet[at] !== 0) return null;
  const length = ((packet[at + 1] & 0x0f) << 8) | packet[at + 2];
  for (let k = at + 8; k + 4 <= at + 3 + length - 4 && k + 4 <= 188; k += 4) {
    const program = (packet[k] << 8) | packet[k + 1];
    if (program) return ((packet[k + 2] & 0x1f) << 8) | packet[k + 3];
  }
  return null;
}
function readPmt(packet) {
  if (!packet || packet.length < 188 || packet[0] !== 0x47) return null;
  let at = 4;
  if (packet[3] & 0x20) at += 1 + packet[4];
  at += 1 + packet[at];
  if (packet[at] !== 2) return null;
  const length = ((packet[at + 1] & 0x0f) << 8) | packet[at + 2];
  const end = Math.min(at + 3 + length - 4, 188);
  const pcr = ((packet[at + 8] & 0x1f) << 8) | packet[at + 9];
  const info = ((packet[at + 10] & 0x0f) << 8) | packet[at + 11];
  const streams = [];
  let k = at + 12 + info, descriptors = 0;
  while (k + 5 <= end) {
    const type = packet[k], pid = ((packet[k + 1] & 0x1f) << 8) | packet[k + 2], es = ((packet[k + 3] & 0x0f) << 8) | packet[k + 4];
    streams.push({ type, pid, descriptors: es });
    descriptors += es;
    k += 5 + es;
  }
  return { pcr, streams, descriptorBytes: descriptors };
}

const TS_DEFAULTS = { pat_pid: 0, pmt_pid: 0x10, pcr_pid: 0x1000, video_pid: 0x11, block_packets: 34, block_ms: 13, lead_ms: 320, pes_dts: 1, key_rai: 0, psi_repeat: 0, pmt_descriptors: 1 };

function parseKV(line) { const o = {}; for (const m of line.matchAll(/(\w+)=(-?[0-9a-f]+)/g)) o[m[1]] = m[2]; return o; }

/** Derives the numbers of dcc_tsf (and the settings file) from the capture of the factory stream (beta.13 format, see docs/MITSCHNITT.md). */
function deriveProfile(text) {
  const out = { ok: false, notes: [], derived: {}, evidence: {} };
  if (typeof text !== 'string' || !text.includes('factory-stream capture')) { out.notes.push('no capture'); return out; }
  const writes = [], pcrs = [], pes = [], blobs = {};
  let isoSlot = null, clockNone = /clock=none/.test(text.split('\n')[0]);
  for (const line of text.split(/\r?\n/)) {
    const tag = line[0];
    if (tag === 'O' && / iso=1/.test(line)) { const kv = parseKV(line); if (isoSlot === null) isoSlot = kv.slot; }
    else if (tag === 'B' && /what=(PAT|PMT|SPS|PPS)/.test(line)) { const what = /what=(\w+)/.exec(line)[1]; const hex = /hex=([0-9a-f]+)/.exec(line); const kv = parseKV(line.replace(/hex=\S+/, '')); if (hex && !blobs[what]) blobs[what] = { hex: hex[1], pid: parseInt(kv.pid, 16) }; }
    else if (tag === 'W') { const kv = parseKV(line.replace(/pids=\S*/, '')); const pids = {}; const p = /pids=(\S*)/.exec(line); if (p) for (const item of p[1].split(',')) { const [k, v] = item.split(':'); if (k && v) pids[k] = Number(v); } writes.push({ t: Number(kv.t), n: Number(kv.n), pk: Number(kv.pk), pids, slot: kv.slot }); }
    else if (tag === 'C') { const kv = parseKV(line); pcrs.push({ t: Number(kv.t), pid: parseInt(kv.pid, 16), pcr: Number(kv.pcr), idx: Number(kv.pk), disc: Number(kv.disc), write: writes.length }); }
    else if (tag === 'P') { const kv = parseKV(line.replace(/nal=\S*/, '')); const nal = /nal=(\S*)/.exec(line); pes.push({ t: Number(kv.t), pid: parseInt(kv.pid, 16), sid: kv.sid, pts: kv.pts === undefined ? null : Number(kv.pts), dts: / dts=(\d+)/.test(line) ? Number(/ dts=(\d+)/.exec(line)[1]) : null, rai: Number(kv.rai), nal: nal ? nal[1].split(',') : [], pcr: pcrs.length ? pcrs[pcrs.length - 1].pcr : null }); }
  }
  const d = out.derived;
  // The factory of the tester's radio writes every TS packet as two writes (4 bytes header + 184 bytes payload) and in bursts (capture of beta.15). Then the packets
  // per write, the write times and the writes between two PATs say nothing about blocks, and numbers made of them (block of 0 packets, 1 ms, a PAT every 299
  // writes) would only be refused by the radio. Such a capture gives PIDs, descriptors and the tables, not the pacing.
  const aligned = writes.filter((w) => w.pk > 0 && w.n === w.pk * 188).length;
  const fragmented = writes.length >= 6 && aligned * 2 < writes.length;
  if (fragmented) out.notes.push('the factory writes every TS packet in pieces (header and payload separately): packets per block, block time from the write times and PAT repetition are NOT derivable from this capture; use the rate counters (docs/VIDEOPROFIL.md)');
  if (blobs.PAT) { const pat = hexBytes(blobs.PAT.hex); const pmtPid = readPat(pat); if (pmtPid !== null) d.pmt_pid = pmtPid; d.pat_pid = blobs.PAT.pid; out.evidence.pat_hex = blobs.PAT.hex; }
  if (blobs.PMT) {
    const pmt = readPmt(hexBytes(blobs.PMT.hex));
    if (pmt) {
      d.pcr_pid = pmt.pcr;
      const video = pmt.streams.find((s) => s.type === 0x1b) || pmt.streams[0];
      if (video) { d.video_pid = video.pid; if (video.type !== 0x1b) out.notes.push(`video stream type is 0x${video.type.toString(16)} (not 0x1b H.264)`); }
      d.pmt_descriptors = pmt.descriptorBytes > 0 ? 1 : 0;
      d.pmt_pid = d.pmt_pid ?? blobs.PMT.pid;
    }
    out.evidence.pmt_hex = blobs.PMT.hex;
  }
  const pcrOwn = pcrs.filter((p) => d.pcr_pid === undefined || p.pid === d.pcr_pid);
  // block interval from the PCR itself (27 MHz), packets per block from the packet index of consecutive PCRs inside one write
  const steps = [], gaps = [];
  for (let i = 1; i < pcrOwn.length; i++) {
    if (pcrOwn[i].disc) continue;
    const dt = (pcrOwn[i].pcr - pcrOwn[i - 1].pcr) / 27000;
    if (dt >= 1 && dt <= 100) steps.push(Math.round(dt));
    if (!fragmented && pcrOwn[i].write === pcrOwn[i - 1].write && pcrOwn[i].idx > pcrOwn[i - 1].idx) gaps.push(pcrOwn[i].idx - pcrOwn[i - 1].idx);
  }
  if (steps.length >= 5) { d.block_ms = mode(steps); out.evidence.block_ms_samples = steps.length; }
  else if (!fragmented && writes.length >= 5 && !clockNone) { const dts = []; for (let i = 1; i < writes.length; i++) { const dt = writes[i].t - writes[i - 1].t; if (dt > 0 && dt < 200) dts.push(dt); } if (dts.length >= 4) { d.block_ms = median(dts); out.notes.push('block_ms from the write times (no usable PCR steps)'); } }
  if (gaps.length >= 3) d.block_packets = mode(gaps);
  else if (!fragmented && writes.length >= 3) { d.block_packets = mode(writes.map((w) => w.pk)); out.notes.push('block_packets from the packets per write (one PCR per write assumed)'); }
  // the PTS runs ahead of the clock: lead = PTS - PCR/300 at the moment of the access unit
  const leads = pes.filter((p) => p.pts !== null && p.pcr !== null).map((p) => (p.pts - p.pcr / 300) / 90).filter((v) => v > -2000 && v < 5000);
  if (leads.length >= 3) { d.lead_ms = Math.round(median(leads) / 10) * 10; out.evidence.lead_samples = leads.length; }
  const videoPes = pes.filter((p) => d.video_pid === undefined || p.pid === d.video_pid);
  if (videoPes.length >= 3) {
    d.pes_dts = videoPes.filter((p) => p.dts !== null).length * 2 > videoPes.length ? 1 : 0;
    const key = videoPes.filter((p) => p.nal.includes('5'));
    if (key.length) d.key_rai = key.filter((p) => p.rai).length * 2 > key.length ? 1 : 0;
    out.evidence.nal_sequence = videoPes.slice(0, 6).map((p) => p.nal.join(',')).join(' | ');
    out.evidence.has_aud = videoPes.some((p) => p.nal[0] === '9');
    if (out.evidence.has_aud) out.notes.push('the factory stream carries an access unit delimiter (NAL 9) in front of every access unit; our profile writes none (not needed for the cluster of the reference project, but a difference)');
    const sizes = videoPes.map((p) => p.sid).filter(Boolean);
    if (sizes.length && !sizes.every((s) => s === sizes[0])) out.notes.push('several PES stream ids seen');
  }
  // PAT repeated? PAT-carrying writes after the first one
  const patWrites = writes.map((w, i) => ({ w, i })).filter((x) => (x.w.pids['0'] || 0) > 0);
  if (!fragmented && writes.length >= 6) {
    if (patWrites.length <= 1) d.psi_repeat = 0;
    else { const gapsW = []; for (let i = 1; i < patWrites.length; i++) gapsW.push(patWrites[i].i - patWrites[i - 1].i); d.psi_repeat = median(gapsW); }
    out.evidence.pat_writes = patWrites.length;
  }
  // never offer a number the parser of the radio refuses (dcc_tsconf.h / dcc_tsf.c): the whole file would be rejected
  const LIMITS = { block_packets: [4, 64], block_ms: [1, 100], psi_repeat: [0, 250], lead_ms: [0, 5000] };
  for (const [k, [lo, hi]] of Object.entries(LIMITS)) if (d[k] !== undefined && !(Number.isFinite(d[k]) && d[k] >= lo && d[k] <= hi)) { out.notes.push(`${k}=${d[k]} is outside ${lo}..${hi}: dropped`); delete d[k]; }
  if (clockNone) out.notes.push('the clock of the radio was not readable: write times are 0, only PCR/PTS based numbers are usable');
  out.evidence.writes = writes.length; out.evidence.pcr_lines = pcrs.length; out.evidence.pes_lines = pes.length;
  const paramSets = factoryParamSets(text, blobs);
  if (paramSets.sps_hex) out.evidence.sps_hex = paramSets.sps_hex;
  if (paramSets.pps_hex) out.evidence.pps_hex = paramSets.pps_hex;
  out.evidence.iso_slot = isoSlot;
  out.ok = Object.keys(d).length >= 3;
  if (!out.ok) out.notes.push('too little data in the capture to derive numbers');
  return out;
}

/** Pacing numbers of the stream that a related project (tetesh/mst2-delphi-mod, Android Auto, cluster 5NA 920 790 D) reports to run in a car:
 *  34-packet blocks every 13 ms, time stamps 840 ms ahead of the clock (the 812 ms budget of its sender rounded up to its 40 ms grid), PTS and DTS equal,
 *  PAT/PMT with every access unit (about every 3 blocks at 25 frames per second here). The PIDs and the PAT/PMT sections of the capture of the tester's
 *  radio are byte for byte the ones of that project (checked 2026-12-08), so only the pacing differs from the factory-derived file. Used as a second try. */
const TETESH_LIKE = { block_packets: 34, block_ms: 13, lead_ms: 840, pes_dts: 1, psi_repeat: 3, pmt_descriptors: 1 };

function confText(profile, withTables, variant) {
  const alt = variant === 'tetesh';
  const d = alt ? { ...profile.derived, ...TETESH_LIKE } : profile.derived, hexs = (n) => `0x${n.toString(16)}`;
  if (alt) withTables = true;
  const lines = alt
    ? ['# mst2-eu-ts.conf ALTERNATIVE (beta.17) - "tetesh-like" pacing, PIDs and PAT/PMT from the capture of the factory stream of this radio. Use ONLY when told to.',
      '# ALTERNATIVE: Takt wie bei einem verwandten, im Auto laufenden Projekt (34 Pakete je 13 ms, Vorlauf 840 ms, PAT/PMT etwa je Bild). Nur nehmen, wenn dazu aufgefordert. Ein Fehler in einer Zeile: die ganze Datei wird abgelehnt.', 'profile=w']
    : ['# mst2-eu-ts.conf - derived from the capture of the factory stream by tools/diagnose.cjs (beta.15). Put it into the folder mst2d-carplay-aid on the SD card.',
      '# Abgeleitet aus dem Mitschnitt des Werksstroms. Datei in den Ordner mst2d-carplay-aid der SD-Karte legen. Ein Fehler in einer Zeile: die ganze Datei wird abgelehnt (steht im Log).', 'profile=w'];
  for (const k of ['pat_pid', 'pmt_pid', 'pcr_pid', 'video_pid']) if (d[k] !== undefined) lines.push(`${k}=${hexs(d[k])}`);
  for (const k of ['block_packets', 'block_ms', 'psi_repeat', 'pes_dts', 'key_rai', 'pmt_descriptors']) if (d[k] !== undefined && d[k] !== null) lines.push(`${k}=${d[k]}`);
  if (d.lead_ms !== undefined) lines.push(`lead_ms=${d.lead_ms}`);
  if (profile.evidence.pat_hex && profile.evidence.pmt_hex) {
    const pre = withTables ? '' : '# ';
    lines.push(`${pre}pat_hex=${profile.evidence.pat_hex}`, `${pre}pmt_hex=${profile.evidence.pmt_hex}`);
    if (!withTables) lines.push('# (pat_hex / pmt_hex: remove the "# " in front of BOTH lines to take PAT and PMT over byte for byte / beide "# " entfernen, um PAT und PMT 1:1 zu uebernehmen)');
  }
  return lines.join('\n') + '\n';
}

// ---------------------------------------------------------------- the chain

const L = (de, en) => ({ de, en });
const fmt = (v) => (v === undefined ? '-' : String(v));

/** value of a counter, or undefined when that part wrote no stage file */
function val(run, part, key) { const s = run.stage[part]; return s && key in s.values ? s.values[key] : (s ? 0 : undefined); }
function hasEvent(run, part, sub) { return run.events.some((e) => (!part || e.part === part) && e.text.includes(sub)); }
function eventsOf(run, part, sub) { return run.events.filter((e) => (!part || e.part === part) && e.text.includes(sub)); }
function guardNote(run, part, sub) { return run.guardNotes.some((g) => (!part || g.part === part) && g.text.includes(sub)); }

const FAIL_CODES = {
  airplay: { 1: L('kein Sitzungsschluessel erfasst', 'no session key captured'), 2: L('ServerSocketOpen fehlt im CarPlay-Programm', 'ServerSocketOpen missing in the CarPlay program'), 3: L('Videoteil konnte nicht beginnen (Crypto-Funktionen oder gemeinsamer Speicher)', 'ingress could not begin (crypto functions or shared memory)'), 4: L('Socket konnte nicht geoeffnet werden', 'socket could not be opened'), 5: L('Faden konnte nicht gestartet werden', 'thread could not be started') },
  end: { 1: L('Anschluss wurde geschlossen, bevor das Telefon sich verband', 'the port closed before the phone connected'), 2: L('das Telefon hat den Strom beendet', 'the phone closed the stream'), 3: L('Lesefehler', 'read error'), 4: L('der Parser hat Daten abgelehnt', 'the parser refused data') },
};
const STOP_NAMES = { stop_slot_reset: L('gemeinsamer Speicher zurueckgesetzt', 'shared slot reset'), stop_phone_stopped: L('das Telefon hat das Bild beendet', 'the phone stopped the video'), stop_no_frames_2s: L('2 s kein neues Bild', 'no new frame for 2 s'), stop_write_failed: L('Schreiben nach isoTX fehlgeschlagen', 'writing to isoTX failed'), stop_packetizer: L('Fehler im Paketierer', 'packetizer error'), stop_kill_switch: L('Notfalldatei', 'kill switch file'), stop_isotx_closed: L('isoTX geschlossen', 'isoTX closed') };

/** Each step: {id, group, title, state, evidence, hint}. A step needs the earlier steps of its group. */
function evaluate(run, followers) {
  const steps = [];
  const add = (group, id, title, state, evidence, hint) => steps.push({ group, id, title, state, evidence: evidence || L('', ''), hint: hint || null });
  const noStage = !run.hasStage;
  const u = (cond) => (cond === undefined ? UNKNOWN : cond ? PASS : FAIL);

  // ---- general
  if (run.seconds !== undefined) {
    const mins = Math.round(run.seconds / 60);
    add('G', 'run', L('Das Radio lief (Mitschnitt vorhanden)', 'The radio ran (log present)'), PASS, L(`Logger-Zyklus ${run.cycle} von ${run.cycleMax}, etwa ${mins} min`, `logger cycle ${run.cycle} of ${run.cycleMax}, about ${mins} min`));
  } else add('G', 'run', L('Das Radio lief (Mitschnitt vorhanden)', 'The radio ran (log present)'), UNKNOWN, L('keine herzschlag.txt im Ordner', 'no herzschlag.txt in the folder'));
  const jr = run.journal;
  if (!jr) add('G', 'journal', L('Boot-Schleifen-Schutz (Journal)', 'Boot-loop breaker (journal)'), UNKNOWN, L('kein journal_boot.txt (beta.14 oder neuer schreibt es)', 'no journal_boot.txt (beta.14 or newer writes it)'));
  else if (!jr.valid) add('G', 'journal', L('Boot-Schleifen-Schutz (Journal)', 'Boot-loop breaker (journal)'), FAIL, L(`Journal ungueltig: "${jr.raw || ''}"`, `journal invalid: "${jr.raw || ''}"`), L('Das Journal ist beschaedigt; die Teile laufen dann wie vor beta.14. Datei mst2-eu-rearm anlegen.', 'The journal is damaged; the parts then behave like before beta.14. Create the file mst2-eu-rearm.'));
  else if (jr.phase === 'T') add('G', 'journal', L('Boot-Schleifen-Schutz (Journal)', 'Boot-loop breaker (journal)'), FAIL, L(`ausgeloest (Phase T, ${jr.boots} Starts ohne Bestaetigung, Grund ${jr.reason}): alle Teile sind AUS`, `tripped (phase T, ${jr.boots} unconfirmed boots, reason ${jr.reason}): every part is OFF`), L('Das Radio ist mehrfach nicht stabil hochgekommen. Erst Ursache klaeren, dann Datei mst2-eu-rearm anlegen.', 'The radio did not come up stable several times. Find the cause first, then create the file mst2-eu-rearm.'));
  else add('G', 'journal', L('Boot-Schleifen-Schutz (Journal)', 'Boot-loop breaker (journal)'), PASS, L(`Phase ${jr.phase === 'P' ? 'P (Probelauf)' : 'O (bestaetigt)'}, ${jr.boots} Start(s) ohne Bestaetigung`, `phase ${jr.phase === 'P' ? 'P (trial run)' : 'O (confirmed)'}, ${jr.boots} unconfirmed boot(s)`));
  // beta.18: the levels of the CarPlay hooks (journal and persistent log on the radio; they survive every restart)
  const apj = run.apJournal, apLog = run.apLog || [];
  const apTitle = L('Stufen der CarPlay-Haken (Journal)', 'Levels of the CarPlay hooks (journal)');
  if (!apj) add('G', 'levels', apTitle, UNKNOWN, L('kein journal_ap.txt (beta.18 oder neuer schreibt es)', 'no journal_ap.txt (beta.18 or newer writes it)'));
  else if (!apj.valid) add('G', 'levels', apTitle, FAIL, L(`Journal ungueltig: "${apj.raw || ''}"`, `journal invalid: "${apj.raw || ''}"`), L('Das Journal ist beschaedigt; der naechste Start beginnt wieder bei Stufe 0.', 'The journal is damaged; the next start begins again at level 0.'));
  else {
    const count = (sub) => apLog.filter((x) => x.text.includes(sub)).length;
    const good = count('attempt GOOD'), bad = count('attempt BAD'), unfinished = count('the last attempt never ended');
    const lastTry = [...apLog].reverse().find((x) => /^attempt (GOOD|BAD)/.test(x.text));
    const lvl = apj.level === 'X' ? 'AUS' : apj.level, lvlEn = apj.level === 'X' ? 'OFF' : apj.level;
    const lowered = apj.level === 'X' || apj.cap < 3 || apj.strikes > 0 || unfinished > 0 || bad > 0;
    add('G', 'levels', apTitle, lowered ? FAIL : PASS,
      L(`naechste Verbindung auf Stufe ${lvl} (Obergrenze ${apj.cap}), Fehlversuche in Folge ${apj.strikes}${apj.open ? ', ein Versuch ist noch offen' : ''}, Starts ${apj.starts}; Protokoll: ${good} gut, ${bad} schlecht, ${unfinished}x ohne Ende (Absturz/Reset)${lastTry ? `, letzte Verbindung ${lastTry.text.startsWith('attempt GOOD') ? 'gut' : 'schlecht'} nach ${fmt(lastTry.number)} s` : ''}`,
        `next connection at level ${lvlEn} (cap ${apj.cap}), strikes in a row ${apj.strikes}${apj.open ? ', one attempt is still open' : ''}, starts ${apj.starts}; log: ${good} good, ${bad} bad, ${unfinished}x never ended (crash/reset)${lastTry ? `, last connection ${lastTry.text.startsWith('attempt GOOD') ? 'good' : 'bad'} after ${fmt(lastTry.number)} s` : ''}`),
      apj.level === 'X' ? L('Die Haken sind AUS (zwei schlechte Verbindungen oder zwei Abbrueche auf Stufe 0): das Radio zeigt das Werk-CarPlay. In protokoll_ap.txt stehen die Sekunden jeder Verbindung; "never ended" heisst Absturz oder Reset waehrend einer Verbindung.', 'The hooks are OFF (two bad connections or two unfinished attempts at level 0): the radio shows its stock CarPlay. protokoll_ap.txt has the seconds of every connection; "never ended" means a crash or reset during a connection.')
        : lowered ? L('Eine Stufe war nicht gut: protokoll_ap.txt nennt die Verbindung (Sekunden, Stufe). Die Obergrenze sperrt die gescheiterte Stufe, bis neu eingerichtet wird (Datei mst2-eu-rearm).', 'A level was not good: protokoll_ap.txt names the connection (seconds, level). The cap blocks the failed level until it is set up again (file mst2-eu-rearm).') : null);
  }
  const off = run.guardNotes.filter((g) => /part off|kill switch|boot-loop breaker|strike|did not end cleanly|pass-through/.test(g.text));
  if (run.guardRaw === null || run.guardRaw === undefined) add('G', 'guard', L('Selbstschutz der Teile', 'Self-protection of the parts'), UNKNOWN, L('kein hook_mst2-eu-rgi.log', 'no hook_mst2-eu-rgi.log'));
  else {
    const hard = off.filter((g) => /part off|kill switch|boot-loop breaker: part off|3 starts/.test(g.text));
    add('G', 'guard', L('Selbstschutz der Teile', 'Self-protection of the parts'), hard.length ? FAIL : PASS,
      hard.length ? L(`Teil(e) abgeschaltet: ${[...new Set(hard.map((g) => g.part + ': ' + g.text))].slice(0, 4).join('; ')}`, `part(s) switched off: ${[...new Set(hard.map((g) => g.part + ': ' + g.text))].slice(0, 4).join('; ')}`) : L(`${off.length} Hinweis(e), nichts abgeschaltet`, `${off.length} note(s), nothing switched off`),
      hard.length ? L('Ein Teil hat sich selbst abgeschaltet (Notfalldatei, Absturz-Serie oder Boot-Schleifen-Schutz): erst dessen Grund klaeren.', 'A part switched itself off (kill switch, crash series or boot-loop breaker): clarify its reason first.') : null);
  }
  if (noStage) add('G', 'stage', L('beta.15-Diagnosedateien vorhanden', 'beta.15 diagnosis files present'), FAIL, L('keine hook_mst2-eu-stage-*.txt im Ordner', 'no hook_mst2-eu-stage-*.txt in the folder'), L('Lief die beta.15-Karte? Die Zaehler gibt es erst ab beta.15; sonst ist hier nur die Selbstschutz-Auswertung moeglich.', 'Was the beta.15 card used? The counters exist from beta.15 on; otherwise only the self-protection part can be evaluated here.'));
  else add('G', 'stage', L('beta.15-Diagnosedateien vorhanden', 'beta.15 diagnosis files present'), PASS, L(`Teile mit Zaehlern: ${Object.keys(run.stage).sort().join(', ')}`, `parts with counters: ${Object.keys(run.stage).sort().join(', ')}`));

  // ---- guidance (text, arrows, distance)
  const guide = [];
  const gs = (id, title, state, evidence, hint) => guide.push({ group: 'A', id, title, state, evidence, hint: hint || null });
  const ipodOffered = hasEvent(run, 'ipod', 'route guidance component offered');
  const ipodOmitted = hasEvent(run, 'ipod', 'omitted');
  gs('a1', L('Radio bietet dem Telefon die Zielfuehrung an (iAP2)', 'Radio offers route guidance to the phone (iAP2)'), noStage ? UNKNOWN : ipodOffered ? PASS : ipodOmitted ? FAIL : UNKNOWN,
    ipodOffered ? L('mm-ipod hat die Komponente angeboten', 'mm-ipod offered the component') : ipodOmitted ? L(eventsOf(run, 'ipod', 'omitted')[0].text, eventsOf(run, 'ipod', 'omitted')[0].text) : L('kein Ereignis dazu', 'no event for it'),
    ipodOmitted ? L('Die Komponente wurde ausgelassen (Notfalldatei oder das Telefon hat eine Anmeldung abgelehnt).', 'The component was omitted (kill switch or the phone rejected an identification).') : L('Ohne dieses Ereignis hat das Telefon die Zielfuehrung nie angeboten bekommen.', 'Without this event the phone was never offered route guidance.'));
  const sent = eventsOf(run, 'rgisend', 'start request sent to the phone');
  const sendFail = eventsOf(run, 'rgisend', 'failed');
  gs('a2', L('Radio sendet die Startanfrage (0x5200)', 'Radio sends the start request (0x5200)'), noStage ? UNKNOWN : sent.length ? PASS : sendFail.length ? FAIL : UNKNOWN,
    sent.length ? L(`gesendet, Versuch ${sent[0].number}`, `sent, attempt ${sent[0].number}`) : sendFail.length ? L(sendFail[0].text + (sendFail[0].number ? ` ${sendFail[0].number}` : ''), sendFail[0].text + (sendFail[0].number ? ` ${sendFail[0].number}` : '')) : L('kein Ereignis', 'no event'),
    sendFail.length && !sent.length ? L('Die Verbindung zum Telefon (iap2_connect / Rohversand) klappt nicht.', 'The connection to the phone (iap2_connect / raw send) does not work.') : null);
  const logOpened = val(run, 'rgi', 'iap2_log_opened'), logFailed = val(run, 'rgi', 'iap2_log_open_failed');
  gs('a3', L('Meldungen des Telefons werden gelesen (iAP2-Protokoll)', 'Messages of the phone are read (iAP2 log)'), logOpened === undefined ? UNKNOWN : logOpened > 0 ? PASS : FAIL,
    logOpened === undefined ? L('keine Zaehler vom RGI-Teil', 'no counters of the RGI part') : L(`geoeffnet ${logOpened}x, Fehlversuche ${fmt(logFailed)}, gelesene Bytes ${fmt(val(run, 'rgi', 'iap2_log_bytes_read'))}`, `opened ${logOpened}x, failed attempts ${fmt(logFailed)}, bytes read ${fmt(val(run, 'rgi', 'iap2_log_bytes_read'))}`),
    L('Das iAP2-Protokoll des Radios (/dev/shmem/iap2.log) war nicht lesbar.', 'The radio iAP2 log (/dev/shmem/iap2.log) could not be read.'));
  const applied = val(run, 'rgi', 'route_messages_applied'), notApplied = val(run, 'rgi', 'route_messages_not_applied');
  gs('a4', L('Zielfuehrungsmeldung des Telefons angewendet', 'Route guidance message of the phone applied'), applied === undefined ? UNKNOWN : applied > 0 ? PASS : FAIL,
    applied === undefined ? L('keine Zaehler', 'no counters') : L(`angewendet ${applied}, abgelehnt ${fmt(notApplied)}, letzte Nachrichtennummer ${fmt(val(run, 'rgi', 'last_message_id'))}`, `applied ${applied}, rejected ${fmt(notApplied)}, last message id ${fmt(val(run, 'rgi', 'last_message_id'))}`),
    L('Das Telefon schickt keine Zielfuehrung: Karten-App mit aktiver Route? "CarPlay-Zielfuehrung im Kombi" am iPhone erlaubt?', 'The phone sends no route guidance: maps app with an active route? Is route guidance for the cluster allowed on the iPhone?'));
  const pubOk = val(run, 'hmi', 'publish_ok'), pubErr = val(run, 'hmi', 'publish_errors'), changes = val(run, 'hmi', 'state_changes');
  gs('a5', L('Kombi-Buendel veroeffentlicht die Zielfuehrung', 'Cluster bundle publishes the route guidance'), changes === undefined ? UNKNOWN : changes > 0 && pubOk > 0 && !pubErr ? PASS : FAIL,
    changes === undefined ? L('keine Zaehler vom HMI-Buendel', 'no counters of the HMI bundle') : L(`Zustaende gelesen ${changes}, veroeffentlicht ${fmt(pubOk)}, Fehler ${fmt(pubErr)}`, `states read ${changes}, published ${fmt(pubOk)}, errors ${fmt(pubErr)}`),
    pubErr ? L('Das HMI-Buendel konnte nicht veroeffentlichen (ASL).', 'The HMI bundle could not publish (ASL).') : L('Das HMI-Buendel hat keinen Zustand der Zielfuehrung gelesen.', 'The HMI bundle read no guidance state.'));

  // ---- map picture (video)
  const vid = [];
  const vs = (id, title, state, evidence, hint) => vid.push({ group: 'B', id, title, state, evidence, hint: hint || null });
  const air = (k) => val(run, 'airplay', k), gate = (k) => val(run, 'gate', k), hmi = (k) => val(run, 'hmi', k);
  const gateMissing = run.stage.gate === undefined && run.stage.airplay !== undefined && air('frames_published') > 0;
  const hooksOn = hasEvent(run, 'airplay', 'CarPlay hooks installed'), hooksOff = hasEvent(run, 'airplay', 'hooks stay off') || hasEvent(run, 'airplay', 'reason code') || hasEvent(run, 'airplay', 'attempt journal');
  // beta.16: why the check of the CarPlay program failed (counters hook_resolve_*, see airplay_target.c)
  const RESOLVE_REASON = { 1: 'first symbol not found', 2: 'another symbol missing', 3: 'symbol at another address', 4: 'first instruction words differ', 5: 'key function missing or elsewhere', 6: 'CoreFoundation symbol missing', 8: 'the attempt journal says off (hooks not installed)', 9: 'the attempt journal is not usable (hooks not installed)' };
  // beta.17: both hook layers (GOT slot = layer 1, code patch = layer 2), the schema offered, the controller (showUI) and PlatformControl
  const GOT_STEP = { 1: L('PLT-Stub Wort 0 weicht ab', 'PLT stub word 0 differs'), 2: L('PLT-Stub Wort 1 weicht ab', 'PLT stub word 1 differs'), 3: L('PLT-Stub Wort 2 weicht ab', 'PLT stub word 2 differs'), 4: L('Stub zeigt auf einen anderen GOT-Eintrag', 'stub decodes to another GOT slot'), 5: L('GOT-Eintrag hat unerwarteten Inhalt', 'GOT slot holds something unexpected'), 6: L('Schreibrecht fuer die GOT-Seite verweigert', 'write permission for the GOT page refused'), 7: L('der Wert blieb nicht stehen', 'the value did not stick') };
  const PATCH_STEP = { 1: L('Funktionsanfang weicht ab', 'function start differs'), 2: L('kein Plan fuer den Sprung', 'no plan for the trampoline'), 3: L('keine Seite fuer den Sprung (mmap)', 'no page for the trampoline (mmap)'), 4: L('Sprungseite nicht ausfuehrbar', 'trampoline page not executable'), 5: L('Schreibrecht auf die Codeseite verweigert, Kopie nicht moeglich', 'write permission on the code page refused, clone not possible'), 6: L('gepatcht, Seite nicht wieder ausfuehrbar', 'patched, page not executable again'), 8: L('abgelehnt (Literal-Pruefung)', 'refused (literal check)') };
  const HOOK_NAMES = ['info', 'setup', 'teardown', 'platform'];
  const layerText = () => {
    const gotMask = air('hook_got_mask'), patchMask = air('hook_patch_mask');
    if (gotMask === undefined) return null;
    const de = [], en = [];
    HOOK_NAMES.forEach((name, i) => {
      const g = (gotMask >> i) & 1, pm = (patchMask >> i) & 1;
      const gs = air(`hook_got_step_${name}`), ps = air(`hook_patch_step_${name}`);
      const gErr = air(`hook_got_errno_${name}`), pErr = air(`hook_patch_errno_${name}`);
      const gv = air(`hook_got_value_${name}`);
      let d = `${name}: `, e = `${name}: `;
      if (g) { d += `GOT ok (Art ${fmt(air(`hook_got_kind_${name}`))})`; e += `GOT ok (kind ${fmt(air(`hook_got_kind_${name}`))})`; }
      else if (gs) { d += `GOT abgelehnt, Schritt ${gs} (${GOT_STEP[gs] ? GOT_STEP[gs].de : '?'}), Wert ${fmt(gv)}, errno ${fmt(gErr)}`; e += `GOT refused, step ${gs} (${GOT_STEP[gs] ? GOT_STEP[gs].en : '?'}), value ${fmt(gv)}, errno ${fmt(gErr)}`; }
      else { d += 'GOT nicht versucht'; e += 'GOT not tried'; }
      if (i < 3) {
        if (pm) { d += `, Patch ok (Flags ${fmt(air(`hook_patch_flags_${name}`))})`; e += `, patch ok (flags ${fmt(air(`hook_patch_flags_${name}`))})`; }
        else if (!g && ps) { d += `, Patch abgelehnt, Schritt ${ps} (${PATCH_STEP[ps] ? PATCH_STEP[ps].de : '?'}), errno ${fmt(pErr)}, Sync-errno ${fmt(air(`hook_patch_syncerr_${name}`))}`; e += `, patch refused, step ${ps} (${PATCH_STEP[ps] ? PATCH_STEP[ps].en : '?'}), errno ${fmt(pErr)}, sync errno ${fmt(air(`hook_patch_syncerr_${name}`))}`; }
      }
      de.push(d); en.push(e);
    });
    return { de: de.join('; '), en: en.join('; ') };
  };
  const withLayers = (l) => { const x = layerText(); return x ? L(`${l.de} [${x.de}]`, `${l.en} [${x.en}]`) : l; };
  const SCHEMA_NAME = { 1: 'A', 2: 'B', 3: 'C' };
  const schemaText = () => L(`Schema angeboten: A=${fmt(air('info_schema_a'))}, B=${fmt(air('info_schema_b'))}, C=${fmt(air('info_schema_c'))}; Strom 111 verlangt nach: A=${fmt(air('alt_stream_schema_a'))}, B=${fmt(air('alt_stream_schema_b'))}, C=${fmt(air('alt_stream_schema_c'))}; behalten=${air('schema_sticky') ? SCHEMA_NAME[air('schema_sticky')] : 'nein'}, naechstes=${SCHEMA_NAME[[3, 2, 1][(air('schema_cursor') || 0) % 3]]}${air('schema_file') ? ', RAM-Datei=' + SCHEMA_NAME[air('schema_file')] : ''}`,
    `schema offered: A=${fmt(air('info_schema_a'))}, B=${fmt(air('info_schema_b'))}, C=${fmt(air('info_schema_c'))}; stream 111 asked for after: A=${fmt(air('alt_stream_schema_a'))}, B=${fmt(air('alt_stream_schema_b'))}, C=${fmt(air('alt_stream_schema_c'))}; kept=${air('schema_sticky') ? SCHEMA_NAME[air('schema_sticky')] : 'no'}, next=${SCHEMA_NAME[[3, 2, 1][(air('schema_cursor') || 0) % 3]]}${air('schema_file') ? ', RAM file=' + SCHEMA_NAME[air('schema_file')] : ''}`);
  const ctlText = () => L(`showUI: gesendet ${fmt(air('showui_sent'))}, abgelehnt ${fmt(air('showui_refused'))}, vom iPhone angenommen ${fmt(air('showui_completed_ok'))}, Fehler ${fmt(air('showui_completed_failed'))}, letzter Status ${fmt(air('showui_last_status'))}; forceKeyFrame: gesendet ${fmt(air('keyframe_sent'))}, angenommen ${fmt(air('keyframe_completed_ok'))}, letzter Status ${fmt(air('keyframe_last_status'))}; SendCommand bereit=${fmt(air('send_command_ready'))}, Steuerung gestartet=${fmt(air('control_started'))}/${fmt(air('control_start_failed'))}`,
    `showUI: sent ${fmt(air('showui_sent'))}, refused ${fmt(air('showui_refused'))}, accepted by the phone ${fmt(air('showui_completed_ok'))}, failed ${fmt(air('showui_completed_failed'))}, last status ${fmt(air('showui_last_status'))}; forceKeyFrame: sent ${fmt(air('keyframe_sent'))}, accepted ${fmt(air('keyframe_completed_ok'))}, last status ${fmt(air('keyframe_last_status'))}; SendCommand ready=${fmt(air('send_command_ready'))}, controller started=${fmt(air('control_started'))}/${fmt(air('control_start_failed'))}`);
  const pcText = () => {
    const names = eventsOf(run, 'airplay', 'PlatformControl command seen:').map((e) => `${e.text.replace('PlatformControl command seen: ', '').replace(', stock status', '')}=${e.number}`).join(', ');
    return L(`PlatformControl-Aufrufe=${fmt(air('platform_control_calls'))}, suggestUI=${fmt(air('platform_suggest_ui'))} (Werksstatus ${fmt(air('platform_suggest_ui_stock_status'))}, auf OK gesetzt ${fmt(air('platform_suggest_ui_made_ok'))})${names ? '; Befehle: ' + names : ''}`,
      `PlatformControl calls=${fmt(air('platform_control_calls'))}, suggestUI=${fmt(air('platform_suggest_ui'))} (stock status ${fmt(air('platform_suggest_ui_stock_status'))}, made OK ${fmt(air('platform_suggest_ui_made_ok'))})${names ? '; commands: ' + names : ''}`);
  };
  const resolveCode = air('hook_resolve_code');
  const resolveText = resolveCode ? `reason ${resolveCode} (${RESOLVE_REASON[resolveCode] || '?'}), index ${fmt(air('hook_resolve_index'))}, delta ${fmt(air('hook_resolve_delta'))}, words ${fmt(air('hook_resolve_word0'))} ${fmt(air('hook_resolve_word1'))}, tries ${fmt(air('hook_attempts'))}` : '';
  vs('b1', L('CarPlay-Teil geladen, Haken eingebaut', 'CarPlay part loaded, hooks installed'), hooksOn ? PASS : hooksOff ? FAIL : (air('hook_enabled') === undefined ? UNKNOWN : air('hook_enabled') ? PASS : FAIL),
    hooksOff ? withLayers(L(resolveText || (eventsOf(run, 'airplay', 'hooks stay off')[0] || eventsOf(run, 'airplay', 'reason code')[0] || eventsOf(run, 'airplay', 'attempt journal')[0]).text, resolveText || (eventsOf(run, 'airplay', 'hooks stay off')[0] || eventsOf(run, 'airplay', 'reason code')[0] || eventsOf(run, 'airplay', 'attempt journal')[0]).text)) : hooksOn ? withLayers(L('Haken fuer info, setup, teardown, platform control installiert', 'hooks for info, setup, teardown, platform control installed')) : L('kein Ereignis', 'no event'),
    hooksOff ? L('Das CarPlay-Programm dieses Radios passt nicht zum Ziel (oder CoreFoundation fehlt): die Haken bleiben aus. Das ist ein Fall fuer den Entwickler (Firmware-Abgleich).', 'This radio CarPlay program does not match the target (or CoreFoundation is missing): the hooks stay off. A case for the developer (firmware comparison).') : L('Der CarPlay-Teil lief nicht oder hat nichts geschrieben.', 'The CarPlay part did not run or wrote nothing.'));
  vs('b2', L('iPhone fragt /info (CarPlay verbunden)', 'iPhone asks /info (CarPlay connected)'), u(air('info_calls') === undefined ? undefined : air('info_calls') > 0), L(`info_calls=${fmt(air('info_calls'))}, Aufrufe ueber GOT=${fmt(air('hook_calls_via_got'))}, ueber Patch=${fmt(air('hook_calls_via_patch'))}, GOT-Eintraege von anderen veraendert=${fmt(air('hook_slots_changed'))}; ${pcText().de}`, `info_calls=${fmt(air('info_calls'))}, calls via GOT=${fmt(air('hook_calls_via_got'))}, via patch=${fmt(air('hook_calls_via_patch'))}, GOT slots changed by others=${fmt(air('hook_slots_changed'))}; ${pcText().en}`),
    L('Das iPhone hat CarPlay nicht bis /info gebracht (oder die Haken wurden nie aufgerufen: dann steht hook_calls_via_* auf 0 und das Radio nutzt den GOT-Eintrag nicht): Kabel, CarPlay-Freigabe, Codierung des Radios (CarPlay-Funktion)?', 'The iPhone did not get CarPlay as far as /info (or the hooks were never called: then hook_calls_via_* stay 0 and the radio does not use the GOT slot): cable, CarPlay permission, coding of the radio (CarPlay function)?'));
  vs('b3', L('Unser zweites Display wurde angeboten', 'Our second display was offered'), u(air('info_with_display') === undefined ? undefined : air('info_with_display') > 0), L(`info_with_display=${fmt(air('info_with_display'))}; ${schemaText().de}`, `info_with_display=${fmt(air('info_with_display'))}; ${schemaText().en}`), L('Die Antwort auf /info enthielt unser Display nicht (Haken-Fehler oder Schema C konnte nicht gebaut werden).', 'The answer to /info did not contain our display (hook problem, or schema C could not be built).'));
  vs('b4', L('SETUP verlangt den Zweitbild-Strom (alt. Bildschirm 111)', 'SETUP asks for the second-display stream (alt screen 111)'), u(air('setup_calls') === undefined ? undefined : air('setup_with_alt_stream') > 0), L(`setup_calls=${fmt(air('setup_calls'))}, mit Strom=${fmt(air('setup_with_alt_stream'))}; ${schemaText().de}`, `setup_calls=${fmt(air('setup_calls'))}, with stream=${fmt(air('setup_with_alt_stream'))}; ${schemaText().en}`),
    air('setup_calls') > 0 ? L('Das iPhone hat SETUP geschickt, aber keinen Zweitbild-Strom verlangt: das Display wurde nicht angenommen (Auflösung/Beschreibung in /info?).', 'The iPhone sent SETUP but did not ask for the second-display stream: our display was not accepted (resolution/description in /info?).') : L('Es kam kein SETUP: CarPlay kam nicht bis zum Aufbau der Sitzung.', 'No SETUP arrived: CarPlay did not get as far as the session setup.'));
  vs('b5', L('Sitzungsschluessel erfasst', 'Session key captured'), u(air('master_key_at_setup') === undefined ? undefined : air('master_key_at_setup') > 0), L(`master_key_at_setup=${fmt(air('master_key_at_setup'))}`, `master_key_at_setup=${fmt(air('master_key_at_setup'))}`), L('Ohne den Schluessel kann der Bildstrom nicht entschluesselt werden: AES_CBCFrame_Init wurde nicht abgefangen.', 'Without the key the picture stream cannot be decrypted: AES_CBCFrame_Init was not intercepted.'));
  const recvOk = air('receiver_started'), recvFail = air('receiver_failed'), code = air('receiver_fail_code');
  vs('b6', L('Empfaenger fuer den Bildstrom gestartet', 'Receiver for the picture stream started'), recvOk === undefined ? UNKNOWN : recvOk > 0 ? PASS : FAIL, L(`receiver_started=${fmt(recvOk)}, receiver_failed=${fmt(recvFail)}, Code=${fmt(code)}`, `receiver_started=${fmt(recvOk)}, receiver_failed=${fmt(recvFail)}, code=${fmt(code)}`),
    FAIL_CODES.airplay[code] ? L('Grund: ' + FAIL_CODES.airplay[code].de, 'Reason: ' + FAIL_CODES.airplay[code].en) : null);
  vs('b7', L('Das iPhone verbindet sich mit dem Bildstrom', 'The iPhone connects to the picture stream'), u(air('phone_connected_to_stream_port') === undefined ? undefined : air('phone_connected_to_stream_port') > 0), L(`phone_connected_to_stream_port=${fmt(air('phone_connected_to_stream_port'))}, Ende-Grund=${fmt(air('receiver_end_reason'))}; ${ctlText().de}`, `phone_connected_to_stream_port=${fmt(air('phone_connected_to_stream_port'))}, end reason=${fmt(air('receiver_end_reason'))}; ${ctlText().en}`),
    L('Das iPhone hat den Anschluss nicht benutzt (Zweitbild nicht aktiv, showUI nicht angenommen - siehe die showUI-Zahlen oben - oder ein Port-Problem).', 'The iPhone did not use the port (second display not active, showUI not accepted - see the showUI numbers above - or a port problem).'));
  vs('b8', L('Daten vom iPhone gelesen und entschluesselt', 'Data read from the iPhone and decrypted'), u(air('socket_reads') === undefined ? undefined : air('socket_reads') > 0 && air('bytes_fed') > 0), L(`socket_reads=${fmt(air('socket_reads'))}, bytes_fed=${fmt(air('bytes_fed'))}, feed_errors=${fmt(air('feed_errors'))}, Ende-Grund=${fmt(air('receiver_end_reason'))}${FAIL_CODES.end[air('receiver_end_reason')] ? ' (' + FAIL_CODES.end[air('receiver_end_reason')].de + ')' : ''}`, `socket_reads=${fmt(air('socket_reads'))}, bytes_fed=${fmt(air('bytes_fed'))}, feed_errors=${fmt(air('feed_errors'))}, end reason=${fmt(air('receiver_end_reason'))}${FAIL_CODES.end[air('receiver_end_reason')] ? ' (' + FAIL_CODES.end[air('receiver_end_reason')].en + ')' : ''}`), null);
  vs('b9', L('Bildschirm-Pakete erkannt', 'Screen packets recognised'), u(air('screen_packets') === undefined ? undefined : air('screen_packets') > 0), L(`screen_packets=${fmt(air('screen_packets'))}, other_errors=${fmt(air('other_errors'))}, keepalives=${fmt(air('keepalives'))}`, `screen_packets=${fmt(air('screen_packets'))}, other_errors=${fmt(air('other_errors'))}, keepalives=${fmt(air('keepalives'))}`),
    air('bytes_fed') > 0 && !air('screen_packets') ? L('Es kamen Bytes, aber keine erkannten Pakete: falscher Schluessel oder anderes Paketformat (feed_errors/other_errors).', 'Bytes arrived but no recognised packets: wrong key or another packet format (feed_errors/other_errors).') : null);
  vs('b10', L('Videokonfiguration (SPS/PPS) empfangen', 'Video configuration (SPS/PPS) received'), u(air('video_configs') === undefined ? undefined : air('video_configs') > 0), L(`video_configs=${fmt(air('video_configs'))}, config_errors=${fmt(air('video_config_errors'))}, Profil=${fmt(air('avc_profile'))}, Level=${fmt(air('avc_level'))}`, `video_configs=${fmt(air('video_configs'))}, config_errors=${fmt(air('video_config_errors'))}, profile=${fmt(air('avc_profile'))}, level=${fmt(air('avc_level'))}`), null);
  vs('b11', L('Videobilder erkannt', 'Video frames recognised'), u(air('video_frames_seen') === undefined ? undefined : air('video_frames_seen') > 0), L(`video_frames_seen=${fmt(air('video_frames_seen'))}, frame_errors=${fmt(air('frame_errors'))}`, `video_frames_seen=${fmt(air('video_frames_seen'))}, frame_errors=${fmt(air('frame_errors'))}`), null);
  vs('b12', L('Schluesselbild in den gemeinsamen Speicher gelegt', 'Key frame put into the shared slot'), u(air('key_frames_published') === undefined ? undefined : air('key_frames_published') > 0 && air('frames_published') > 0), L(`frames_published=${fmt(air('frames_published'))}, key_frames_published=${fmt(air('key_frames_published'))}, vor dem ersten Schluesselbild verworfen=${fmt(air('frames_dropped_before_key'))}, groesstes Bild=${fmt(air('largest_frame_bytes'))} Byte`, `frames_published=${fmt(air('frames_published'))}, key_frames_published=${fmt(air('key_frames_published'))}, dropped before the first key frame=${fmt(air('frames_dropped_before_key'))}, largest frame=${fmt(air('largest_frame_bytes'))} bytes`),
    air('frames_dropped_before_key') > 0 && !air('key_frames_published') ? L('Es kamen nur Zwischenbilder: das iPhone hat kein Schluesselbild geschickt (Neustart des Stroms noetig).', 'Only delta frames arrived: the iPhone sent no key frame (the stream needs a restart).') : null);
  vs('b13', L('Videoteil im NavigationServer liest die Bilder', 'Video part in the NavigationServer reads the frames'), gateMissing ? FAIL : u(gate('access_units') === undefined ? undefined : gate('access_units') > 0), gateMissing ? L('keine Zaehler vom Videoteil, obwohl Bilder bereitliegen: der Videoteil schreibt sie erst, wenn das Radio isoTX oeffnet (oder er ist aus/nicht geladen)', 'no counters of the video part although frames are ready: it only writes them once the radio opens isoTX (or it is off / not loaded)') : L(`slot_mapped=${fmt(gate('slot_mapped'))}, access_units=${fmt(gate('access_units'))}, davon Schluessel=${fmt(gate('access_units_key'))}`, `slot_mapped=${fmt(gate('slot_mapped'))}, access_units=${fmt(gate('access_units'))}, of which key=${fmt(gate('access_units_key'))}`),
    gate('worker_started') === 0 || gate('worker_started') === undefined ? L('Der Videoteil ist erst aktiv, wenn das Radio das Kartengeraet isoTX oeffnet (iso_opens=' + fmt(gate('iso_opens')) + '): die Werks-Navigation muss ihre Karte fuers Kombi anzeigen.', 'The video part only starts when the radio opens the map device isoTX (iso_opens=' + fmt(gate('iso_opens')) + '): the factory navigation must show its map for the cluster.') : L('Der Videoteil laeuft, hat aber keine Bilder aus dem gemeinsamen Speicher gelesen.', 'The video part runs but read no frames from the shared slot.'));
  vs('b14', L('isoTX ist offen und bekannt', 'isoTX is open and known'), u(gate('iso_opens') === undefined ? undefined : gate('iso_opens') > 0 && gate('iso_fd_known') > 0), L(`iso_opens=${fmt(gate('iso_opens'))}, iso_fd_known=${fmt(gate('iso_fd_known'))}, access_units_without_isotx=${fmt(gate('access_units_without_isotx'))}`, `iso_opens=${fmt(gate('iso_opens'))}, iso_fd_known=${fmt(gate('iso_fd_known'))}, access_units_without_isotx=${fmt(gate('access_units_without_isotx'))}`),
    L('Die Werks-Navigation hat isoTX nie geoeffnet: ohne ihre Kartenanzeige im Kombi (Navigation aktiv, Kombi auf Karte) kann unser Strom nicht dorthin. Das ist DIE Frage fuer diesen Test.', 'The factory navigation never opened isoTX: without its own map for the cluster (navigation active, cluster on the map view) our stream has no device to go to. That is THE question of this test.'));
  vs('b15', L('Sitzung gestartet (erstes Schluesselbild nach isoTX uebernommen)', 'Session started (first key frame taken to isoTX)'), u(gate('sessions') === undefined ? undefined : gate('sessions') > 0), L(`sessions=${fmt(gate('sessions'))}, Profil ${gate('profile_u') ? 'U (frueher)' : 'W (werksnah)'}, Takt=${gate('clock_ok') ? 'ja' : 'NEIN (Profil U)'}, Einstellungsdatei=${confState(gate('conf_state'), gate('conf_error_line'))}`, `sessions=${fmt(gate('sessions'))}, profile ${gate('profile_u') ? 'U (earlier)' : 'W (factory-like)'}, clock=${gate('clock_ok') ? 'yes' : 'NO (profile U)'}, settings file=${confState(gate('conf_state'), gate('conf_error_line'), true)}`),
    gate('access_units_waiting_for_key') > 0 ? L('Es kam kein Schluesselbild nach dem Anfang: Bilder wurden bis zu einem Schluesselbild verworfen.', 'No key frame after the start: frames were dropped until a key frame.') : null);
  vs('b16', L('Bloecke nach isoTX geschrieben', 'Blocks written to isoTX'), u(gate('blocks_written_total') === undefined ? undefined : (gate('blocks_written_total') + gate('u_blocks_written')) > 0 && !gate('write_failures')), L(`blocks_written_total=${fmt(gate('blocks_written_total'))}, u_blocks_written=${fmt(gate('u_blocks_written'))}, write_failures=${fmt(gate('write_failures'))}, erster Block bei t=${fmt(gate('first_block_ms'))} ms`, `blocks_written_total=${fmt(gate('blocks_written_total'))}, u_blocks_written=${fmt(gate('u_blocks_written'))}, write_failures=${fmt(gate('write_failures'))}, first block at t=${fmt(gate('first_block_ms'))} ms`),
    gate('write_failures') > 0 ? L('Schreiben nach isoTX schlaegt fehl: das Geraet nimmt unsere Bloecke nicht an (Blockgroesse? Zugriff?).', 'Writing to isoTX fails: the device does not take our blocks (block size? access?).') : null);
  vs('b17', L('Karten-Hoheit uebernommen (Werkskarte schweigt)', 'Map ownership taken (factory map is silenced)'), u(gate('map_ownership_on') === undefined ? undefined : gate('map_ownership_on') > 0), L(`map_ownership_on=${fmt(gate('map_ownership_on'))}, off=${fmt(gate('map_ownership_off'))}, jetzt=${fmt(gate('map_ownership_now'))}`, `map_ownership_on=${fmt(gate('map_ownership_on'))}, off=${fmt(gate('map_ownership_off'))}, now=${fmt(gate('map_ownership_now'))}`), null);
  vs('b18', L('HMI blendet die Werkskarte aus', 'HMI hides the factory map'), u(hmi('map_hide_sent') === undefined ? undefined : hmi('map_hide_sent') > 0), L(`map_hide_sent=${fmt(hmi('map_hide_sent'))}, map_show_sent=${fmt(hmi('map_show_sent'))}, map_dispatch_errors=${fmt(hmi('map_dispatch_errors'))}, video_header_ok=${fmt(hmi('video_header_ok'))}, video_sequence_changes=${fmt(hmi('video_sequence_changes'))}`, `map_hide_sent=${fmt(hmi('map_hide_sent'))}, map_show_sent=${fmt(hmi('map_show_sent'))}, map_dispatch_errors=${fmt(hmi('map_dispatch_errors'))}, video_header_ok=${fmt(hmi('video_header_ok'))}, video_sequence_changes=${fmt(hmi('video_sequence_changes'))}`), null);
  // stability of the stream: stops, overflows, resets
  const stops = Object.keys(STOP_NAMES).filter((k) => gate(k) > 0).map((k) => `${k}=${gate(k)}`);
  const unstable = gate('queue_overflows') > 0 || gate('write_failures') > 0 || gate('stop_write_failed') > 0 || gate('stop_packetizer') > 0;
  vs('b19', L('Der Strom bleibt stabil (keine Abbrueche, kein Ueberlauf)', 'The stream stays stable (no stops, no overflow)'), gate('sessions') === undefined ? UNKNOWN : !(gate('sessions') > 0) ? UNKNOWN : unstable ? FAIL : PASS,
    L(`Gruende fuer Stopps: ${stops.join(', ') || 'keine'}, queue_overflows=${fmt(gate('queue_overflows'))}, clock_resyncs=${fmt(gate('clock_resyncs'))}, queue_max=${fmt(gate('queue_max'))}, groesste Bildeinheit=${fmt(gate('largest_au_packets'))} Pakete`, `reasons for stops: ${stops.join(', ') || 'none'}, queue_overflows=${fmt(gate('queue_overflows'))}, clock_resyncs=${fmt(gate('clock_resyncs'))}, queue_max=${fmt(gate('queue_max'))}, largest access unit=${fmt(gate('largest_au_packets'))} packets`),
    gate('queue_overflows') > 0 ? L('Die Warteschlange lief ueber: Bildeinheiten sind groesser als der Strom abfuehrt (Bitrate des iPhones vs. Blocktakt).', 'The queue overflowed: access units are bigger than the stream drains (phone bitrate vs. block rate).') : null);
  const resetSoon = followers && run.seconds !== undefined && gate('first_block_ms') ? true : false;
  vs('b20', L('Das Radio blieb mit unserem Strom stabil (kein Neustart)', 'The radio stayed up with our stream (no restart)'), !(gate('sessions') > 0) ? UNKNOWN : followers ? FAIL : run.seconds !== undefined ? PASS : UNKNOWN,
    followers ? L(`Nach diesem Lauf folgte ein neuer Lauf (Neustart des Radios) nach etwa ${Math.round((run.seconds ?? 0) / 60)} min; erster Block bei t=${fmt(gate('first_block_ms'))} ms`, `a new run followed (the radio restarted) after about ${Math.round((run.seconds ?? 0) / 60)} min; first block at t=${fmt(gate('first_block_ms'))} ms`) : L('kein Folgelauf in den gelesenen Ordnern', 'no following run in the folders read'),
    followers && gate('sessions') > 0 ? L('Das Radio hat sich neu gestartet, nachdem unser Strom lief: das ist der Verdacht aus beta.6 bis beta.14. Der Mitschnitt des Werksstroms (Test D) und der Vergleich mit unserem Strom (diese Datei) sind jetzt die Spur.', 'The radio restarted after our stream ran: the suspicion since beta.6. The capture of the factory stream (test D) and the comparison with our stream (this file) are the trail now.') : null);
  vs('b21', L('Das Kombi zeigt die Karte', 'The cluster shows the map'), UNKNOWN, L('Das sieht nur ein Mensch: bitte im Bericht beschreiben (Karte? schwarz? unveraendert?).', 'Only a person can see that: please describe it in the report (map? black? unchanged?).'));
  void resetSoon;
  return { general: steps, guidance: guide, video: vid };
}

// ---------------------------------------------------------------- picture quality (beta.17)

/** What the factory sends to the cluster, from the capture of the tester's radio (beta.15, 2026-12-07): Baseline 3.1, 800x480, one reference frame, no VUI
 *  (no frame rate in the SPS), CAVLC. A capture in the run folder replaces these numbers with the ones it really holds. */
const FACTORY_STREAM = { ok: true, profile_idc: 66, profile: 'Baseline', level_idc: 31, level: '3.1', width: 800, height: 480, refs: 1, entropy: 'CAVLC', b_frames: false, fps: null, from: 'default' };
const QUEUE_PACKETS = 1536;     // the queue of the packetizer (dcc_tsf), in TS packets
const TS_PAYLOAD = 184;         // video bytes in one TS packet
const PES_HEADER = 19;          // bytes of a PES header with PTS and DTS, per access unit

/** the SPS and PPS of the factory stream out of the capture: "what=SPS/PPS" lines, or (capture of beta.15) the first RAW chunk that holds the start codes */
function factoryParamSets(text, blobs) {
  const out = {};
  if (blobs.SPS) out.sps_hex = blobs.SPS.hex;
  if (blobs.PPS) out.pps_hex = blobs.PPS.hex;
  if (out.sps_hex && out.pps_hex) return out;
  for (const line of text.split(/\r?\n/)) {
    const m = /^B t=\d+ what=RAW .*?hex=([0-9a-f]+)\s*$/.exec(line);
    if (!m || m[1].length % 2) continue;
    const buf = Buffer.from(m[1], 'hex');
    const starts = [];
    for (let i = 0; i + 3 <= buf.length; i++) if (buf[i] === 0 && buf[i + 1] === 0 && buf[i + 2] === 1) { starts.push(i + 3); i += 2; }
    // a unit counts only when a start code follows it inside the same chunk: then it is complete
    for (let k = 0; k + 1 < starts.length; k++) {
      let end = starts[k + 1] - 3;
      while (end > starts[k] && buf[end - 1] === 0) end--;
      const nal = buf.subarray(starts[k], end);
      if (nal.length < 3 || (nal[0] & 0x80) || !(nal[0] & 0x60)) continue;      // forbidden bit set, or nal_ref_idc 0: not a parameter set (a PES stream id 0xe7 looks like type 7)
      const type = nal[0] & 0x1f;
      if (type === 7 && !out.sps_hex) out.sps_hex = nal.toString('hex');
      else if (type === 8 && !out.pps_hex) out.pps_hex = nal.toString('hex');
    }
    if (out.sps_hex && out.pps_hex) break;
  }
  return out;
}

/** one description of a stream as the probe returns it, in German and English */
function describeStream(d) {
  const size = d.width ? `${d.width}x${d.height}` : '?';
  const refs = d.refs !== undefined ? d.refs : '?';
  const b = d.b_frames === true ? L(`B-Bilder moeglich (Umordnung ${fmt(d.reorder)})`, `B-frames possible (reorder ${fmt(d.reorder)})`) : d.b_frames === false ? L('keine B-Bilder', 'no B-frames') : L('B-Bilder unbekannt', 'B-frames unknown');
  const f = d.fps ? L(`kuendigt ${+d.fps.toFixed(2)} Bilder/s an`, `announces ${+d.fps.toFixed(2)} frames/s`) : L('keine Bildrate angegeben', 'no frame rate given');
  const cut = d.truncated ? L(' (Konfiguration abgeschnitten)', ' (configuration cut off)') : L('', '');
  return L(`${d.profile} ${d.level}, ${size}, ${refs} Referenzbild(er), ${d.entropy || 'CAVLC/CABAC unbekannt'}, ${b.de}, ${f.de}${cut.de}`, `${d.profile} ${d.level}, ${size}, ${refs} reference frame(s), ${d.entropy || 'CAVLC/CABAC unknown'}, ${b.en}, ${f.en}${cut.en}`);
}

/** how a stream differs from the factory stream (as far as the stream says it) */
function streamDiffs(d, f) {
  const out = [];
  const fam = (idc) => (idc === 66 ? 'baseline' : String(idc));
  if (fam(d.profile_idc) !== fam(f.profile_idc)) out.push(L(`Profil ${d.profile} statt ${f.profile}`, `profile ${d.profile} instead of ${f.profile}`));
  if (d.level_idc > f.level_idc) out.push(L(`Level ${d.level} statt ${f.level}`, `level ${d.level} instead of ${f.level}`));
  if (d.width && (d.width !== f.width || d.height !== f.height)) out.push(L(`Groesse ${d.width}x${d.height} statt ${f.width}x${f.height}`, `size ${d.width}x${d.height} instead of ${f.width}x${f.height}`));
  if (d.entropy === 'CABAC') out.push(L('CABAC statt CAVLC', 'CABAC instead of CAVLC'));
  if (d.b_frames === true) out.push(L('B-Bilder', 'B-frames'));
  else if (d.b_frames === null) out.push(L('B-Bilder nicht ausgeschlossen', 'B-frames not excluded'));
  if (d.bit_depth && d.bit_depth !== 8) out.push(L(`${d.bit_depth} Bit Farbtiefe`, `${d.bit_depth} bit depth`));
  if (d.chroma_format_idc !== undefined && d.chroma_format_idc !== 1) out.push(L(`Farbformat ${d.chroma_format_idc === 0 ? 'Schwarzweiss' : d.chroma_format_idc === 2 ? '4:2:2' : '4:4:4'}`, `colour format ${d.chroma_format_idc === 0 ? 'monochrome' : d.chroma_format_idc === 2 ? '4:2:2' : '4:4:4'}`));
  return out;
}

/** the factory stream: the capture of this run if it holds the parameter sets, else the numbers of the capture of 2026-12-07 */
function factoryStream(profile) {
  const ev = profile && profile.evidence;
  if (ev && ev.sps_hex && ev.pps_hex) {
    const avc = probe.buildAvcC(ev.sps_hex, ev.pps_hex);
    const d = avc ? probe.describeAvcC(avc) : null;
    if (d && d.ok && d.width) return { ...d, from: 'capture' };
  }
  return FACTORY_STREAM;
}

const r1 = (x) => Math.round(x * 10) / 10;

/**
 * The questions behind "does the picture stay clean on a long drive": what the iPhone sends (profile, size, frame rate), whether it fits the channel,
 * whether anything was lost and made good again, whether the queue overflowed. Every step is independent (no chain) and says UNKNOWN when the run holds
 * no counters for it (runs before beta.17, or no picture stream). FAIL only for something the counters PROVE (overflow, lost picture without a new key
 * frame, dropped oversize frame); "the cluster shows a clean picture" stays a question for a person (step b21).
 */
function evaluateQuality(run, profile) {
  if (profile === undefined) profile = deriveProfile(run.factoryText);
  const q = [];
  const add = (id, title, state, evidence, hint) => q.push({ group: 'Q', id, title, state, evidence: evidence || L('', ''), hint: hint || null });
  const has = (part, key) => !!(run.stage[part] && key in run.stage[part].values);
  const air = (k) => val(run, 'airplay', k), gate = (k) => val(run, 'gate', k);
  const facts = {};
  const streamRan = air('frames_published') > 0 || gate('access_units') > 0;
  const beta17Gate = has('gate', 'windows_1s'), beta17Air = has('airplay', 'slices_p');
  const missing = (ok) => (!run.hasStage ? L('keine Zaehler im Lauf-Ordner', 'no counters in the run folder') : !streamRan ? L('es kam kein Bildstrom an (siehe die Kette oben)', 'no picture stream arrived (see the chain above)') : !ok ? L('dieser Lauf stammt von einer Version ohne diese Zaehler (ab beta.17)', 'this run comes from a version without these counters (beta.17 and newer)') : null);
  const eventNumber = (sub) => { const e = eventsOf(run, 'gate', sub)[0]; return e ? e.number : undefined; };
  const blockPackets = eventNumber('map stream: packets per block'), blockMs = eventNumber('map stream: block interval ms'), leadMs = eventNumber('map stream: lead ms');
  facts.block_packets = blockPackets ?? null; facts.block_ms = blockMs ?? null; facts.lead_ms = leadMs ?? null;
  const windows = gate('windows_1s') || 0;

  // q1: what the iPhone sends
  const factory = factoryStream(profile);
  const described = eventsOf(run, 'airplay', 'video config (avcC').filter((e) => e.hex).map((e) => ({ t: e.t, d: probe.describeAvcC(e.hex) })).filter((x) => x.d.ok);
  facts.configs = described.length;
  const T1 = L('Der Strom des iPhones: Profil, Groesse, Bildrate (gegen den Werksstrom)', 'The stream of the iPhone: profile, size, frame rate (against the factory stream)');
  if (!run.hasStage || !streamRan) add('q1', T1, UNKNOWN, missing(true));
  else if (!described.length) {
    const prof = air('avc_profile'), lvl = air('avc_level');
    add('q1', T1, UNKNOWN, prof ? L(`nur die Zaehler: Profil ${prof}, Level ${lvl} (die Konfiguration steht nicht im Ereignisprotokoll: Version vor beta.17)`, `counters only: profile ${prof}, level ${lvl} (the configuration is not in the event log: version before beta.17)`) : L('keine Videokonfiguration im Lauf', 'no video configuration in the run'));
  } else {
    const first = described[0].d, last = described[described.length - 1].d;
    const diffs = streamDiffs(first, factory);
    facts.stream = { profile: first.profile, level: first.level, width: first.width ?? null, height: first.height ?? null, refs: first.refs ?? null, entropy: first.entropy ?? null, b_frames: first.b_frames, fps_announced: first.fps ?? null };
    facts.factory = { profile: factory.profile, level: factory.level, width: factory.width, height: factory.height, from: factory.from };
    facts.differences = diffs.map((x) => x.en);
    const sd = describeStream(first), fd = describeStream(factory);
    const changed = described.length > 1 ? L(`; die Konfiguration wechselte ${described.length - 1}x, zuletzt: ${describeStream(last).de}`, `; the configuration changed ${described.length - 1}x, last: ${describeStream(last).en}`) : L('', '');
    add('q1', T1, diffs.length ? UNKNOWN : PASS,
      L(`iPhone: ${sd.de}${changed.de}. Werk: ${fd.de}. Unterschiede: ${diffs.length ? diffs.map((x) => x.de).join(', ') : 'keine'}`, `iPhone: ${sd.en}${changed.en}. Factory: ${fd.en}. Differences: ${diffs.length ? diffs.map((x) => x.en).join(', ') : 'none'}`),
      diffs.length ? L('Der Strom weicht vom Werksstrom ab. Ob das Kombi ihn fehlerfrei zeigt, entscheidet nur die Probefahrt (Bild ohne Bloecke, Streifen, Einfrieren?). Zeigt es Fehler: Plan B = Umcodieren auf Baseline 3.1 (docs/BILDQUALITAET.md).', 'The stream differs from the factory stream. Whether the cluster shows it cleanly only a test drive tells (no blocks, stripes, freezes?). If it shows errors: plan B = transcode to Baseline 3.1 (docs/BILDQUALITAET.md).') : null);
  }

  // q2: frame rate measured at the input of the radio
  const T2 = L('Bildrate (am Eingang des Radios gemessen)', 'Frame rate (measured at the input of the radio)');
  if (!run.hasStage || !streamRan || !beta17Gate) add('q2', T2, UNKNOWN, missing(beta17Gate));
  else if (!(windows > 0)) add('q2', T2, UNKNOWN, L('noch kein volles 1-s-Fenster gemessen (Strom zu kurz, oder keine Uhr im Radio)', 'no complete 1 s window measured yet (stream too short, or no clock in the radio)'));
  else {
    const avg = gate('window_au_sum') / windows, mn = gate('window_au_min'), mx = gate('window_au_max');
    const ann = described.length && described[0].d.fps ? described[0].d.fps : null;
    facts.seconds_measured = windows; facts.fps_avg = r1(avg); facts.fps_min = mn; facts.fps_max = mx; facts.fps_announced = ann;
    add('q2', T2, avg >= 20 ? PASS : UNKNOWN,
      L(`im Mittel ${r1(avg).toFixed(1)} Bilder/s ueber ${windows} s (kleinste Sekunde ${mn}, groesste ${mx}); das Telefon kuendigt ${ann ? r1(ann) + ' Bilder/s' : 'nichts'} an; Luecken ueber 1 s: ${fmt(gate('au_gaps_over_1000ms'))}`,
        `on average ${r1(avg).toFixed(1)} frames/s over ${windows} s (smallest second ${mn}, largest ${mx}); the phone announces ${ann ? r1(ann) + ' frames/s' : 'nothing'}; gaps over 1 s: ${fmt(gate('au_gaps_over_1000ms'))}`),
      avg >= 20 ? null : L('Wenige Bilder: bei stehender Karte schickt das iPhone kaum welche (kein Fehler). Bei fahrender Karte waere es einer: dann zaehlt die Bildrate, die das iPhone waehlt (docs/BILDQUALITAET.md, Abschnitt Bildrate).', 'Few frames: with a still map the iPhone sends hardly any (not an error). With a moving map it would be one: then the frame rate the iPhone chooses matters (docs/BILDQUALITAET.md, section frame rate).'));
  }

  // q3: data rate against the capacity of the channel
  const T3 = L('Datenmenge gegen die Kapazitaet des Stroms zum Kombi', 'Data rate against the capacity of the stream to the cluster');
  if (!run.hasStage || !streamRan || !beta17Gate) add('q3', T3, UNKNOWN, missing(beta17Gate));
  else if (!(windows > 0)) add('q3', T3, UNKNOWN, L('noch kein volles 1-s-Fenster gemessen', 'no complete 1 s window measured yet'));
  else {
    const kbs = gate('window_kb_sum') / windows, peak = gate('window_kb_max'), rate = gate('window_au_sum') / windows;
    const need = kbs * 1024 + rate * PES_HEADER;
    facts.kb_per_s = r1(kbs); facts.kb_peak_window = peak; facts.mbit_per_s = r1(kbs * 1024 * 8 / 1e6);
    const mbit = (kbs * 1024 * 8 / 1e6).toFixed(2);
    const rateText = L(`${r1(kbs).toFixed(1)} KB/s im Mittel (${mbit} Mbit/s), staerkste Sekunde ${peak} KB`, `${r1(kbs).toFixed(1)} KB/s on average (${mbit} Mbit/s), strongest second ${peak} KB`);
    if (!(blockPackets > 1) || !(blockMs > 0)) add('q3', T3, UNKNOWN, L(`${rateText.de}; die Zahlen des Stroms (Pakete je Block, Blocktakt) stehen nicht im Ereignisprotokoll: Kapazitaet nicht berechenbar`, `${rateText.en}; the numbers of the stream (packets per block, block interval) are not in the event log: capacity cannot be computed`));
    else {
      const cap = (blockPackets - 1) * TS_PAYLOAD * 1000 / blockMs;       // video bytes per second: one packet per block carries only the PCR
      const util = need / cap, utilPeak = (peak * 1024 + gate('window_au_max') * PES_HEADER) / cap;
      facts.capacity_kb_per_s = r1(cap / 1024); facts.utilisation = r1(util * 100); facts.utilisation_peak_second = r1(utilPeak * 100);
      const capText = L(`Kanal: ${blockPackets} Pakete je ${blockMs} ms = ${r1(cap / 1024).toFixed(1)} KB/s Nutzdaten${leadMs !== undefined ? `, Vorlauf ${leadMs} ms` : ''}; Auslastung im Mittel ${Math.round(util * 100)} %, staerkste Sekunde ${Math.round(utilPeak * 100)} %`, `channel: ${blockPackets} packets per ${blockMs} ms = ${r1(cap / 1024).toFixed(1)} KB/s of video data${leadMs !== undefined ? `, lead ${leadMs} ms` : ''}; load on average ${Math.round(util * 100)} %, strongest second ${Math.round(utilPeak * 100)} %`);
      const state = util > 1 ? FAIL : util > 0.8 ? UNKNOWN : PASS;
      add('q3', T3, state, L(`${rateText.de}. ${capText.de} (PAT/PMT nicht abgezogen, etwa 3 % Unsicherheit)`, `${rateText.en}. ${capText.en} (PAT/PMT not subtracted, about 3 % uncertainty)`),
        state === PASS ? null : L('Der Strom des iPhones ist im Mittel (fast) so gross wie der Kanal: Bilder muessen warten, die Warteschlange laeuft ueber. Mit der Zusatz-Einstellung (34 Pakete je 13 ms, mehr Kapazitaet) neu pruefen; reicht das nicht, bleibt Plan B (niedrigere Bitrate durch Umcodieren).', 'The stream of the iPhone is (nearly) as big as the channel on average: pictures must wait, the queue overflows. Check again with the alternative settings (34 packets per 13 ms, more capacity); if that is not enough, plan B (lower bit rate by transcoding) remains.'));
    }
  }

  // q4: distance between key frames
  const T4 = L('Abstand der Schluesselbilder (so lange kann ein Fehler im Bild stehen bleiben)', 'Distance between key frames (how long an error in the picture can stay)');
  if (!run.hasStage || !streamRan || !beta17Gate) add('q4', T4, UNKNOWN, missing(beta17Gate));
  else if (!(gate('idr_count_gaps') > 0)) add('q4', T4, UNKNOWN, L(`Schluesselbilder insgesamt: ${fmt(air('key_frames_published'))}; noch kein Abstand zwischen zwei Schluesselbildern gemessen (nur eines im Lauf)`, `key frames in total: ${fmt(air('key_frames_published'))}; no distance between two key frames measured yet (only one in the run)`),
    L('Das iPhone schickt ein Schluesselbild nur zu Beginn oder auf Anforderung: ein Fehler im Bild bleibt dann bis zur naechsten Anforderung. Die Anforderung nach Verlust (Schritt unten) ist dann der einzige Schutz.', 'The iPhone sends a key frame only at the start or on request: an error in the picture then stays until the next request. The request after a loss (step below) is then the only protection.'));
  else {
    const mn = gate('idr_gap_min_ms'), mx = gate('idr_gap_max_ms'), last = gate('idr_gap_last_ms');
    facts.idr_gap_min_ms = mn; facts.idr_gap_max_ms = mx; facts.idr_gap_last_ms = last;
    add('q4', T4, mx <= 10000 ? PASS : UNKNOWN,
      L(`kleinster Abstand ${mn} ms, groesster ${mx} ms, letzter ${last} ms (${gate('idr_count_gaps')} Abstaende); Schluesselbilder insgesamt ${fmt(air('key_frames_published'))}`, `smallest distance ${mn} ms, largest ${mx} ms, last ${last} ms (${gate('idr_count_gaps')} distances); key frames in total ${fmt(air('key_frames_published'))}`),
      mx <= 10000 ? null : L('Der groesste Abstand ist ueber 10 s: ein beschaedigtes Bild kann so lange stehen bleiben, wenn nichts ein neues Schluesselbild anfordert. Nach unseren Verlusten fordern wir es an; Fehler, die erst im Kombi entstehen, kann das Radio nicht sehen.', 'The largest distance is over 10 s: a damaged picture can stay that long when nothing asks for a new key frame. After our own losses we ask for one; errors that only arise inside the cluster cannot be seen by the radio.'));
  }

  // q5: gaps between pictures
  const T5 = L('Gleichmaessigkeit: Luecken zwischen den Bildern', 'Evenness: gaps between the pictures');
  if (!run.hasStage || !streamRan || !beta17Gate) add('q5', T5, UNKNOWN, missing(beta17Gate));
  else {
    const g100 = gate('au_gaps_over_100ms'), g250 = gate('au_gaps_over_250ms'), g1000 = gate('au_gaps_over_1000ms'), gmax = gate('au_gap_max_ms');
    facts.au_gap_max_ms = gmax; facts.au_gaps_over_100ms = g100; facts.au_gaps_over_250ms = g250; facts.au_gaps_over_1000ms = g1000; facts.windows_without_frames = windows > 0 && gate('window_au_min') === 0 ? 1 : 0;
    const stale = gate('stop_no_frames_2s');
    add('q5', T5, g250 === 0 && !stale ? PASS : UNKNOWN,
      L(`groesste Luecke ${gmax} ms; Luecken ueber 100 ms: ${g100}, ueber 250 ms: ${g250}, ueber 1 s: ${g1000}; Sekunden ganz ohne Bild: ${windows > 0 && gate('window_au_min') === 0 ? 'ja' : 'nein'}; Strom wegen "2 s kein Bild" beendet: ${stale}x`, `largest gap ${gmax} ms; gaps over 100 ms: ${g100}, over 250 ms: ${g250}, over 1 s: ${g1000}; seconds with no picture at all: ${windows > 0 && gate('window_au_min') === 0 ? 'yes' : 'no'}; stream ended by "no frame for 2 s": ${stale}x`),
      g250 === 0 && !stale ? null : L('Luecken kommen vor, wenn die Karte steht (das iPhone sendet dann nichts), oder wenn Bilder verloren gingen. Nach 2 s ohne Bild gibt das Radio die Karte an die Werksanzeige zurueck. Ob das bei stehender Karte stoert: offene Frage (docs/BILDQUALITAET.md, Abschnitt stehende Karte).', 'Gaps occur when the map stands still (the iPhone then sends nothing), or when pictures were lost. After 2 s without a picture the radio hands the map back to the factory display. Whether that disturbs with a still map is an open question (docs/BILDQUALITAET.md, section still map).'));
  }

  // q6: loss between the CarPlay part and the video part, and the way back
  const T6 = L('Verluste bemerkt und behoben (neues Schluesselbild angefordert)', 'Losses noticed and made good (new key frame requested)');
  if (!run.hasStage || !streamRan || !beta17Gate) add('q6', T6, UNKNOWN, missing(beta17Gate));
  else {
    const raised = gate('key_requests_raised'), lossEv = gate('slot_loss_events'), lossPub = gate('slot_publishes_lost'), noChan = gate('key_request_no_channel');
    const episodes = air('recover_episodes'), resolved = air('recover_resolved_by_key_frame'), given = air('recover_given_up'), sentCmd = air('recover_requests_sent'), ok = air('recover_completed_ok'), failed = air('recover_completed_failed');
    const noKey = gate('stop_no_key_frame'), waitMax = gate('key_wait_max_ms');
    facts.loss_events = lossEv; facts.publishes_lost = lossPub; facts.key_requests = raised; facts.recover_episodes = episodes; facts.recover_resolved = resolved; facts.recover_given_up = given; facts.key_wait_max_ms = waitMax;
    const numbers = L(`Verluste im gemeinsamen Speicher ${lossEv} (verlorene Bilder ${lossPub}); Anforderungen eines Schluesselbilds ${raised} (Gruende als Bitmaske ${fmt(gate('key_request_reasons'))}); Befehle ans iPhone gesendet ${sentCmd}, angenommen ${ok}, fehlgeschlagen ${failed}; Episoden ${episodes}, davon durch ein neues Schluesselbild beendet ${resolved}, aufgegeben ${given}; laengste Wartezeit auf das Schluesselbild ${waitMax} ms; Strom wegen fehlendem Schluesselbild beendet ${noKey}x`,
      `losses in the shared slot ${lossEv} (pictures lost ${lossPub}); key frame requests ${raised} (reasons as bit mask ${fmt(gate('key_request_reasons'))}); commands sent to the iPhone ${sentCmd}, accepted ${ok}, failed ${failed}; episodes ${episodes}, ended by a new key frame ${resolved}, given up ${given}; longest wait for the key frame ${waitMax} ms; stream ended for lack of a key frame ${noKey}x`);
    let state = PASS, hint = null;
    if (noChan > 0 || (raised > 0 && has('gate', 'slot_has_way_back') && gate('slot_has_way_back') === 0)) { state = FAIL; hint = L('Das Radio wollte ein neues Schluesselbild anfordern, hatte aber keinen Rueckweg zum CarPlay-Teil (gemeinsamer Speicher ohne Rueckkanal): der Schutz greift nicht.', 'The radio wanted to request a new key frame but had no way back to the CarPlay part (shared slot without return channel): the protection does not work.'); }
    else if (given > 0 || noKey > 0) { state = FAIL; hint = L('Nach einem Verlust kam trotz Anforderung kein neues Schluesselbild: das iPhone (oder ein Funk-Adapter dazwischen) ignoriert den Befehl forceKeyFrame. Dann bleibt nur ein regelmaessiges Schluesselbild von der Quelle oder Plan B (Umcodieren im Radio).', 'After a loss no new key frame came although one was requested: the iPhone (or a wireless adapter in between) ignores the forceKeyFrame command. Then only a regular key frame from the source or plan B (transcoding in the radio) remains.'); }
    else if (episodes > resolved) { state = UNKNOWN; hint = L('Eine Episode war am Laufende noch offen (Schluesselbild stand noch aus): wenn der Lauf dort endete, ist das normal; sonst im Ereignisprotokoll nachsehen.', 'An episode was still open at the end of the run (key frame still pending): normal if the run ended there; otherwise look into the event log.'); }
    add('q6', T6, state, numbers, hint);
  }

  // q7: queue
  const T7 = L('Warteschlange: kein Ueberlauf, kein abgeschnittenes Bild', 'Queue: no overflow, no truncated picture');
  if (!run.hasStage || !streamRan || !gate('sessions')) add('q7', T7, UNKNOWN, missing(true) || L('noch keine Sitzung des Videoteils', 'no session of the video part yet'));
  else {
    const ovf = gate('queue_overflows'), half = gate('queue_over_half'), qmax = gate('queue_max'), big = gate('largest_au_packets');
    facts.queue_overflows = ovf; facts.queue_max = qmax; facts.largest_au_packets = big; facts.queue_over_half = beta17Gate ? half : null;
    add('q7', T7, ovf > 0 ? FAIL : PASS,
      L(`Ueberlaeufe ${ovf} (dabei Schluesselbild neu eingereiht ${fmt(gate('overflow_key_fitted'))}x); Warteschlange hoechstens ${qmax} von ${QUEUE_PACKETS} Paketen; ueber der Haelfte ${beta17Gate ? half + 'x' : '-'}; groesste Bildeinheit ${big} Pakete`, `overflows ${ovf} (key frame re-queued ${fmt(gate('overflow_key_fitted'))}x); queue at most ${qmax} of ${QUEUE_PACKETS} packets; over half ${beta17Gate ? half + 'x' : '-'}; largest access unit ${big} packets`),
      ovf > 0 ? L('Die Warteschlange lief ueber: ein Bild musste warten oder wurde verworfen, danach wird ein neues Schluesselbild angefordert. Siehe die Kapazitaet oben (Datenmenge gegen Kanal).', 'The queue overflowed: a picture had to wait or was dropped, after which a new key frame is requested. See the capacity above (data rate against channel).') : null);
  }

  // q8: oversize frames and refused data
  const T8 = L('Zu grosse Bilder und abgewiesene Daten', 'Oversize pictures and refused data');
  if (!run.hasStage || !streamRan) add('q8', T8, UNKNOWN, missing(true));
  else {
    const over = air('oversize_frames_dropped'), fe = air('frame_errors'), fed = air('feed_errors'), oe = air('other_errors'), seen = air('largest_frame_seen_bytes'), lp = air('largest_frame_bytes');
    facts.oversize_frames = beta17Air ? over : null; facts.largest_frame_bytes = seen || lp; facts.frame_errors = fe; facts.feed_errors = fed; facts.other_errors = oe;
    const bad = over > 0 || fe > 0 || fed > 0;
    add('q8', T8, bad ? FAIL : PASS,
      L(`zu grosse Bilder verworfen ${beta17Air ? over : '-'}; groesstes Bild ${seen || lp} Byte; Bildfehler ${fe}; Lesefehler ${fed}; sonstige Fehler ${oe}; letztes abgewiesenes Paket: Kennung ${fmt(air('last_refused_packet_opcode'))}, ${fmt(air('last_refused_packet_bytes'))} Byte`, `oversize pictures dropped ${beta17Air ? over : '-'}; largest picture ${seen || lp} bytes; frame errors ${fe}; feed errors ${fed}; other errors ${oe}; last refused packet: opcode ${fmt(air('last_refused_packet_opcode'))}, ${fmt(air('last_refused_packet_bytes'))} bytes`),
      bad ? L('Ein Bild passte nicht in den gemeinsamen Speicher oder ein Paket war nicht lesbar: dieses Bild fehlt, ein neues Schluesselbild wird angefordert. Groesse und Kennung stehen oben.', 'A picture did not fit into the shared slot or a packet was unreadable: that picture is missing, a new key frame is requested. Size and opcode are above.') : null);
  }

  // q9: picture types
  const T9 = L('Bildtypen (P, B, I)', 'Picture types (P, B, I)');
  if (!run.hasStage || !streamRan || !beta17Air) add('q9', T9, UNKNOWN, missing(beta17Air));
  else {
    const p = air('slices_p'), b = air('slices_b'), i = air('slices_i'), o = air('slices_sp_si'), u = air('slices_unreadable');
    facts.slices = { p, b, i, other: o, unreadable: u };
    add('q9', T9, b === 0 && u === 0 && p + i > 0 ? PASS : UNKNOWN,
      L(`P ${p}, B ${b}, I ${i}, SP/SI ${o}, nicht lesbar ${u}`, `P ${p}, B ${b}, I ${i}, SP/SI ${o}, unreadable ${u}`),
      b > 0 ? L('Das iPhone sendet B-Bilder (Bilder, die auf spaetere Bilder verweisen). Der Werksstrom hat keine. Ob das Kombi sie richtig ordnet und zeigt, sieht nur ein Mensch.', 'The iPhone sends B-frames (pictures that refer to later pictures). The factory stream has none. Whether the cluster orders and shows them correctly only a person can see.') : u > 0 ? L('Bei einem Teil der Bilder konnte die Art nicht gelesen werden.', 'The type of some pictures could not be read.') : null);
  }

  // q10: configuration changes
  const T10 = L('Wechsel der Videokonfiguration waehrend des Laufs', 'Change of the video configuration during the run');
  if (!run.hasStage || !streamRan) add('q10', T10, UNKNOWN, missing(true));
  else {
    const n = air('video_configs'), same = air('video_configs_repeated'), empty = air('video_configs_empty'), errs = air('video_config_errors');
    facts.video_configs = n; facts.video_configs_repeated = beta17Air ? same : null;
    add('q10', T10, errs > 0 ? FAIL : n <= 1 ? PASS : UNKNOWN,
      L(`unterschiedliche Konfigurationen ${n}; unveraendert wiederholt ${beta17Air ? same : '-'}; leer ${beta17Air ? empty : '-'}; Fehler ${errs}`, `different configurations ${n}; repeated unchanged ${beta17Air ? same : '-'}; empty ${beta17Air ? empty : '-'}; errors ${errs}`),
      errs > 0 ? L('Eine Konfiguration war nicht lesbar: das Bild wartet auf eine neue.', 'A configuration was unreadable: the picture waits for a new one.') : n > 1 ? L('Die Konfiguration wechselte (Groesse, Profil oder Drehung?): jeder Wechsel beginnt mit einem neuen Schluesselbild, das Bild stockt kurz. Die Werte stehen in der ersten Zeile oben.', 'The configuration changed (size, profile or rotation?): every change starts with a new key frame, the picture stalls briefly. The values are in the first line above.') : null);
  }

  // q11: how much the run proves about "a longer drive"
  const T11 = L('Aussagekraft des Laufs fuer "laengere Fahrt"', 'What the run proves about "a longer drive"');
  if (!run.hasStage || !streamRan || !beta17Gate) add('q11', T11, UNKNOWN, missing(beta17Gate));
  else {
    const mins = Math.round(windows / 60);
    const clean = q.every((s) => s.state !== FAIL);
    facts.minutes_measured = mins;
    add('q11', T11, clean && windows >= 600 ? PASS : UNKNOWN,
      L(`gemessene Stromdauer ${windows} s (etwa ${mins} min), Sitzungen des Videoteils ${fmt(gate('sessions'))}; Schritte ohne Befund: ${clean ? 'alle belegbaren' : 'nein, siehe FAIL oben'}`, `measured stream time ${windows} s (about ${mins} min), sessions of the video part ${fmt(gate('sessions'))}; steps without findings: ${clean ? 'all provable ones' : 'no, see FAIL above'}`),
      windows >= 600 ? null : L('Unter 10 Minuten Strom: das sagt noch nichts ueber eine laengere Fahrt. Bitte mindestens 30 Minuten mit laufender Karte fahren.', 'Under 10 minutes of stream: that says nothing about a longer drive yet. Please drive at least 30 minutes with the map running.'));
  }

  return { steps: q, facts };
}

function confState(state, line, en) {
  if (state === undefined) return '-';
  if (state === 0) return en ? 'none' : 'keine';
  if (state === 1) return en ? 'applied' : 'angewendet';
  return en ? `REFUSED (status ${state - 100}, line ${line})` : `ABGELEHNT (Status ${state - 100}, Zeile ${line})`;
}

/** applies "needs the earlier ones": after a FAIL the rest of its group is not reached */
function chain(list) {
  let failed = null;
  for (const s of list) {
    if (failed && s.state !== UNKNOWN) { s.state = SKIP; s.skippedBy = failed.id; }
    else if (failed && s.state === UNKNOWN) { s.skippedBy = failed.id; s.state = SKIP; }
    if (!failed && s.state === FAIL) failed = s;
  }
  return failed;
}

function analyse(run, followers) {
  const result = evaluate(run, followers);
  const profile = deriveProfile(run.factoryText);
  const quality = evaluateQuality(run, profile);      // beta.17: independent steps, no chain
  const firstFailGeneral = result.general.find((s) => s.state === FAIL) || null;
  const firstGuidance = chain(result.guidance);
  const firstVideo = chain(result.video);
  const firstUnknownVideo = result.video.find((s) => s.state === UNKNOWN && s.id !== 'b21') || null;
  const firstFailQuality = quality.steps.find((s) => s.state === FAIL) || null;
  return { run, ...result, quality: quality.steps, qualityFacts: quality.facts, firstFailQuality, firstFailGeneral, firstGuidance, firstVideo, firstUnknownVideo, profile };
}

// ---------------------------------------------------------------- report

const MARK = { PASS: '[ OK ]', FAIL: '[FAIL]', UNKNOWN: '[ ?  ]', SKIP: '[ -  ]' };

function renderRun(a, lang) {
  const t = (x) => (typeof x === 'string' ? x : x[lang]);
  const out = [];
  const run = a.run;
  out.push(`=== ${lang === 'de' ? 'Lauf' : 'Run'} ${run.name} ===`);
  const dur = run.seconds !== undefined ? (lang === 'de' ? `etwa ${Math.round(run.seconds / 60)} min (Zyklus ${run.cycle} von ${run.cycleMax})` : `about ${Math.round(run.seconds / 60)} min (cycle ${run.cycle} of ${run.cycleMax})`) : '?';
  out.push((lang === 'de' ? 'Dauer: ' : 'Duration: ') + dur);
  const show = (title, list, first, unknown) => {
    out.push('', `--- ${title}`);
    list.forEach((s, i) => {
      out.push(`${MARK[s.state]} ${String(i + 1).padStart(2)}. ${t(s.title)}`);
      const ev = t(s.evidence);
      if (ev) out.push(`          ${ev}`);
      if (s.state === FAIL && s.hint) out.push(`          -> ${t(s.hint)}`);
    });
    if (first) out.push('', (lang === 'de' ? 'ERSTER FEHLSCHRITT: ' : 'FIRST FAILING STEP: ') + `${list.indexOf(first) + 1}. ${t(first.title)}`);
    else if (unknown) out.push('', (lang === 'de' ? 'Kein Schritt ist als FAIL belegt; erster Schritt ohne Daten: ' : 'No step is proven FAIL; first step without data: ') + `${list.indexOf(unknown) + 1}. ${t(unknown.title)}`);
    else out.push('', lang === 'de' ? 'Alle belegbaren Schritte sind in Ordnung.' : 'All provable steps are fine.');
  };
  show(lang === 'de' ? 'Allgemein' : 'General', a.general, a.firstFailGeneral, null);
  if (!run.hasStage) {
    out.push('', lang === 'de' ? '--- Zielfuehrung und Kartenbild: nicht auswertbar (keine Zaehler im Lauf-Ordner; sie gibt es erst ab beta.15).' : '--- Route guidance and map picture: cannot be evaluated (no counters in the run folder; they exist from beta.15 on).');
  } else {
    show(lang === 'de' ? 'Zielfuehrung (Text, Pfeile, Entfernung im Kombi)' : 'Route guidance (text, arrows, distance in the cluster)', a.guidance, a.firstGuidance, a.guidance.find((s) => s.state === UNKNOWN));
    show(lang === 'de' ? 'Kartenbild (CarPlay-Video im Kombi)' : 'Map picture (CarPlay video in the cluster)', a.video, a.firstVideo, a.firstUnknownVideo);
    show(lang === 'de' ? 'Bildqualitaet (Strom, Verluste, Takt; das Kombi selbst sieht das Werkzeug nicht)' : 'Picture quality (stream, losses, pacing; the tool cannot see the cluster itself)', a.quality, a.firstFailQuality, a.quality.find((s) => s.state === UNKNOWN));
  }
  const events = run.events.filter((e) => e.part !== 'hmi').slice(0, 60);
  if (events.length) {
    out.push('', `--- ${lang === 'de' ? 'Ereignisse (in der Reihenfolge der Datei; t = ms der Uhr des Radios)' : 'Events (in file order; t = ms of the radio clock)'}`);
    for (const e of run.events.slice(0, 80)) out.push(`  t=${e.t} ${e.part}: ${e.text}${e.number !== null && !e.hex ? ' ' + e.number : ''}${e.hex ? ' [' + e.hex.slice(0, 48) + (e.hex.length > 48 ? '...' : '') + ']' : ''}`);
  }
  return out.join('\n');
}

function renderProfile(a, lang, withTables) {
  const p = a.profile;
  const out = [];
  if (!p.ok) { out.push(lang === 'de' ? 'Mitschnitt des Werksstroms: nicht vorhanden oder zu klein (hook_mst2-eu-factory-ts.log, Test D).' : 'Capture of the factory stream: absent or too small (hook_mst2-eu-factory-ts.log, test D).'); return out.join('\n'); }
  out.push(lang === 'de' ? 'Aus dem Mitschnitt des Werksstroms abgeleitet (Zahlen DIESES Radios und Kombis) gegen unsere Voreinstellung (Profil W):' : 'Derived from the capture of the factory stream (numbers of THIS radio and cluster) against our default (profile W):');
  const hex = (n) => `0x${n.toString(16)}`;
  for (const k of Object.keys(TS_DEFAULTS)) {
    const v = p.derived[k];
    const isPid = /_pid$/.test(k);
    const shown = v === undefined ? '-' : isPid ? hex(v) : String(v);
    const def = isPid ? hex(TS_DEFAULTS[k]) : String(TS_DEFAULTS[k]);
    out.push(`  ${k.padEnd(16)} ${shown.padEnd(10)} ${v === undefined ? (lang === 'de' ? '(nicht ableitbar)' : '(not derivable)') : String(v) === String(TS_DEFAULTS[k]) ? (lang === 'de' ? '= Voreinstellung' : '= default') : (lang === 'de' ? `ANDERS als Voreinstellung (${def})` : `DIFFERENT from the default (${def})`)}`);
  }
  for (const n of p.notes) out.push(`  * ${n}`);
  out.push('', lang === 'de' ? 'Fertige Datei mst2-eu-ts.conf (mit --write-conf <datei> speichern):' : 'Ready file mst2-eu-ts.conf (save with --write-conf <file>):', ...confText(p, withTables).trimEnd().split('\n').map((l) => '  ' + l));
  return out.join('\n');
}

function main(argv) {
  const args = { inputs: [], lang: 'both', json: false, tables: false, conf: null, variant: 'w' };
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--lang') args.lang = argv[++i];
    else if (a === '--json') args.json = true;
    else if (a === '--tables') args.tables = true;
    else if (a === '--write-conf') args.conf = argv[++i];
    else if (a === '--variant') args.variant = argv[++i];
    else if (a === '-h' || a === '--help') { args.help = true; } else args.inputs.push(a);
  }
  if (args.help || !args.inputs.length) {
    console.log('Aufruf / usage: node tools/diagnose.cjs <lauf-ordner|logs-ordner> [...] [--lang de|en|both] [--json] [--write-conf <datei>] [--tables] [--variant w|tetesh]');
    return args.help ? 0 : 2;
  }
  if (args.variant !== 'w' && args.variant !== 'tetesh') { console.error('--variant: w (Voreinstellung / default) oder / or tetesh'); return 2; }
  const runs = findRuns(args.inputs);
  if (!runs.length) { console.error('Keine Lauf-Ordner gefunden / no run folders found (erwartet: sd_lauf<N>_<KENNUNG> mit herzschlag.txt oder hook_mst2-eu-*).'); return 1; }
  const results = runs.map((run, i) => analyse(run, i < runs.length - 1 && runs[i + 1].number !== null && run.number !== null && path.dirname(runs[i + 1].dir) === path.dirname(run.dir)));
  if (args.json) {
    console.log(JSON.stringify(results.map((r) => ({ run: r.run.name, seconds: r.run.seconds ?? null, firstFailGeneral: r.firstFailGeneral && r.firstFailGeneral.id, firstFailGuidance: r.firstGuidance && r.firstGuidance.id, firstFailVideo: r.firstVideo && r.firstVideo.id, firstFailQuality: r.firstFailQuality && r.firstFailQuality.id, steps: [...r.general, ...r.guidance, ...r.video, ...r.quality].map((s) => ({ id: s.id, state: s.state })), quality: r.qualityFacts, profile: r.profile })), null, 2));
  } else {
    const langs = args.lang === 'both' ? ['de', 'en'] : [args.lang === 'en' ? 'en' : 'de'];
    for (const lang of langs) {
      if (langs.length > 1) console.log(`\n######## ${lang === 'de' ? 'DEUTSCH' : 'ENGLISH'} ########\n`);
      for (const r of results) { console.log(renderRun(r, lang)); console.log('\n' + renderProfile(r, lang, args.tables) + '\n'); }
    }
  }
  if (args.conf) {
    const best = results.map((r) => r.profile).filter((p) => p.ok).pop();
    if (!best) { console.error('Kein Mitschnitt zum Ableiten / no capture to derive from.'); return 1; }
    fs.writeFileSync(args.conf, confText(best, args.tables, args.variant));
    console.error(`geschrieben / written: ${args.conf}`);
  }
  return 0;
}

module.exports = { parseStage, parseEvents, parseJournal, parseApJournal, parseApLog, cycleSeconds, deriveProfile, confText, readPat, readPmt, analyse, evaluateQuality, factoryParamSets, findRuns, loadRun, PASS, FAIL, UNKNOWN, SKIP };
if (require.main === module) process.exitCode = main(process.argv.slice(2));
