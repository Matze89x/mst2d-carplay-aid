#!/usr/bin/env node
'use strict';
/*
 * Diagnose der zurueckgebrachten Lauf-Ordner (ab beta.15) / diagnosis of the returned run folders (from beta.15).
 *
 *   node tools/diagnose.cjs <ordner> [<ordner> ...] [--lang de|en|both] [--json] [--write-conf <datei>] [--tables] [--variant w|tetesh] [--foto-zeit HHMM] [--foto-eta HHMM]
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
 * Danach der Abschnitt "Zusatzfunktionen" (Schritte x1..x5): Nachtmodus der zweiten Anzeige (setNightMode), Optionen und URL der Anzeige, Ratenbegrenzer des Empfaengers,
 * angebotene Bildrate, Takt der Schluesselbild-Anforderung. Gelesen werden die Zaehler night_*, mode_*, rate_* der Datei hook_mst2-eu-stage-airplay.txt und die Datei
 * hook_mst2-eu-rate.state. After that the section "additional functions" (steps x1..x5): night mode of the second display, options and URL of the display, rate limiter of
 * the receiver, offered frame rate, pace of the key frame requests.
 *
 * Ab beta.25 der Abschnitt "Kombi-Anzeige" (Schritte c1..c7): welche Bedingung den Kartenwechsel des HMI aufhaelt (Zaehler map_switch_*), der Zustand der Uebernahme des
 * Werksstroms (hook_mst2-eu-carrier.state), ob das Bild mit passender Zeit im Strom liegt (mit Profil, Stufe und Bildgroesse aus dem SPS), die Nachtmodus-Haken-Zaehler,
 * Sync-Anforderung / Ausgabe-Gesundheit / Bildverlauf, die Stream-Kennung der zweiten Anzeige und die HMI-Huelle (c7: Kartenbesitzer map_owner_*, Huellen nav_proxy_* / cp_proxy_*,
 * recovery_*, Bild-Lease, Kette der Lebenszeichen eines stehenden Bildes; Datei hook_mst2-eu-stage-hmi.txt).
 * Since beta.25 the section "cluster display" (steps c1..c7): which condition holds back the HMI's map switch (counters map_switch_*), the state of the takeover of the factory
 * stream (hook_mst2-eu-carrier.state), whether the picture is in the stream with a fitting time (with profile, level and picture size from the SPS), the night hook counters, sync
 * request / output health / picture history, the stream ID of the second display and the HMI shell (c7: map owner map_owner_*, proxies nav_proxy_* / cp_proxy_*, recovery_*,
 * video lease, chain of the signs of life of a standing picture; file hook_mst2-eu-stage-hmi.txt).
 *
 * Ab beta.25 steht ganz oben im Bericht eines jeden Laufs der Abschnitt "Schutz" (Schritte p1 und p2): hat der Boot-Schleifen-Schutz ausgeloest (Journal Phase T, Datei
 * hook_mst2-eu-boot-state = 0, Zeile "PROTECTION TRIPPED", Notfalldatei hook_mst2-eu-disable des Schutzes) oder die Stufenleiter der CarPlay-Haken die Stufe X erreicht
 * (journal_ap.txt, protokoll_ap.txt), und ob die Bestaetigung des Starts aufgegeben wurde ("boot confirm gave up"). Die Antwort lautet "SCHUTZ AUSGELOEST: alle Teile aus"
 * bzw. "Schutz nicht ausgeloest" bzw. "unbekannt (Dateien fehlen)". Wieder einschalten: neu installieren oder die Datei mst2-eu-rearm im Ordner mst2d-carplay-aid der Karte.
 * Since beta.25 the first thing in the report of every run is the section "protection" (steps p1 and p2): did the boot-loop breaker trip (journal phase T, file
 * hook_mst2-eu-boot-state = 0, line "PROTECTION TRIPPED", the breaker's own kill file hook_mst2-eu-disable) or did the ladder of the CarPlay hooks reach level X
 * (journal_ap.txt, protokoll_ap.txt), and was the confirmation of the boot given up ("boot confirm gave up"). Re-arming: reinstall, or the file mst2-eu-rearm in the
 * card's folder mst2d-carplay-aid.
 *
 * Ab beta.25 der Abschnitt "Pfeile" (Schritte f1..f12): die nativen Pfeile im Kombi, vom Angebot der Komponente und der Startanfrage 0x5200 ueber die Antwort des iPhones (rx_*),
 * das Relais (Zustandsfolge state_seq, Pausen, Haltezeiten), das Lesen und Veroeffentlichen im HMI (arrows_sent, publish_*, clears_*) bis zum Foto des Kombis. Gelesen werden die
 * Zaehler der Teile rgi, rgisend und hmi und die beiden Zahlen-Spuren hook_mst2-eu-rgi.trace und hook_mst2-eu-hmi.trace (nur Zahlen). Mit --foto-zeit HHMM druckt das Werkzeug
 * die Zeilen der HMI-Spur um die Uhrzeit des Fotos (f11), mit --foto-eta HHMM vergleicht es die Ankunftszeit im Kombi mit Radiouhr + Restzeit der Spur (f12; geht die Uhr des
 * Radios offensichtlich falsch, ist das Ergebnis "unbekannt"). Fehlen die neuen Zaehler (aelterer Lauf), ist der Schritt UNKNOWN, nie FAIL. docs/PFEILE.md.
 * Since beta.25 the section "arrows" (steps f1..f12): the native cluster arrows, from the offer of the component and the start request 0x5200 over the answer of the iPhone (rx_*),
 * the relay (state sequence state_seq, pauses, hold times), reading and publishing in the HMI (arrows_sent, publish_*, clears_*) to the photo of the cluster. It reads the counters
 * of the parts rgi, rgisend and hmi and the two number traces hook_mst2-eu-rgi.trace and hook_mst2-eu-hmi.trace (numbers only). With --foto-zeit HHMM the tool prints the lines of
 * the HMI trace around the time of the photo (f11), with --foto-eta HHMM it compares the arrival time in the cluster with the radio clock + the remaining time of the trace (f12;
 * if the radio clock is obviously wrong the result is "unknown"). When the new counters are missing (an older run) the step is UNKNOWN, never FAIL.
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

/** Names of the same files in a folder saved from the menu (logs-from-menu/run-N): the card logger renames them, the menu copies them as they are. */
const MENU_NAMES = { 'journal_boot.txt': 'mst2-eu-boot.dat', 'journal_ap.txt': 'mst2-eu-ap.dat', 'protokoll_ap.txt': 'mst2-eu-ap.log', 'protokoll_ap_alt.txt': 'mst2-eu-ap.log.1' };
const MENU_RUN_FILE = /^mst2-eu-(stage-\w+\.txt|stage-events\.log|boot\.dat|boot-state)$/;

/** The measurement over time (beta.44, native/delphi-qnx/include/dcc_measure.h): "t=<ms> <kind> ms=<covered> name=value ..." per line; "-" = not read. */
function parseMeasure(text) {
  const lines = [];
  if (typeof text !== 'string') return lines;
  for (const raw of text.split(/\r?\n/)) {
    const m = /^t=(\d+) (cpu|pictures|delay) ms=(\d+)((?: \w+=(?:\d+|-))*)$/.exec(raw);
    if (!m) continue;
    const v = {};
    for (const f of m[4].matchAll(/ (\w+)=(\d+|-)/g)) v[f[1]] = f[2] === '-' ? null : Number(f[2]);
    lines.push({ t: Number(m[1]), kind: m[2], ms: Number(m[3]), v });
  }
  return lines;
}

function loadRun(dir) {
  const files = fs.readdirSync(dir);
  // the name of the card logger first; then the name the menu leaves (beta.44: before, a folder saved from the menu was not read at all)
  const get = (name) => readText(path.join(dir, name))
    ?? (name.startsWith('hook_') ? readText(path.join(dir, name.slice(5))) : MENU_NAMES[name] ? readText(path.join(dir, MENU_NAMES[name])) : null);
  const run = { dir, name: path.basename(dir), stage: {}, events: [], guardNotes: [], files };
  const m = /^sd_lauf(\d+)_([0-9A-Fa-f]+)$/.exec(run.name);
  run.number = m ? Number(m[1]) : null;
  run.id = m ? m[2] : null;
  for (const f of files) {
    // the stage files, and the rate limiter's own state file (same format, part "rate")
    // (beta.25: also the carrier's state file of the video part, part "carrier")
    const s = /^(?:hook_)?mst2-eu-stage-(\w+)\.txt$/.exec(f) || /^(?:hook_)?mst2-eu-(rate|carrier)\.state$/.exec(f);
    if (s) { const parsed = parseStage(get(f)); if (parsed) run.stage[parsed.part] = parsed; }
  }
  run.events = parseEvents(get('hook_mst2-eu-stage-events.log'));
  const guard = get('hook_mst2-eu-rgi.log');
  if (guard) for (const line of guard.split(/\r?\n/)) { const g = /^guard (\w+): (.*)$/.exec(line); if (g) run.guardNotes.push({ part: g[1], text: g[2] }); }
  run.guardRaw = guard;
  const hb = /Zyklus=(\d+) von (\d+)/.exec(get('herzschlag.txt') || '');
  if (hb) { run.cycle = Number(hb[1]); run.cycleMax = Number(hb[2]); run.seconds = cycleSeconds(run.cycle); }
  run.journal = parseJournal(get('journal_boot.txt'));
  // beta.25: the decision of this boot ("1" = the parts may run, "0" = the breaker holds them off) and the breaker's own RAM kill file (the SD logger copies both as hook_mst2-eu-*)
  const bootState = get('hook_mst2-eu-boot-state');
  run.bootState = typeof bootState === 'string' ? (/^\s*([01])/.exec(bootState) || [null, '?'])[1] : null;
  run.killRam = get('hook_mst2-eu-disable');
  run.apJournal = parseApJournal(get('journal_ap.txt'));
  run.apLog = parseApLog(get('protokoll_ap_alt.txt'), get('protokoll_ap.txt'));
  run.factoryText = get('hook_mst2-eu-factory-ts.log');
  // beta.25, the arrows: the two number traces (RAM files of the radio, copied by the card logger), the card copy of the arrow switch (first character only: '0' = OFF)
  // and the year of the logger date (a radio without a time source starts in 2015: then a clock time of the trace cannot be matched to a photo)
  run.hmiTrace = parseHmiTrace(get('hook_mst2-eu-hmi.trace'));
  run.rgiTrace = parseRgiTrace(get('hook_mst2-eu-rgi.trace'));
  const featArrows = get('hook_mst2-eu-feat-arrows');
  run.featArrows = typeof featArrows === 'string' ? featArrows.slice(0, 1) : null;
  run.radioYear = radioYear(get('herzschlag.txt'));
  run.hasAnyHook = files.some((f) => /^hook_mst2-eu-/.test(f) || MENU_RUN_FILE.test(f));
  run.fromMenu = !files.some((f) => /^hook_mst2-eu-/.test(f)) && files.some((f) => MENU_RUN_FILE.test(f));
  run.measure = parseMeasure(get('hook_mst2-eu-measure.log'));
  run.hasStage = Object.keys(run.stage).length > 0;
  return run;
}

function findRuns(inputs) {
  const runs = [];
  const seen = new Set();
  const add = (dir) => { const real = path.resolve(dir); if (!seen.has(real)) { seen.add(real); try { runs.push(loadRun(real)); } catch { /* unreadable */ } } };
  const looksLikeRun = (dir) => { try { return fs.readdirSync(dir).some((f) => /^(herzschlag\.txt|hook_mst2-eu-.*|START_.*\.txt|journal_boot\.txt|journal_ap\.txt)$/.test(f) || MENU_RUN_FILE.test(f)); } catch { return false; } };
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
  const recvOk = air('receiver_started'), recvFail = air('receiver_failed'), code = air('receiver_fail_code'), detail = air('receiver_fail_detail');
  vs('b6', L('Empfaenger fuer den Bildstrom gestartet', 'Receiver for the picture stream started'), recvOk === undefined ? UNKNOWN : recvOk > 0 ? PASS : FAIL, L(`receiver_started=${fmt(recvOk)}, receiver_failed=${fmt(recvFail)}, Code=${fmt(code)}${detail ? ', Detail-Bits=' + fmt(detail) : ''}`, `receiver_started=${fmt(recvOk)}, receiver_failed=${fmt(recvFail)}, code=${fmt(code)}${detail ? ', detail bits=' + fmt(detail) : ''}`),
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

/**
 * The additions of the beta after .18 (all independent, no chain): day/night of the second display (setNightMode), the option files of the display's URL, the rate
 * limiter of the receiver, the frame rate offered to the phone and the pace of the key frame requests. Like the quality steps: UNKNOWN when the run holds no counters
 * for it (older version, or the part never ran); FAIL only for what the counters PROVE (a command the SDK refused every time, a limiter that is stuck).
 */
function evaluateExtras(run) {
  const x = [];
  // the report shows a hint only for a FAIL: for every other state the note is part of the evidence line
  const add = (id, title, state, evidence, hint) => {
    const ev = evidence || L('', '');
    if (hint && state !== FAIL) x.push({ group: 'X', id, title, state, evidence: L(ev.de ? `${ev.de}. ${hint.de}` : hint.de, ev.en ? `${ev.en}. ${hint.en}` : hint.en), hint: null });
    else x.push({ group: 'X', id, title, state, evidence: ev, hint: hint || null });
  };
  const has = (part, key) => !!(run.stage[part] && key in run.stage[part].values);
  const air = (k) => val(run, 'airplay', k);
  const facts = {};
  const old = (key) => (!run.hasStage ? L('keine Zaehler im Lauf-Ordner', 'no counters in the run folder') : !has('airplay', key) ? L('dieser Lauf stammt von einer Version ohne diese Zaehler', 'this run comes from a version without these counters') : null);

  // x1: day / night of the second display
  const T1 = L('Nachtmodus der zweiten Anzeige (setNightMode)', 'Night mode of the second display (setNightMode)');
  const noN = old('night_known');
  if (noN) add('x1', T1, UNKNOWN, noN);
  else {
    const known = air('night_known'), value = air('night_value'), seen = air('night_info_seen'), changes = air('night_changes'), sent = air('night_sent'), refused = air('night_refused');
    const ok = air('night_completed_ok'), failed = air('night_completed_failed'), given = air('night_given_up'), unreadable = air('night_info_unreadable'), nocf = air('night_no_boolean_constants'), off = air('night_switch_off_seen');
    facts.night = { known, value, info_seen: seen, changes, sent, refused, ok, failed, given_up: given, switch_off_seen: off };
    const numbers = L(`Wert im /info gelesen ${seen}x (zuletzt ${known ? (value ? 'Nacht' : 'Tag') : '-'}), Wechsel ${changes}; Befehl gesendet ${sent}, abgelehnt ${refused}, angenommen ${ok}, fehlgeschlagen ${failed}, aufgegeben ${given}; Schalter aus gesehen ${off}x; nicht lesbar ${unreadable}`,
      `value read from /info ${seen}x (last ${known ? (value ? 'night' : 'day') : '-'}), changes ${changes}; command sent ${sent}, refused ${refused}, accepted ${ok}, failed ${failed}, given up ${given}; switch seen off ${off}x; unreadable ${unreadable}`);
    if (given > 0 || (refused > 0 && sent === 0) || (failed > 0 && ok === 0 && sent > 0)) add('x1', T1, FAIL, numbers, L('Das Radio konnte setNightMode nicht an das iPhone bringen (Status in night_last_status) oder das iPhone lehnte ihn ab: die Karte im Kombi folgt dem Tag/Nacht-Wechsel nicht.', 'The radio could not get setNightMode to the iPhone (status in night_last_status) or the iPhone refused it: the map in the cluster does not follow day/night.'));
    else if (!known) add('x1', T1, UNKNOWN, numbers, nocf > 0 ? L('Die Boolesch-Konstanten der Bibliothek fehlen: nichts kann gelesen oder gesendet werden.', 'The boolean constants of the library are missing: nothing can be read or sent.') : off > 0 ? L('Der Schalter /dev/shmem/mst2-eu-feat-night steht auf 0.', 'The switch /dev/shmem/mst2-eu-feat-night says 0.') : L('Im /info stand kein lesbarer Wert nightMode (oder das iPhone fragte nicht).', 'The /info held no readable nightMode value (or the phone did not ask).'));
    else if (ok > 0) add('x1', T1, PASS, numbers);
    else add('x1', T1, UNKNOWN, numbers, sent > 0 ? L('Gesendet, aber noch keine Antwort des iPhones im Lauf.', 'Sent, but no answer of the iPhone in the run yet.') : L('Der Wert ist bekannt, es wurde aber nichts gesendet (Strom des Kombis nicht aufgebaut oder Verbindung zu kurz).', 'The value is known but nothing was sent (stream of the cluster not up, or the connection too short).'));
  }

  // x2: option files and the URL of the display
  const T2 = L('Optionen der Kombi-Anzeige (Dateien, URL, Aenderung im Betrieb)', 'Options of the cluster display (files, URL, change while running)');
  const noM = old('mode_urls_built');
  if (noM) add('x2', T2, UNKNOWN, noM);
  else {
    const built = air('mode_urls_built'), cards = air('mode_cards_view'), eta = air('mode_eta'), speed = air('mode_speed_limit'), layout = air('mode_layout'), word = air('mode_state_word'), auto = air('mode_auto_view');
    const changes = air('mode_url_changes'), sent = air('mode_url_sent'), refused = air('mode_url_refused'), ok = air('mode_url_completed_ok'), failed = air('mode_url_completed_failed');
    const offInfo = air('mode_cluster_off_info'), offSetup = air('mode_cluster_off_setup'), swOff = air('mode_switch_off_seen');
    facts.mode = { urls_built: built, cards_view: cards, auto_view: auto, eta, speed_limit: speed, layout, state_word: word, url_changes: changes, url_sent: sent, url_refused: refused, url_ok: ok, url_failed: failed, cluster_off_info: offInfo, cluster_off_setup: offSetup };
    const layoutName = ['top', 'left', 'right'][layout] || String(layout);
    const numbers = L(`Ansicht ${cards ? 'Anweisungskarten' : 'Karte'}${auto ? ' (Wahl Automatisch)' : ''}, Ankunftszeit ${eta ? 'an' : 'aus'}, Tempolimit ${speed ? 'an' : 'aus'}, Lage ${layoutName}, Zustandswort ${word}; URL gebaut ${built}x; Aenderungen im Betrieb ${changes}, requestUI gesendet ${sent}, abgelehnt ${refused}, angenommen ${ok}, fehlgeschlagen ${failed}; carplay.cluster "off" gesehen: /info ${offInfo}x, SETUP ${offSetup}x; Schalter aus gesehen ${swOff}x`,
      `view ${cards ? 'instruction cards' : 'map'}${auto ? ' (choice Automatic)' : ''}, arrival time ${eta ? 'on' : 'off'}, speed limit ${speed ? 'on' : 'off'}, layout ${layoutName}, state word ${word}; URL built ${built}x; changes while running ${changes}, requestUI sent ${sent}, refused ${refused}, accepted ${ok}, failed ${failed}; carplay.cluster "off" seen: /info ${offInfo}x, SETUP ${offSetup}x; switch seen off ${swOff}x`);
    const cardsHint = cards ? L('Hinweis: Die Anweisungskarten-Ansicht (maneuverLayout) kann die Bildrate des iPhones stark senken (Messungen anderer Projekte); die Karte ist die Voreinstellung.', 'Note: the instruction-card view (maneuverLayout) can lower the iPhone frame rate a lot (measured by other projects); the map is the default.') : null;
    if ((refused > 0 && sent === 0) || (failed > 0 && ok === 0 && sent > 0)) add('x2', T2, FAIL, numbers, L('Die geaenderte URL kam nicht beim iPhone an (requestUI abgelehnt oder fehlgeschlagen, Status in mode_url_last_status).', 'The changed URL did not reach the iPhone (requestUI refused or failed, status in mode_url_last_status).'));
    else if (offInfo > 0) add('x2', T2, UNKNOWN, numbers, L('carplay.cluster steht auf "off": die zweite Anzeige wurde nicht angeboten (gewollt, wenn die Datei absichtlich angelegt wurde).', 'carplay.cluster says "off": the second display was not offered (intended if the file was created on purpose).'));
    else if (built === 0) add('x2', T2, UNKNOWN, numbers, L('Die URL wurde aus den Dateien nicht gebaut (Stufe unter 3, Schalter aus, URL-Datei gesetzt, oder das iPhone fragte nicht).', 'The URL was not built from the files (level below 3, switch off, URL file set, or the iPhone did not ask).'));
    else add('x2', T2, PASS, numbers, cardsHint);
  }

  // x3: rate limiter of the receiver
  const T3 = L('Ratenbegrenzer des Empfaengers (Datenport der Kombi-Anzeige)', 'Rate limiter of the receiver (data port of the cluster display)');
  const noR = !run.hasStage ? L('keine Zaehler im Lauf-Ordner', 'no counters in the run folder') : (!has('airplay', 'rate_streams') && !has('rate', 'budget_kbps')) ? L('dieser Lauf stammt von einer Version ohne Ratenbegrenzer', 'this run comes from a version without the rate limiter') : null;
  if (noR) add('x3', T3, UNKNOWN, noR);
  else {
    const pick = (a, b) => (has('airplay', a) ? air(a) : val(run, 'rate', b));
    const budget = pick('rate_budget_kbps', 'budget_kbps'), waits = pick('rate_waits', 'waits'), waited = pick('rate_waited_ms', 'waited_ms'), kb = pick('rate_read_kb', 'read_kb'), streams = air('rate_streams') || 0;
    const seconds = val(run, 'gate', 'windows_1s') || 0;
    facts.rate = { budget_kbps: budget, waits, waited_ms: waited, read_kb: kb, streams };
    const numbers = L(`Budget ${budget ? budget + ' kbit/s' : 'aus'}; Wartezeiten ${waits}, zusammen ${waited} ms; gelesen ${kb} KB; Strome ${streams}`, `budget ${budget ? budget + ' kbit/s' : 'off'}; waits ${waits}, together ${waited} ms; read ${kb} KB; streams ${streams}`);
    if (!budget) add('x3', T3, UNKNOWN, numbers, L('Der Begrenzer ist aus (Voreinstellung seit beta.25: wie im funktionierenden Werkssystem; die Datei /dev/shmem/mst2-eu-rate.budget mit einer Zahl in kbit/s schaltet ihn ein, 0 oder off schaltet ihn aus).', 'The limiter is off (the default since beta.25, as in the working system; the file /dev/shmem/mst2-eu-rate.budget holding a number in kbit/s switches it on, 0 or off switches it off).'));
    else if (seconds > 20 && waited > seconds * 500) add('x3', T3, UNKNOWN, numbers, L('Der Begrenzer hielt das iPhone mehr als die halbe Zeit zurueck: der Strom ist groesser als das Budget. Budget anheben (Datei) oder die Bitrate des Stroms senken.', 'The limiter held the iPhone back for more than half the time: the stream is bigger than the budget. Raise the budget (file) or lower the bit rate of the stream.'));
    else add('x3', T3, PASS, numbers, waits > 0 ? L('Er hat das iPhone zeitweise gebremst (kein Fehler: so ist er gedacht).', 'It held the iPhone back at times (not an error: that is what it is for).') : null);
  }

  // x4: frame rate offered to the phone
  const T4 = L('Bildrate, die dem iPhone fuer die zweite Anzeige angeboten wird', 'Frame rate offered to the iPhone for the second display');
  const noF = old('cluster_max_fps');
  if (noF) add('x4', T4, UNKNOWN, noF);
  else {
    const offered = air('cluster_max_fps'), assumed = has('airplay', 'ingress_assumed_fps') ? air('ingress_assumed_fps') : null;
    facts.fps_offered = offered; facts.fps_assumed_by_ingress = assumed;
    const numbers = L(`angeboten ${offered} Bilder/s; Zeitachse des Videoteils rechnet mit ${assumed === null ? '-' : assumed}`, `offered ${offered} frames/s; the timeline of the video part assumes ${assumed === null ? '-' : assumed}`);
    add('x4', T4, offered <= 20 && (assumed === null || assumed === offered) ? PASS : UNKNOWN, numbers, offered > 20 ? L('Diese Version bietet mehr als 20 Bilder/s an (das Werkssystem hoechstens 20).', 'This version offers more than 20 frames/s (the working system at most 20).') : null);
  }

  // x5: pace of the key frame requests after a loss
  const T5 = L('Takt der Schluesselbild-Anforderung nach einem Verlust (forceKeyFrame)', 'Pace of the key frame requests after a loss (forceKeyFrame)');
  const noK = old('recover_step_first_ms');
  if (noK) add('x5', T5, UNKNOWN, noK);
  else {
    const first = air('recover_step_first_ms'), last = air('recover_step_last_ms');
    facts.recover_first_step_ms = first; facts.recover_last_step_ms = last;
    add('x5', T5, first === 250 && last === 8000 ? PASS : UNKNOWN, L(`Schritte von ${first} ms bis ${last} ms (Soll: 250 ms ... 8000 ms, also 0, 0,25, 0,5, 1, 2, 4, 8 s)`, `steps from ${first} ms to ${last} ms (target: 250 ms ... 8000 ms, that is 0, 0.25, 0.5, 1, 2, 4, 8 s)`));
  }
  return { steps: x, facts };
}

// ---------------------------------------------------------------- the cluster side (beta.25): map switch, takeover, night hook, messages between the parts

// the gate codes of the HMI's map switch (MapSwitchOwner.java, counter map_switch_gate): which condition held the switch back at the LAST look
const MAP_SWITCH_GATES = {
  1: (v) => L('Der Schalter fuer den Kartenwechsel ist nicht gesetzt (Feature-Flag aus): der Wechsel ist ausgeschaltet.', 'The flag for the map switch is not set: the switch is turned off.'),
  2: (v) => L(`Der Navigationsdienst ist nicht voll betriebsbereit (Zustand ${v.nav_state}, erwartet 100).`, `The navigation service is not fully operable (state ${v.nav_state}, expected 100).`),
  3: () => L('Es gibt keinen Kartendienst des Kombis (cluster map service): ohne ihn kann die Karte nicht ins Kombi gelegt werden.', 'There is no cluster map service: without it the map cannot be moved to the cluster.'),
  4: () => L('Der Fahrer hat selbst zurueckgeschaltet (Override): es wird nicht gegen seinen Willen wieder umgeschaltet, solange das Telefonbild laeuft.', 'The driver switched back (override): the switch is not repeated against that while the phone picture runs.'),
  5: () => L('Die Karte ist nicht im Display (Zustand ungleich VISIBLE_IN_ABT): das Radio zeigt gerade etwas anderes als die Karte.', 'The map is not in the display (state is not VISIBLE_IN_ABT): the radio shows something else than the map right now.'),
  6: (v) => L(`Der Kartendienst des Kombis ist nicht bereit (icState ${v.ic_state}, erwartet READY = 10).`, `The cluster map service is not ready (icState ${v.ic_state}, expected READY = 10).`),
  7: () => L('Das Kombi meldet den Kartenwechsel als nicht verfuegbar (isMapSwitchFunctionAvailableInKombi = nein).', 'The cluster reports the map switch as not available (isMapSwitchFunctionAvailableInKombi = no).'),
  8: () => L('Wartet auf die naechste Wiederholung (Abstand 2 s): kein Fehler.', 'Waiting for the retry time (distance 2 s): not an error.'),
};
const CAR_STATE_NAMES = [L('PASS (Werksstrom unveraendert)', 'PASS (factory stream unchanged)'), L('ARMED (bereit)', 'ARMED (ready)'), L('TAKEOVER (Telefonbild im Strom)', 'TAKEOVER (phone picture in the stream)'), L('HOLD_PHONE (letztes Bild gehalten)', 'HOLD_PHONE (last picture held)'), L('RETURN_HOLD (Rueckgabe)', 'RETURN_HOLD (giving back)')];
const LEAVE_NAMES = {
  leave_backlog: L('Ausgabe zu weit zurueck', 'output too far behind'), leave_dropped: L('Ring lehnte ein Bild ab', 'ring refused a picture'), leave_profile: L('Schluesselbild mit anderem Profil', 'key frame with another profile'),
  leave_stop: L('Telefon beendete das Bild', 'the phone ended the picture'), leave_gap: L('Werkssystem schrieb 1 s nicht', 'factory wrote nothing for 1 s'), leave_idle: L('nichts mehr verbraucht und kein Lebenszeichen', 'nothing consumed and no sign of life'),
  leave_controller: L('Steuerung verschwunden', 'controller disappeared'), leave_sync: L('Paketsynchronisation verloren (hart)', 'packet sync lost (hard)'), leave_write: L('Schreiben nach isoTX fehlgeschlagen (hart)', 'write to isoTX failed (hard)'),
  leave_pmt: L('PAT/PMT geaendert (hart)', 'PAT/PMT changed (hard)'), leave_disabled: L('abgeschaltet (hart)', 'switched off (hard)'), leave_ring: L('Ring beschaedigt (hart)', 'ring damaged (hard)'),
  leave_out: L('Ausgabewarteschlange uebergelaufen (hart)', 'output queue overflowed (hard)'), leave_pes: L('PES-Kopf fehlt (hart)', 'PES header missing (hard)'), leave_return: L('Rueckgabe an das Werkssystem', 'return to the factory stream'),
};

function evaluateCluster(run) {
  const x = [];
  const add = (id, title, state, evidence, hint) => {
    const ev = evidence || L('', '');
    if (hint && state !== FAIL) x.push({ group: 'C', id, title, state, evidence: L(ev.de ? `${ev.de}. ${hint.de}` : hint.de, ev.en ? `${ev.en}. ${hint.en}` : hint.en), hint: null });
    else x.push({ group: 'C', id, title, state, evidence: ev, hint: hint || null });
  };
  const has = (part, key) => !!(run.stage[part] && key in run.stage[part].values);
  const hmi = (k) => val(run, 'hmi', k), car = (k) => val(run, 'carrier', k), air = (k) => val(run, 'airplay', k), gate = (k) => val(run, 'gate', k);
  const facts = {};
  const noCar = !run.stage.carrier ? L('keine Datei hook_mst2-eu-carrier.state im Lauf-Ordner (der Videoteil schreibt sie ab beta.24; der Logger muss sie mitkopieren)', 'no file hook_mst2-eu-carrier.state in the run folder (the video part writes it since beta.24; the logger has to copy it)') : null;
  const signed = (abs, neg) => (neg ? -abs : abs);

  // c1: which condition holds the map switch back
  const T1 = L('Kartenwechsel ins Kombi: welche Bedingung haelt ihn auf', 'Map switch to the cluster: which condition holds it back');
  if (!run.stage.hmi) add('c1', T1, UNKNOWN, L('keine HMI-Zaehler im Lauf-Ordner', 'no HMI counters in the run folder'));
  else if (!has('hmi', 'map_switch_gate')) add('c1', T1, UNKNOWN, L('dieser Lauf stammt von einer Version ohne die Zaehler map_switch_* (ab beta.25)', 'this run comes from a version without the counters map_switch_* (beta.25 and newer)'));
  else {
    const v = { gate: hmi('map_switch_gate'), sent: hmi('map_switch_sent') || 0, override: hmi('map_switch_override') || 0, errors: hmi('map_switch_errors') || 0, state: hmi('map_switch_state') || 0,
      flag: hmi('map_switch_flag') || 0, flag_set: hmi('map_switch_flag_set') || 0, nav_state: hmi('map_switch_nav_state') || 0, ic_state: hmi('map_switch_ic_state') || 0, available: hmi('map_switch_available') || 0 };
    const why = MAP_SWITCH_GATES[v.gate] ? MAP_SWITCH_GATES[v.gate](v) : null;
    const where = [L('nicht verfuegbar', 'not available'), L('im Display', 'in the display'), L('im Kombi', 'in the cluster'), L('geht zurueck ins Display (Anforderung)', 'going back to the display (requested)'), L('geht zurueck ins Display (Karte wird gezeigt)', 'going back to the display (map shown)'), L('geht ins Kombi', 'going to the cluster')][v.state] || L(String(v.state), String(v.state));
    v.blocked_by = v.gate;
    facts.map_switch = v;
    const numbers = L(`letzte Pruefung: Code ${v.gate}${v.gate === 0 ? ' (Ereignis gesendet)' : ''}; gesendet ${v.sent}x, Fahrer schaltete zurueck ${v.override}x, Fehler ${v.errors}; Flag ${v.flag} (gesetzt ${v.flag_set}), Navigationsdienst ${v.nav_state}, Kombi-Dienst ${v.ic_state}, Wechsel verfuegbar ${v.available ? 'ja' : 'nein'}; Karte zuletzt ${where.de}`,
      `last look: code ${v.gate}${v.gate === 0 ? ' (event sent)' : ''}; sent ${v.sent}x, driver switched back ${v.override}x, errors ${v.errors}; flag ${v.flag} (set ${v.flag_set}), navigation service ${v.nav_state}, cluster service ${v.ic_state}, switch available ${v.available ? 'yes' : 'no'}; map last ${where.en}`);
    if (v.errors > 0) add('c1', T1, FAIL, numbers, L('Beim Pruefen oder Senden des Kartenwechsels trat ein Fehler auf (map_switch_errors); die Ausgabe des Radios nennt ihn einmal (journal / Konsole).', 'An error occurred while checking or sending the map switch (map_switch_errors); the radio console names it once.'));
    else if (v.sent > 0) add('c1', T1, PASS, numbers, v.gate !== 0 && why ? L(`Zuletzt gehalten durch: ${why.de}`, `Last held back by: ${why.en}`) : null);
    else if (v.gate === 0) add('c1', T1, UNKNOWN, numbers, L('Die Pruefung lief noch nicht (oder es gab kein Telefonbild).', 'The check did not run yet (or there was no phone picture).'));
    else if (v.gate === 4 || v.gate === 8) add('c1', T1, UNKNOWN, numbers, why);
    else if (why) add('c1', T1, FAIL, numbers, L(`Es wurde nie umgeschaltet. Es haelt auf: ${why.de}`, `The switch was never sent. It is held back by: ${why.en}`));
    else add('c1', T1, UNKNOWN, numbers, L(`Unbekannter Code ${v.gate}.`, `Unknown code ${v.gate}.`));
  }

  // c2: the carrier (takeover of the factory stream)
  const T2 = L('Uebernahme des Werksstroms (Traeger): Zustand, Uebernahmen, Austritte', 'Takeover of the factory stream (carrier): state, takeovers, exits');
  if (noCar) add('c2', T2, UNKNOWN, noCar);
  else {
    const c = {};
    for (const k of ['enabled', 'state', 'sessions', 'takeovers', 'retakes', 'returns', 'leaves', 'hard_exits', 'arm_fail_pmt', 'arm_fail_controller', 'arm_fail_source', 'arm_fail_key', 'arm_fail_block', 'units_out', 'key_units_out', 'out_overflow', 'sink_errors', 'sync_losses']) c[k] = car(k) || 0;
    const leaves = Object.keys(LEAVE_NAMES).filter((k) => (car(k) || 0) > 0).map((k) => ({ key: k, n: car(k) }));
    facts.carrier = { ...c, leave_reasons: Object.fromEntries(leaves.map((l) => [l.key, l.n])) };
    const stateName = CAR_STATE_NAMES[c.state] || L(String(c.state), String(c.state));
    const why = (lang) => leaves.map((l) => `${LEAVE_NAMES[l.key][lang]} ${l.n}x`).join(', ') || (lang === 'de' ? 'keine' : 'none');
    const arm = L(`Start verhindert: PMT ${c.arm_fail_pmt}, Steuerung ${c.arm_fail_controller}, Quelle ${c.arm_fail_source}, Schluesselbild ${c.arm_fail_key}, Sperrzeit ${c.arm_fail_block}`, `start prevented: PMT ${c.arm_fail_pmt}, controller ${c.arm_fail_controller}, source ${c.arm_fail_source}, key frame ${c.arm_fail_key}, block time ${c.arm_fail_block}`);
    const numbers = L(`Zustand zuletzt ${stateName.de}; Sitzungen ${c.sessions}, Uebernahmen ${c.takeovers} (davon erneut ${c.retakes}), Rueckgaben ${c.returns}, Austritte ${c.leaves} (hart ${c.hard_exits}); Gruende: ${why('de')}; Bilder ausgegeben ${c.units_out} (Schluesselbilder ${c.key_units_out})`,
      `last state ${stateName.en}; sessions ${c.sessions}, takeovers ${c.takeovers} (of them again ${c.retakes}), returns ${c.returns}, exits ${c.leaves} (hard ${c.hard_exits}); reasons: ${why('en')}; pictures out ${c.units_out} (key ${c.key_units_out})`);
    if (!c.enabled) add('c2', T2, UNKNOWN, numbers, L('Der Traeger war aus (Schalterdatei mst2-eu-carrier.off oder keine Uhr).', 'The carrier was off (switch file mst2-eu-carrier.off, or no clock).'));
    else if (c.sessions > 0 && c.takeovers === 0) add('c2', T2, FAIL, L(`${numbers.de}; ${arm.de}`, `${numbers.en}; ${arm.en}`), L('Eine Telefonsitzung lief, aber der Traeger hat den Werksstrom nie uebernommen: die Zahlen "Start verhindert" nennen den Grund.', 'A phone session ran, but the carrier never took over the factory stream: the "start prevented" numbers name the reason.'));
    else if (c.takeovers === 0) add('c2', T2, UNKNOWN, numbers, L('Keine Telefonsitzung im Lauf.', 'No phone session in the run.'));
    else if (c.hard_exits > 0) add('c2', T2, UNKNOWN, numbers, L('Es gab harte Austritte (siehe Gruende): der Traeger hat den Strom sofort dem Werkssystem zurueckgegeben.', 'There were hard exits (see the reasons): the carrier gave the stream back to the factory at once.'));
    else add('c2', T2, PASS, numbers);
  }

  // c3: does the cluster get the picture (takeover seen + time stamps against the clock)
  const T3 = L('Das Kombi bekommt das Bild (Uebernahme gesehen, Bildzeit gegen Uhr)', 'The cluster gets the picture (takeover seen, picture time against the clock)');
  if (noCar) add('c3', T3, UNKNOWN, noCar);
  else if (!has('carrier', 'pts_minus_pcr_valid')) add('c3', T3, UNKNOWN, L('dieser Lauf stammt von einer Version ohne die Zaehler pts_minus_pcr_* (ab beta.24)', 'this run comes from a version without the counters pts_minus_pcr_* (beta.24 and newer)'));
  else {
    const takeovers = car('takeovers') || 0, units = car('units_out') || 0, valid = car('pts_minus_pcr_valid') || 0;
    const last = signed(car('pts_minus_pcr_ms_abs') || 0, car('pts_minus_pcr_ms_negative')), min = signed(car('pts_minus_pcr_min_abs') || 0, car('pts_minus_pcr_min_negative')), max = signed(car('pts_minus_pcr_max_abs') || 0, car('pts_minus_pcr_max_negative'));
    const gateCode = has('hmi', 'map_switch_gate') ? hmi('map_switch_gate') : null, sent = hmi('map_switch_sent') || 0;
    const seen = takeovers > 0 && units > 0;
    // beta.25: what the PMT was patched to and the picture size the SPS of the key frame names (absent in older runs: then nothing is added)
    const patched = has('carrier', 'patch_profile_idc') ? { profile_idc: car('patch_profile_idc') || 0, compat: car('patch_compat') || 0, level: car('patch_level') || 0 } : null;
    const sps = has('carrier', 'sps_width') ? { width: car('sps_width') || 0, height: car('sps_height') || 0, unreadable: car('sps_unreadable') || 0 } : null;
    facts.cluster_picture = { takeovers, units_out: units, pts_minus_pcr_valid: valid, pts_minus_pcr_last_ms: last, pts_minus_pcr_min_ms: min, pts_minus_pcr_max_ms: max, map_switch_sent: has('hmi', 'map_switch_sent') ? sent : null, takeover_seen: seen,
      patch_profile_idc: patched ? patched.profile_idc : null, patch_compat: patched ? patched.compat : null, patch_level: patched ? patched.level : null, sps_width: sps ? sps.width : null, sps_height: sps ? sps.height : null, sps_unreadable: sps ? sps.unreadable : null };
    const profileName = patched ? ({ 66: 'Baseline', 77: 'Main', 88: 'Extended', 100: 'High', 110: 'High 10', 122: 'High 4:2:2', 244: 'High 4:4:4' }[patched.profile_idc] || '?') : '';
    const levelText = patched ? `${Math.floor(patched.level / 10)}.${patched.level % 10}` : '';
    const sizeText = (lang) => (!sps ? '' : `; ${lang === 'de' ? 'Bildgroesse aus dem SPS' : 'picture size from the SPS'} ${sps.width && sps.height ? `${sps.width} x ${sps.height}` : (lang === 'de' ? 'nicht gelesen' : 'not read')}${sps.unreadable ? (lang === 'de' ? ` (SPS nicht lesbar ${sps.unreadable}x)` : ` (SPS unreadable ${sps.unreadable}x)`) : ''}`);
    const patchText = (lang) => (!patched ? '' : `${lang === 'de' ? '; PMT gepatcht auf Profil' : '; PMT patched to profile'} ${patched.profile_idc} (${profileName}), ${lang === 'de' ? 'Stufe' : 'level'} ${levelText}${patched.profile_idc === 0 ? (lang === 'de' ? ' (noch keine Uebernahme)' : ' (no takeover yet)') : ''}${sizeText(lang)}`);
    const numbers = L(`Uebernahme ${takeovers > 0 ? 'gesehen' : 'nicht gesehen'}, Bilder im Strom ${units}; Bildzeit minus Uhr (PTS - PCR): zuletzt ${last} ms, kleinster ${min} ms, groesster ${max} ms${valid ? '' : ' (nicht gemessen)'}${patchText('de')}`,
      `takeover ${takeovers > 0 ? 'seen' : 'not seen'}, pictures in the stream ${units}; picture time minus clock (PTS - PCR): last ${last} ms, smallest ${min} ms, largest ${max} ms${valid ? '' : ' (not measured)'}${patchText('en')}`);
    if (takeovers === 0) add('c3', T3, UNKNOWN, numbers, L('Der Werksstrom wurde nie uebernommen: das Kombi bekam nie ein Telefonbild.', 'The factory stream was never taken over: the cluster never got a phone picture.'));
    else if (units === 0) add('c3', T3, FAIL, numbers, L('Uebernommen, aber kein Bild ging in den Strom: das Kombi hat nichts zu zeigen.', 'Taken over, but no picture went into the stream: the cluster has nothing to show.'));
    else if (!valid) add('c3', T3, UNKNOWN, numbers, L('Es wurde keine Bildzeit gegen die Uhr gemessen.', 'No picture time was measured against the clock.'));
    else if (min < 0) add('c3', T3, UNKNOWN, numbers, L('Die Bildzeit lag zeitweise HINTER der Uhr: das Kombi bekommt dann Bilder nach ihrer Zeit und kann sie verwerfen.', 'The picture time was behind the clock at times: the cluster then gets pictures after their time and may drop them.'));
    else if (max > 2000) add('c3', T3, UNKNOWN, numbers, L('Die Bildzeit liegt weit VOR der Uhr (mehr als 2 s): das Bild erscheint spaet.', 'The picture time is far AHEAD of the clock (more than 2 s): the picture appears late.'));
    else if (gateCode !== null && sent === 0 && gateCode !== 0) add('c3', T3, UNKNOWN, numbers, L('Der Strom traegt das Bild mit passender Zeit, aber die Karte im Kombi wurde nie umgeschaltet (siehe c1): dann zeigt das Kombi weiter die Werkskarte.', 'The stream carries the picture with a fitting time, but the map in the cluster was never switched over (see c1): the cluster then keeps showing the factory map.'));
    else add('c3', T3, PASS, numbers, L('Gesehen wird nur, dass das Bild mit passender Zeit im Strom liegt; ob das Kombi es zeigt, sieht nur ein Mensch.', 'Only the picture in the stream with a fitting time is seen here; whether the cluster shows it is seen by a person only.'));
  }

  // c4: the night hook of the CarPlay program
  const T4 = L('Nachtmodus-Haken im CarPlay-Programm (Wert aus dem /info des Radios)', 'Night hook in the CarPlay program (value from the radio\'s /info)');
  if (!run.stage.airplay) add('c4', T4, UNKNOWN, L('keine Zaehler des CarPlay-Programms im Lauf-Ordner', 'no counters of the CarPlay program in the run folder'));
  else if (!has('airplay', 'hook_night_calls')) add('c4', T4, UNKNOWN, L('dieser Lauf stammt von einer Version ohne die Zaehler hook_night_* (ab beta.23)', 'this run comes from a version without the counters hook_night_* (beta.23 and newer)'));
  else {
    const calls = air('hook_night_calls') || 0, lastValue = air('hook_night_last_value') || 0, changes = air('hook_night_changes') || 0, off = air('hook_night_switch_off_seen') || 0;
    const step = air('hook_got_step_night') || 0, value = air('hook_got_value_night') || 0, errno = air('hook_got_errno_night') || 0, kind = air('hook_got_kind_night') || 0;
    const resolve = { code: air('hook_night_resolve_code') || 0, delta: air('hook_night_resolve_delta') || 0, word0: air('hook_night_resolve_word0') || 0, word1: air('hook_night_resolve_word1') || 0 };
    const attempts = air('hook_attempts') || 0;
    facts.night_hook = { calls, last_value: lastValue, changes, switch_off_seen: off, got_step: step, got_value: value, got_errno: errno, got_kind: kind, resolve };
    const kinds = ['-', L('Platz war noch nicht gebunden', 'slot was still unresolved'), L('Platz zeigte auf die Werksfunktion', 'slot pointed to the stock function'), L('Platz war schon unser', 'slot was already ours'), L('Platz zeigte woanders in die Bibliothek', 'slot pointed elsewhere into the library')];
    const kindText = kinds[kind] || String(kind);
    const numbers = L(`Haken aufgerufen ${calls}x, letzter Wert ${lastValue ? 'Nacht' : 'Tag'}, Wechsel ${changes}, Schalter aus gesehen ${off}x; Einbau: Schritt ${step}${step ? ` (Wert 0x${value.toString(16)}, errno ${errno})` : ''}, Art ${typeof kindText === 'string' ? kindText : kindText.de}; Aufloesung: Code ${resolve.code}, Abstand ${resolve.delta}, Woerter 0x${resolve.word0.toString(16)} / 0x${resolve.word1.toString(16)}`,
      `hook called ${calls}x, last value ${lastValue ? 'night' : 'day'}, changes ${changes}, switch seen off ${off}x; install: step ${step}${step ? ` (value 0x${value.toString(16)}, errno ${errno})` : ''}, kind ${typeof kindText === 'string' ? kindText : kindText.en}; resolve: code ${resolve.code}, delta ${resolve.delta}, words 0x${resolve.word0.toString(16)} / 0x${resolve.word1.toString(16)}`);
    if (calls > 0) add('c4', T4, PASS, numbers);
    else if (attempts > 0 && step > 0) add('c4', T4, FAIL, numbers, L('Der Haken konnte nicht eingebaut werden (Schritt siehe oben: 1..3 Stub weicht ab, 4 anderer Platz, 5 unerwarteter Inhalt, 6 Schreibrecht verweigert, 7 Wert blieb nicht): der Tag/Nacht-Wert des Radios erreicht das iPhone dann nur ueber den Befehl setNightMode.', 'The hook could not be installed (step above: 1..3 stub differs, 4 other slot, 5 unexpected content, 6 write permission refused, 7 word did not stick): the radio\'s day/night value then reaches the iPhone only through the setNightMode command.'));
    else add('c4', T4, UNKNOWN, numbers, off > 0 ? L('Der Schalter /dev/shmem/mst2-eu-feat-night steht auf 0.', 'The switch /dev/shmem/mst2-eu-feat-night says 0.') : L('Der Haken wurde nie aufgerufen (kein /info mit der zweiten Anzeige im Lauf, oder der Haken sitzt nicht).', 'The hook was never called (no /info with the second display in the run, or the hook is not in place).'));
  }

  // c5: sync request of the HMI, output health, history of the access units (all new in beta.25)
  const T5 = L('Meldungen zwischen HMI und Videoteil (Sync-Anforderung, Ausgabe-Gesundheit) und Bildverlauf (Luecken-Fuellung)', 'Messages between HMI and video part (sync request, output health) and picture history (gap fill)');
  if (noCar) add('c5', T5, UNKNOWN, noCar);
  else if (!has('carrier', 'sync_req_seen')) add('c5', T5, UNKNOWN, L('dieser Lauf stammt von einer Version ohne diese Zaehler (ab beta.25)', 'this run comes from a version without these counters (beta.25 and newer)'));
  else {
    const g = {};
    for (const k of ['sync_req_seen', 'sync_req_value', 'sync_req_acted', 'sync_req_sent', 'sync_req_idle', 'sync_req_held', 'sync_req_bad', 'sync_req_missing', 'health_sat_now', 'health_sat_edges', 'health_hard_events', 'health_backlog_last', 'health_writes', 'health_write_errors',
      'gop_mapped', 'gop_map_fail', 'gop_off', 'gop_fill_events', 'gop_fill_aus', 'gop_fill_partial', 'gop_rearm_tries', 'gop_rearm_ok', 'gop_rearm_aus', 'gop_rearm_lag_max_90k']) g[k] = car(k) || 0;
    const failsOf = (p) => ['empty', 'dropped', 'sequence', 'backlog', 'carrier', 'torn', 'unavailable'].map((k) => [k, car(`gop_${p}_fail_${k}`) || 0]);
    const failText = (list) => list.filter(([, n]) => n > 0).map(([k, n]) => `${k} ${n}`).join(', ') || '-';
    const fill = failsOf('fill'), rearm = failsOf('rearm');
    const side = {};
    for (const k of ['gop_mapped', 'gop_map_fail', 'gop_off', 'gop_appended', 'gop_restarts', 'gop_resets', 'gop_broken', 'gop_skipped', 'gop_errors', 'gop_entries_max', 'gop_bytes_max']) side[k] = air(k) === undefined ? null : air(k) || 0;
    facts.messages = { ...g, gop_fill_failures: Object.fromEntries(fill), gop_rearm_failures: Object.fromEntries(rearm), phone_side: side };
    const numbers = L(`Sync-Anforderung des HMI: gesehen ${g.sync_req_seen}x (letzte Nummer ${g.sync_req_value}), beantwortet ${g.sync_req_acted}x, Schluesselbild angefordert ${g.sync_req_sent}x, zurueckgehalten ${g.sync_req_held}x; Datei ohne Zahl ${g.sync_req_bad}x; Ausgabe-Gesundheit: jetzt ${g.health_sat_now ? 'voll (sat)' : 'ok'}, Wechsel auf voll ${g.health_sat_edges}x, harte Ereignisse ${g.health_hard_events}, geschrieben ${g.health_writes}x, Schreibfehler ${g.health_write_errors}; Bildverlauf (Videoteil): ${g.gop_mapped ? 'gelesen' : 'nicht gelesen'}, Luecken gefuellt ${g.gop_fill_events}x (${g.gop_fill_aus} Bilder, teilweise ${g.gop_fill_partial}x; gescheitert: ${failText(fill)}), Neustart aus dem Verlauf ${g.gop_rearm_ok} von ${g.gop_rearm_tries} Versuchen (groesster Rueckstand ${Math.round(g.gop_rearm_lag_max_90k / 90)} ms; gescheitert: ${failText(rearm)}); Bildverlauf (Telefonseite): ${side.gop_appended === null ? 'keine Zaehler' : `${side.gop_appended} Bilder abgelegt, Neustarts ${side.gop_restarts}, Zuruecksetzen ${side.gop_resets}, abgebrochen ${side.gop_broken}, Fehler ${side.gop_errors}, groesster Stand ${side.gop_entries_max} Bilder / ${side.gop_bytes_max} Byte`}`,
      `HMI sync request: seen ${g.sync_req_seen}x (last number ${g.sync_req_value}), answered ${g.sync_req_acted}x, key frame asked for ${g.sync_req_sent}x, held back ${g.sync_req_held}x; file without a number ${g.sync_req_bad}x; output health: now ${g.health_sat_now ? 'saturated (sat)' : 'ok'}, changes to saturated ${g.health_sat_edges}x, hard events ${g.health_hard_events}, written ${g.health_writes}x, write errors ${g.health_write_errors}; picture history (video part): ${g.gop_mapped ? 'read' : 'not read'}, gaps filled ${g.gop_fill_events}x (${g.gop_fill_aus} pictures, partial ${g.gop_fill_partial}x; failed: ${failText(fill)}), restarts from the history ${g.gop_rearm_ok} of ${g.gop_rearm_tries} tries (largest lag ${Math.round(g.gop_rearm_lag_max_90k / 90)} ms; failed: ${failText(rearm)}); picture history (phone side): ${side.gop_appended === null ? 'no counters' : `${side.gop_appended} pictures stored, restarts ${side.gop_restarts}, resets ${side.gop_resets}, broken ${side.gop_broken}, errors ${side.gop_errors}, largest level ${side.gop_entries_max} pictures / ${side.gop_bytes_max} bytes`}`);
    if (g.health_write_errors > 0 && g.health_writes === 0) add('c5', T5, FAIL, numbers, L('Die Datei /dev/shmem/mst2-eu-output.health konnte nie geschrieben werden: das HMI bekommt nie ein Urteil ueber die Ausgabe.', 'The file /dev/shmem/mst2-eu-output.health could never be written: the HMI never gets a verdict on the output.'));
    else if (side.gop_errors > 0 && side.gop_appended === 0) add('c5', T5, FAIL, numbers, L('Die Telefonseite konnte den Bildverlauf nie fuehren (Fehler gezaehlt): Luecken werden nicht gefuellt, es bleibt bei der Schluesselbild-Anforderung wie vor beta.25.', 'The phone side could never keep the picture history (errors counted): gaps are not filled, it stays with the key frame request as before beta.25.'));
    else add('c5', T5, PASS, numbers, g.gop_off ? L('Der Bildverlauf war per Datei /dev/shmem/mst2-eu-gop.off ausgeschaltet.', 'The picture history was switched off by the file /dev/shmem/mst2-eu-gop.off.') : null);
  }

  // c6: what the radio told the phone about the display (instructions file), the stream ID of the second display, the key frame requests
  const T6 = L('Anzeige-Anweisung, Stream-Kennung der zweiten Anzeige und Schluesselbild-Anforderungen', 'Display instruction, stream ID of the second display and key frame requests');
  if (!run.stage.airplay) add('c6', T6, UNKNOWN, L('keine Zaehler des CarPlay-Programms im Lauf-Ordner', 'no counters of the CarPlay program in the run folder'));
  else if (!has('airplay', 'setup_alt_bad_id')) add('c6', T6, UNKNOWN, L('dieser Lauf stammt von einer Version ohne diese Zaehler (ab beta.25)', 'this run comes from a version without these counters (beta.25 and newer)'));
  else {
    const bad = air('setup_alt_bad_id') || 0, native = air('instructions_native') || 0, writes = air('instructions_writes') || 0, errors = air('instructions_errors') || 0;
    const rate = run.stage.rate ? run.stage.rate.values : null;
    const kfSent = rate && 'kf_sent' in rate ? rate.kf_sent : null, kfDeferred = rate && 'kf_deferred' in rate ? rate.kf_deferred : null;
    facts.display = { setup_alt_bad_id: bad, instructions_native: native, instructions_writes: writes, instructions_errors: errors, kf_sent: kfSent, kf_deferred: kfDeferred };
    const numbers = L(`Stream-Kennung unbrauchbar (0 oder nicht lesbar) ${bad}x; Datei mst2-eu-instructions: ${native ? 'native (Kartenform)' : 'carplay'}, geschrieben ${writes}x, Fehler ${errors}; Schluesselbild-Anforderungen ${kfSent === null ? '-' : kfSent}, davon zurueckgestellt ${kfDeferred === null ? '-' : kfDeferred}`,
      `stream ID unusable (0 or unreadable) ${bad}x; file mst2-eu-instructions: ${native ? 'native (map form)' : 'carplay'}, written ${writes}x, errors ${errors}; key frame requests ${kfSent === null ? '-' : kfSent}, of them deferred ${kfDeferred === null ? '-' : kfDeferred}`);
    if (bad > 0) add('c6', T6, FAIL, numbers, L('Das SETUP des iPhones enthielt den Strom 111, aber seine streamConnectionID fehlte oder war 0: der Strom wurde nicht benutzt, das Radio antwortete wie ab Werk (ein Ereignis nennt es).', 'The iPhone\'s SETUP held stream 111, but its streamConnectionID was missing or 0: the stream was not used, the radio answered as stock (an event names it).'));
    else if (errors > 0 && writes === 0) add('c6', T6, UNKNOWN, numbers, L('Die Datei /dev/shmem/mst2-eu-instructions konnte nicht geschrieben werden (nur eine Auskunft fuer das HMI, kein Einfluss auf das Bild).', 'The file /dev/shmem/mst2-eu-instructions could not be written (information for the HMI only, no influence on the picture).'));
    else add('c6', T6, PASS, numbers);
  }

  // c7: the HMI shell (beta.25): who owns the cluster map, the proxies around the navigation and CarPlay services, the recovery, the video lease, and the chain of the keepalive sign of life
  const T7 = L('HMI-Huelle: Kartenbesitzer, Huellen um Navigation und CarPlay, Wiederherstellung, Bild-Lease', 'HMI shell: map owner, proxies around navigation and CarPlay, recovery, video lease');
  if (!run.stage.hmi) add('c7', T7, UNKNOWN, L('keine Zaehler des HMI im Lauf-Ordner: die Datei /dev/shmem/mst2-eu-stage-hmi.txt (im Lauf-Ordner hook_mst2-eu-stage-hmi.txt) fehlt. Entweder lief das HMI-Bundle nicht (nicht geladen oder abgestuerzt), oder der Logger kopiert die Datei nicht mit', 'no HMI counters in the run folder: the file /dev/shmem/mst2-eu-stage-hmi.txt (hook_mst2-eu-stage-hmi.txt in the run folder) is missing. Either the HMI bundle did not run (not loaded or crashed), or the logger does not copy the file'));
  else {
    const h = {
      map_owner_mode: hmi('map_owner_mode') || 0, map_owner_hidden_now: hmi('map_owner_hidden_now') || 0, map_owner_masked: hmi('map_owner_masked') || 0, map_owner_passed: hmi('map_owner_passed') || 0,
      map_owner_acks: hmi('map_owner_acks') || 0, map_owner_errors: hmi('map_owner_errors') || 0, map_owner_fallbacks: hmi('map_owner_fallbacks') || 0, map_owner_restores: hmi('map_owner_restores') || 0,
      nav_proxy_state: hmi('nav_proxy_state') || 0, nav_proxy_installs: hmi('nav_proxy_installs') || 0, nav_proxy_errors: hmi('nav_proxy_errors') || 0, nav_proxy_notifies: hmi('nav_proxy_notifies') || 0, nav_proxy_repairs: hmi('nav_proxy_repairs') || 0,
      cp_proxy_state: hmi('cp_proxy_state') || 0, cp_proxy_installs: hmi('cp_proxy_installs') || 0, cp_proxy_errors: hmi('cp_proxy_errors') || 0, cp_proxy_notifies: hmi('cp_proxy_notifies') || 0, cp_proxy_suppressed: hmi('cp_proxy_suppressed') || 0, cp_proxy_repairs: hmi('cp_proxy_repairs') || 0,
      cp_connected_state: hmi('cp_connected_state') || 0,
      recovery_state: hmi('recovery_state') || 0, recovery_errors: hmi('recovery_errors') || 0, recovery_rate_seen: hmi('recovery_rate_seen') || 0, recovery_cycles: hmi('recovery_cycles') || 0, recovery_takeovers: hmi('recovery_takeovers') || 0,
      recovery_reenables: hmi('recovery_reenables') || 0, recovery_sync_requests: hmi('recovery_sync_requests') || 0, recovery_unavailable: hmi('recovery_unavailable') || 0, recovery_gfx_state: hmi('recovery_gfx_state') || 0,
      recovery_data_rate: hmi('recovery_data_rate') || 0, recovery_sync_stuck_cycles: hmi('recovery_sync_stuck_cycles') || 0, recovery_stop_restores: hmi('recovery_stop_restores') || 0, recovery_carrier_episodes: hmi('recovery_carrier_episodes') || 0,
      recovery_sync_immediate: hmi('recovery_sync_immediate') || 0, recovery_immediate_ticks: hmi('recovery_immediate_ticks') || 0,
      video_active_now: hmi('video_active_now') || 0, video_stale_resets: hmi('video_stale_resets') || 0, video_lease_extended: hmi('video_lease_extended') || 0, video_released_disconnected: hmi('video_released_disconnected') || 0,
      video_keepalive_bits: hmi('video_keepalive_bits') || 0, carrier_mode_now: hmi('carrier_mode_now') || 0, carrier_alive_now: hmi('carrier_alive_now') || 0,
    };
    // the chain of the sign of life of a standing picture: the phone side counts keepalive packets, the video part sees the counter move, the HMI reads the bits
    const chain7 = {
      keepalive_seen: has('airplay', 'keepalive_seen') ? air('keepalive_seen') || 0 : null, keepalive_flag_writes: has('airplay', 'keepalive_flag_writes') ? air('keepalive_flag_writes') || 0 : null,
      keepalive_bits_seen: has('carrier', 'keepalive_bits_seen') ? car('keepalive_bits_seen') || 0 : null, alive_notes: has('carrier', 'alive_notes') ? car('alive_notes') || 0 : null,
    };
    const owner = h.map_owner_mode === 1 ? L('DSI-Weg laeuft', 'DSI path runs') : h.map_owner_mode === 2 ? L('Rueckfall auf die Ereignisse des Radios', 'fallback to the radio\'s events') : L('inaktiv', 'idle');
    const connected = [L('unbekannt', 'unknown'), L('nicht verbunden', 'not connected'), L('verbunden', 'connected')][h.cp_connected_state] || L(String(h.cp_connected_state), String(h.cp_connected_state));
    facts.hmi_shell = { ...h, ...chain7 };
    const chainText = (lang) => (chain7.keepalive_seen === null && chain7.keepalive_bits_seen === null ? '' : lang === 'de'
      ? `; Lebenszeichen-Kette: Telefonseite zaehlte ${chain7.keepalive_seen === null ? '-' : chain7.keepalive_seen} Keepalive-Pakete (in den Slot geschrieben ${chain7.keepalive_flag_writes === null ? '-' : chain7.keepalive_flag_writes}), Videoteil sah ${chain7.keepalive_bits_seen === null ? '-' : chain7.keepalive_bits_seen} Zaehleraenderungen (dem Traeger gemeldet ${chain7.alive_notes === null ? '-' : chain7.alive_notes}x), das HMI las ${h.video_keepalive_bits}x geaenderte Zaehlerbits`
      : `; sign-of-life chain: the phone side counted ${chain7.keepalive_seen === null ? '-' : chain7.keepalive_seen} keepalive packets (written to the slot ${chain7.keepalive_flag_writes === null ? '-' : chain7.keepalive_flag_writes}), the video part saw ${chain7.keepalive_bits_seen === null ? '-' : chain7.keepalive_bits_seen} counter changes (told to the carrier ${chain7.alive_notes === null ? '-' : chain7.alive_notes}x), the HMI read changed counter bits ${h.video_keepalive_bits}x`);
    const numbers = L(`Kartenbesitzer: Modus ${h.map_owner_mode} (${owner.de}), Karte jetzt ${h.map_owner_hidden_now ? 'ausgeblendet' : 'sichtbar'}, ausgeblendet ${h.map_owner_masked}x, durchgelassen ${h.map_owner_passed}x, bestaetigt ${h.map_owner_acks}x, Rueckfaelle ${h.map_owner_fallbacks}, wiederhergestellt ${h.map_owner_restores}x, Fehler ${h.map_owner_errors}; `
      + `Huelle Navigationsdienst: Zustand ${h.nav_proxy_state}, eingebaut ${h.nav_proxy_installs}x, repariert ${h.nav_proxy_repairs}x, Meldungen ${h.nav_proxy_notifies}, Fehler ${h.nav_proxy_errors}; `
      + `Huelle CarPlay-Dienst: Zustand ${h.cp_proxy_state}, eingebaut ${h.cp_proxy_installs}x, repariert ${h.cp_proxy_repairs}x, Meldungen ${h.cp_proxy_notifies}, unterdrueckt ${h.cp_proxy_suppressed}, Fehler ${h.cp_proxy_errors}; CarPlay laut HMI ${h.cp_connected_state} (${connected.de}); `
      + `Wiederherstellung: Zustand ${h.recovery_state}, Zyklen ${h.recovery_cycles}, Uebernahmen ${h.recovery_takeovers}, wieder eingeschaltet ${h.recovery_reenables}, Sync-Anforderungen ${h.recovery_sync_requests} (sofort ${h.recovery_sync_immediate}, Takte ${h.recovery_immediate_ticks}, haengend ${h.recovery_sync_stuck_cycles}), Traeger-Episoden ${h.recovery_carrier_episodes}, Stop-Wiederherstellungen ${h.recovery_stop_restores}, Rate gesehen ${h.recovery_rate_seen} (Datenrate ${h.recovery_data_rate}), Grafikzustand ${h.recovery_gfx_state}, nicht verfuegbar ${h.recovery_unavailable}, Fehler ${h.recovery_errors}; `
      + `Bild-Lease: Bild jetzt ${h.video_active_now ? 'aktiv' : 'nicht aktiv'}, Traeger ${h.carrier_mode_now ? 'in Sitzung' : 'ohne Sitzung'} und ${h.carrier_alive_now ? 'lebendig' : 'nicht lebendig'}, verlaengert ${h.video_lease_extended}x, frei gegeben bei Trennung ${h.video_released_disconnected}x, Zuruecksetzen wegen Stille ${h.video_stale_resets}x`
      + chainText('de'),
    `map owner: mode ${h.map_owner_mode} (${owner.en}), map now ${h.map_owner_hidden_now ? 'hidden' : 'visible'}, masked ${h.map_owner_masked}x, passed ${h.map_owner_passed}x, acknowledged ${h.map_owner_acks}x, fallbacks ${h.map_owner_fallbacks}, restored ${h.map_owner_restores}x, errors ${h.map_owner_errors}; `
      + `navigation service proxy: state ${h.nav_proxy_state}, installed ${h.nav_proxy_installs}x, repaired ${h.nav_proxy_repairs}x, notifications ${h.nav_proxy_notifies}, errors ${h.nav_proxy_errors}; `
      + `CarPlay service proxy: state ${h.cp_proxy_state}, installed ${h.cp_proxy_installs}x, repaired ${h.cp_proxy_repairs}x, notifications ${h.cp_proxy_notifies}, suppressed ${h.cp_proxy_suppressed}, errors ${h.cp_proxy_errors}; CarPlay according to the HMI ${h.cp_connected_state} (${connected.en}); `
      + `recovery: state ${h.recovery_state}, cycles ${h.recovery_cycles}, takeovers ${h.recovery_takeovers}, re-enabled ${h.recovery_reenables}, sync requests ${h.recovery_sync_requests} (immediate ${h.recovery_sync_immediate}, ticks ${h.recovery_immediate_ticks}, stuck ${h.recovery_sync_stuck_cycles}), carrier episodes ${h.recovery_carrier_episodes}, stop restores ${h.recovery_stop_restores}, rate seen ${h.recovery_rate_seen} (data rate ${h.recovery_data_rate}), graphics state ${h.recovery_gfx_state}, unavailable ${h.recovery_unavailable}, errors ${h.recovery_errors}; `
      + `video lease: picture now ${h.video_active_now ? 'active' : 'not active'}, carrier ${h.carrier_mode_now ? 'in a session' : 'without a session'} and ${h.carrier_alive_now ? 'alive' : 'not alive'}, extended ${h.video_lease_extended}x, released on disconnect ${h.video_released_disconnected}x, reset for silence ${h.video_stale_resets}x`
      + chainText('en'));
    if (h.nav_proxy_errors > 0 && h.nav_proxy_installs === 0) add('c7', T7, FAIL, numbers, L('Die Huelle (Proxy) um den Navigationsdienst konnte nie eingebaut werden (nav_proxy_errors > 0, nav_proxy_installs = 0): alles, was das HMI ueber diese Huelle steuern soll, bleibt wirkungslos. Das Radio nennt den Fehler einmal (journal / Konsole).', 'The proxy around the navigation service could never be installed (nav_proxy_errors > 0, nav_proxy_installs = 0): everything the HMI is meant to steer through it stays without effect. The radio console names the error once.'));
    else if (h.map_owner_errors > 0) add('c7', T7, FAIL, numbers, L('Der Kartenbesitzer des HMI (Ausblenden der Werkskarte im Kombi) meldete Fehler (map_owner_errors > 0): die Werkskarte kann dann hinter oder neben dem Telefonbild sichtbar bleiben. Modus 2 heisst, dass es auf die Ereignisse des Radios zurueckgefallen ist.', 'The HMI\'s map owner (hiding the factory map in the cluster) reported errors (map_owner_errors > 0): the factory map may then stay visible behind or beside the phone picture. Mode 2 means it fell back to the radio\'s events.'));
    else if (h.video_stale_resets > 0 && h.carrier_alive_now === 1) add('c7', T7, FAIL, numbers, L('Das HMI hat das Bild wegen Stille zurueckgesetzt (video_stale_resets > 0), obwohl der Traeger lebt (carrier_alive_now = 1): das Bild wird ein- und ausgeschaltet (Flattern). Bei einer stehenden Karte schickt das Telefon nur Keepalive-Pakete; zaehlen die Zaehlerbits im Slot nicht mit (video_keepalive_bits bleibt 0), liest das HMI das als Stille.', 'The HMI reset the picture for silence (video_stale_resets > 0) although the carrier is alive (carrier_alive_now = 1): the picture is switched on and off (flapping). With a map that stands still the phone sends only keepalive packets; if the counter bits in the slot do not count (video_keepalive_bits stays 0), the HMI reads that as silence.'));
    else if (!has('hmi', 'map_owner_mode')) add('c7', T7, UNKNOWN, numbers, L('dieser Lauf stammt von einer Version ohne die Zaehler map_owner_* (ab beta.25): die Pruefung der Huelle ist nur teilweise moeglich.', 'this run comes from a version without the counters map_owner_* (beta.25 and newer): the check of the shell is only partly possible.'));
    else add('c7', T7, PASS, numbers, h.cp_connected_state !== 2 && (h.video_active_now > 0 || (hmi('video_header_ok') || 0) > 0) ? L('Hinweis: Ein Telefonbild lief, aber cp_connected_state steht nicht auf 2 (verbunden). Bleibt er dauerhaft auf 0 oder 1, obwohl das iPhone verbunden war, ist die Abfrage isCarPlayActive des Radios unzuverlaessig; das HMI darf sich dann nicht darauf verlassen.', 'Note: a phone picture ran, but cp_connected_state is not 2 (connected). If it stays at 0 or 1 although the iPhone was connected, the radio\'s isCarPlayActive query is unreliable; the HMI must not rely on it then.') : null);
  }

  return { steps: x, facts };
}

// ---------------------------------------------------------------- the arrows (steps f1..f12, beta.25)

/*
 * Section "Pfeile" / "arrows": the native cluster arrows (stock interface ASLNavBAPAPI), from the 0x5200 request to the photo of the cluster.
 *   f1..f4  follow the data path; each needs the one before (after the first FAIL the rest of f1..f4 is SKIP).
 *   f5..f12 do not depend on each other: a FAIL in one of them hides nothing in the others.
 * A step is UNKNOWN as soon as a counter it needs is missing: runs of older versions (no rx_*, no rgisend part, no arrows_sent, no traces)
 * never give a FAIL here and never throw. f6 (lanes), f10 (withdrawals) and f11 (the cluster itself) are never FAIL because of missing data;
 * f11 is always UNKNOWN (a person looks at the cluster).
 * Only NUMBERS are read from the two traces. A trace line that does not match the fixed format is counted and never printed.
 */

const ROUTE_STATE_NAMES = [
  L('0 keine Route', '0 no route'), L('1 Route gesetzt', '1 route set'), L('2 angekommen', '2 arrived'), L('3 laedt', '3 loading'),
  L('4 ortet', '4 locating'), L('5 berechnet neu', '5 rerouting'), L('6 zur Route fahren', '6 proceed to route'),
];
const RELAY_HIDE_MS = 45000;        // DCC_HIDE_MS (native/rgi/include/dcc_hold.h): the relay hides the arrow when the phone was silent longer
const STATE_SEQ_MAX = 166666666;    // a leading 1 and eight digits of 6: the largest value of state_seq
const PHOTO_WINDOW_S = 90;          // f11: lines of the HMI trace this far (seconds) from the middle of the photo minute
const PHOTO_LINES = 12;             // f11: at most this many lines are printed
const ETA_TOLERANCE_MIN = 1;        // f12: the arrival minute of the trace may differ this much from the photo
const MIN_PLAUSIBLE_YEAR = 2020;    // an older year on the radio clock (the radio starts at 2015 without a time source) cannot be matched to a photo

/** state_seq of the relay: a leading 1, then one digit (0..6) per change of the route state, newest last, at most the last 8; null when it cannot be read */
function decodeStateSeq(value) {
  if (value === undefined) return null;
  if (value === 0) return { raw: 0, states: [] };
  if (!Number.isInteger(value) || value < 10 || value > STATE_SEQ_MAX) return null;
  const text = String(value);
  if (text[0] !== '1' || /[789]/.test(text.slice(1))) return null;
  return { raw: value, states: [...text.slice(1)].map(Number) };
}

/** "HHMM" or "HH:MM" -> minutes of the day, or null */
function parseHHMM(text) {
  const m = /^(\d{2}):?(\d{2})$/.exec(String(text === undefined || text === null ? '' : text).trim());
  if (!m || Number(m[1]) > 23 || Number(m[2]) > 59) return null;
  return Number(m[1]) * 60 + Number(m[2]);
}
const hhmm = (minutes) => `${String(Math.floor(minutes / 60) % 24).padStart(2, '0')}:${String(minutes % 60).padStart(2, '0')}`;
const circular = (a, b, modulus) => { const d = Math.abs(a - b) % modulus; return Math.min(d, modulus - d); };

/** The year of the logger date (line 2 of herzschlag.txt, "Sun Feb 01 07:05:52 UTC 2015"), or null */
function radioYear(text) {
  if (typeof text !== 'string') return null;
  const line = text.split(/\r?\n/)[1] || '';
  const m = /\b((?:19|20)\d\d)\b\s*$/.exec(line.trim()) || /\b((?:19|20)\d\d)\b/.exec(line);
  return m ? Number(m[1]) : null;
}

/**
 * /dev/shmem/mst2-eu-hmi.trace (HmiTrace.java): "S z=<minutes>" once per start of the bundle, "R" after the file was emptied, otherwise
 * "c=HHMMSS main= dir= dist= bar= rtt= dest= ln= why=". Lines of any other shape are only counted.
 */
function parseHmiTrace(text) {
  if (typeof text !== 'string') return null;
  const out = { lines: [], zone: null, starts: 0, resets: 0, unreadable: 0 };
  for (const raw of text.split(/\r?\n/)) {
    if (!raw.trim()) continue;
    let m = /^S z=(-?\d+)$/.exec(raw);
    if (m) { out.zone = Number(m[1]); out.starts++; continue; }
    if (raw === 'R') { out.resets++; continue; }
    m = /^c=(\d{6}) main=(-?\d+) dir=(-?\d+) dist=(-?\d+) bar=(-?\d+) rtt=(-?\d+) dest=(-?\d+) ln=(-?\d+) why=([a-z0-9:]+)$/.exec(raw);
    if (!m) { out.unreadable++; continue; }
    const hh = Number(m[1].slice(0, 2)), mm = Number(m[1].slice(2, 4)), ss = Number(m[1].slice(4, 6));
    if (hh > 23 || mm > 59 || ss > 59) { out.unreadable++; continue; }
    out.lines.push({ c: m[1], sec: hh * 3600 + mm * 60 + ss, main: Number(m[2]), dir: Number(m[3]), dist: Number(m[4]), bar: Number(m[5]), rtt: Number(m[6]), dest: Number(m[7]), ln: Number(m[8]), why: m[9], text: raw });
  }
  return out;
}

/**
 * /dev/shmem/mst2-eu-rgi.trace (dcc_trace.h): "t=<ms> m=<5201|5202|5204|E> s= i= ty= an= d= st= r= D= ln= tl=<a>,<b> a=<0|1>[ e=<code> v=<n>]" and the reset lines
 * "R t=<ms> k=<0|1> n=<clears> c=<radio ms>". Only the numbers are kept.
 */
function parseRgiTrace(text) {
  if (typeof text !== 'string') return null;
  const out = { lines: [], starts: 0, clears: 0, unreadable: 0, events: {}, messages: {} };
  for (const raw of text.split(/\r?\n/)) {
    if (!raw.trim()) continue;
    if (raw[0] === 'R') {
      const r = /^R t=(\d+) k=([01]) n=(\d+) c=(\d+)$/.exec(raw);
      if (!r) { out.unreadable++; continue; }
      if (r[2] === '0') out.starts++; else out.clears++;
      continue;
    }
    const line = {};
    let ok = true;
    for (const word of raw.split(' ')) {
      const w = /^(t|m|s|i|ty|an|d|st|r|D|ln|tl|a|e|v)=(-?\d+(?:,\d+)?|[0-9A-F]{4}|E)$/.exec(word);
      if (!w) { ok = false; break; }
      line[w[1]] = w[2];
    }
    if (!ok || line.t === undefined || line.m === undefined) { out.unreadable++; continue; }
    line.t = Number(line.t);
    out.lines.push(line);
    if (line.m === 'E') { const code = Number(line.e); out.events[code] = (out.events[code] || 0) + 1; }
    else out.messages[line.m] = (out.messages[line.m] || 0) + 1;
  }
  return out;
}

/** Name of an event code of the relay trace, in German and English */
const RGI_EVENT_NAMES = {
  1: L('versteckt (Stille)', 'hidden (silence)'), 2: L('Zustand 0 beendete die Fuehrung', 'state 0 ended the guidance'), 3: L('Cache vergessen', 'cache forgotten'),
  4: L('neue Route erkannt', 'new route recognised'), 5: L('neue Sitzung', 'new session'), 6: L('erste Ortsmeldung der Sitzung', 'first location of the session'),
  7: L('Schalter AUS', 'switch OFF'), 8: L('Schalter EIN', 'switch ON'),
};

/** The lines of the HMI trace near a photo (minutes of the day): the closest ones, in file order */
function linesNearPhoto(trace, photoMinute) {
  if (!trace || photoMinute === null) return [];
  const middle = photoMinute * 60 + 30;
  const near = trace.lines.map((line, index) => ({ line, index, away: circular(line.sec, middle, 86400) })).filter((x) => x.away <= PHOTO_WINDOW_S);
  near.sort((a, b) => a.away - b.away || a.index - b.index);
  return near.slice(0, PHOTO_LINES).sort((a, b) => a.index - b.index).map((x) => x.line);
}

function evaluateArrows(run, options = {}) {
  const x = [];
  const add = (id, title, state, evidence, hint) => {
    const ev = evidence || L('', '');
    if (hint && state !== FAIL) x.push({ group: 'F', id, title, state, evidence: L(ev.de ? `${ev.de}. ${hint.de}` : hint.de, ev.en ? `${ev.en}. ${hint.en}` : hint.en), hint: null });
    else x.push({ group: 'F', id, title, state, evidence: ev, hint: hint || null });
  };
  // a counter that is not there is NOT zero: val() would say 0 for a missing key of a present file, so presence is asked first
  const has = (part, key) => !!(run.stage[part] && key in run.stage[part].values);
  const g = (part, key) => (has(part, key) ? run.stage[part].values[key] : undefined);
  const rgi = (k) => g('rgi', k), snd = (k) => g('rgisend', k), hmi = (k) => g('hmi', k);
  const n = (v) => (v === undefined ? '-' : String(v));
  const nn = (v) => (v === undefined ? null : v);      // for the facts (JSON): a missing counter is null, never 0
  const noStage = !run.hasStage;
  const facts = {};

  const relayNew = has('rgi', 'rx_5201') && has('rgi', 'rx_5202') && has('rgi', 'rx_5204');
  const rx = relayNew ? rgi('rx_5201') + rgi('rx_5202') + rgi('rx_5204') : undefined;
  const senderNew = has('rgisend', 'tx_5200_total');
  const hmiNew = has('hmi', 'arrows_sent');
  const seq = relayNew && has('rgi', 'state_seq') ? decodeStateSeq(rgi('state_seq')) : null;
  const seqText = (lang) => (seq === null ? (lang === 'de' ? 'nicht lesbar' : 'not readable') : seq.states.length ? seq.states.map((s) => ROUTE_STATE_NAMES[s][lang]).join(' -> ') : (lang === 'de' ? 'noch kein Wechsel' : 'no change yet'));
  const sentEvents = eventsOf(run, 'rgisend', 'start request sent to the phone');
  const hmiTrace = run.hmiTrace || null, rgiTrace = run.rgiTrace || null;
  const clockWrong = run.radioYear !== null && run.radioYear !== undefined && run.radioYear < MIN_PLAUSIBLE_YEAR;
  const clockOk = run.radioYear === null || run.radioYear === undefined ? null : !clockWrong;
  const switchFile = run.featArrows === null || run.featArrows === undefined ? null : run.featArrows;      // first character of the card copy of the arrow switch file
  const photoMinute = options.fotoZeit === undefined || options.fotoZeit === null ? null : parseHHMM(options.fotoZeit);
  const etaMinute = options.fotoEta === undefined || options.fotoEta === null ? null : parseHHMM(options.fotoEta);

  facts.sender = senderNew ? { total: snd('tx_5200_total'), in_session: nn(snd('tx_5200_in_session')), failed: nn(snd('tx_5200_failed')), sessions_seen: nn(snd('sessions_seen')), wait_loc_active: nn(snd('wait_loc_active')), loc_fallback_used: nn(snd('loc_fallback_used')), switch_off_active: nn(snd('switch_off_active')), switch_changes: nn(snd('switch_changes')) } : null;
  facts.relay = relayNew ? { rx_5201: rgi('rx_5201'), rx_5202: rgi('rx_5202'), rx_5204: rgi('rx_5204'), applied: nn(rgi('route_messages_applied')), not_applied: nn(rgi('route_messages_not_applied')), hidden_by_silence: nn(rgi('hidden_by_silence')), max_gap_5201_ms: nn(rgi('max_gap_5201_ms')), switch_off_active: nn(rgi('switch_off_active')), switch_changes: nn(rgi('switch_changes')), marker_write_failed: nn(rgi('marker_write_failed')), trace_clears: nn(rgi('trace_clears')), state_seq: seq ? { value: seq.raw, states: seq.states } : null } : null;
  facts.hmi = hmiNew ? { arrows_sent: hmi('arrows_sent'), publish_ok: nn(hmi('publish_ok')), publish_errors: nn(hmi('publish_errors')), switch_off_active: nn(hmi('switch_off_active')), hmi_trace_lines: nn(hmi('hmi_trace_lines')), hmi_trace_resets: nn(hmi('hmi_trace_resets')), hmi_trace_errors: nn(hmi('hmi_trace_errors')) } : null;
  facts.clock = { year: run.radioYear === undefined ? null : run.radioYear, wrong: clockWrong, zone_minutes: hmiTrace ? hmiTrace.zone : null };
  facts.traces = { hmi: hmiTrace ? { lines: hmiTrace.lines.length, resets: hmiTrace.resets, starts: hmiTrace.starts, unreadable: hmiTrace.unreadable } : null, rgi: rgiTrace ? { lines: rgiTrace.lines.length, starts: rgiTrace.starts, clears: rgiTrace.clears, unreadable: rgiTrace.unreadable, events: rgiTrace.events } : null };

  // What the relay and the HMI say about their own switch, markers and traces (counters of beta.25; a counter that is missing shows as "-", never as 0).
  // They explain gaps and odd reasons in the other steps; none of them turns a step red by itself.
  const both = (a, b) => (a && b ? L(`${a.de} ${b.de}`, `${a.en} ${b.en}`) : a || b || null);
  const relayOps = relayNew ? L(`Schalter AUS ${n(rgi('switch_off_active'))}, Wechsel ${n(rgi('switch_changes'))}; Marken nicht geschrieben (marker_write_failed) ${n(rgi('marker_write_failed'))}x; Spur des Relais bei 16 KiB geleert (trace_clears) ${n(rgi('trace_clears'))}x`,
    `switch OFF ${n(rgi('switch_off_active'))}, changes ${n(rgi('switch_changes'))}; markers not written (marker_write_failed) ${n(rgi('marker_write_failed'))}x; relay trace emptied at 16 KiB (trace_clears) ${n(rgi('trace_clears'))}x`) : null;
  const relayNotes = () => {
    const de = [], en = [];
    if ((rgi('marker_write_failed') || 0) > 0) {
      de.push('Mindestens eine Marke (gesehen, Ortsmeldung, Sitzung) liess sich nicht schreiben (marker_write_failed): das Relais wiederholt das Schreiben im Leerlauf etwa alle 0,8 s, bis dahin liest der Sender den alten Wert. Die Ursache ist nicht belegt.');
      en.push('At least one marker (seen, location, session) could not be written (marker_write_failed): the relay repeats the write in idle about every 0.8 s, until then the sender reads the old value. The cause is not proven.');
    }
    if ((rgi('trace_clears') || 0) > 0) {
      de.push('Die Spur des Relais wurde geleert (trace_clears): aeltere Zeilen fehlen in der Kopie, das Fehlen einer Zeile beweist nichts.');
      en.push('The relay trace was emptied (trace_clears): older lines are missing in the copy, a missing line proves nothing.');
    }
    return de.length ? L(de.join(' '), en.join(' ')) : null;
  };

  // ---- f1: the component is offered to the phone
  const T1 = L('Das Radio bietet dem Telefon die Zielfuehrung an (iAP2-Komponente)', 'The radio offers route guidance to the phone (iAP2 component)');
  if (eventsOf(run, 'ipod', 'route guidance component offered').length) add('f1', T1, PASS, L('mm-ipod hat die Komponente angeboten', 'mm-ipod offered the component'));
  else if (eventsOf(run, 'ipod', 'omitted').length) {
    const text = eventsOf(run, 'ipod', 'omitted')[0].text;
    add('f1', T1, FAIL, L(text, text), L('Die Komponente wurde ausgelassen (Notfalldatei, oder das Telefon hat eine Anmeldung abgelehnt): ohne sie sendet das Telefon keine Zielfuehrung.', 'The component was omitted (kill switch, or the phone rejected an identification): without it the phone sends no route guidance.'));
  } else add('f1', T1, UNKNOWN, noStage ? L('keine Zaehler und Ereignisse im Lauf-Ordner', 'no counters and events in the run folder') : L('kein Ereignis dazu', 'no event for it'));

  // ---- f2: the start request 0x5200 is sent
  const T2 = L('Das Radio sendet die Startanfrage 0x5200', 'The radio sends the start request 0x5200');
  const switchOffRun = (senderNew && snd('switch_off_active') === 1) || switchFile === '0';
  if (!senderNew) {
    add('f2', T2, UNKNOWN, L(`keine Zaehler des Senders (hook_mst2-eu-stage-rgisend.txt): ein Lauf einer aelteren Version, oder der Sender lief nicht${sentEvents.length ? `; das Ereignis "gesendet" gibt es (Versuch ${n(sentEvents[0].number)})` : ''}`,
      `no counters of the sender (hook_mst2-eu-stage-rgisend.txt): a run of an older version, or the sender did not run${sentEvents.length ? `; the event "sent" exists (attempt ${n(sentEvents[0].number)})` : ''}`));
  } else {
    const numbers = L(`gesendet insgesamt ${snd('tx_5200_total')}, in dieser Sitzung ${n(snd('tx_5200_in_session'))}, Fehlversuche ${n(snd('tx_5200_failed'))}; Sitzungen bemerkt ${n(snd('sessions_seen'))} (Sitzung ${n(snd('session_no'))}); wartet auf die Ortsmeldung jetzt ${n(snd('wait_loc_active'))}, Rueckfall nach der Wartezeit ${n(snd('loc_fallback_used'))}x, zuletzt gewartet ${n(snd('loc_wait_last_ms'))} ms; Schalter AUS ${n(snd('switch_off_active'))}, Wechsel ${n(snd('switch_changes'))}${switchFile === '0' ? '; die Schalterdatei der Karte beginnt mit 0 (AUS)' : ''}`,
      `sent in total ${snd('tx_5200_total')}, in this session ${n(snd('tx_5200_in_session'))}, failed tries ${n(snd('tx_5200_failed'))}; sessions noticed ${n(snd('sessions_seen'))} (session ${n(snd('session_no'))}); waiting for the location now ${n(snd('wait_loc_active'))}, fallback after the wait ${n(snd('loc_fallback_used'))}x, last waited ${n(snd('loc_wait_last_ms'))} ms; switch OFF ${n(snd('switch_off_active'))}, changes ${n(snd('switch_changes'))}${switchFile === '0' ? '; the card copy of the switch file begins with 0 (OFF)' : ''}`);
    if (snd('tx_5200_total') > 0) add('f2', T2, PASS, numbers);
    else if (switchOffRun) add('f2', T2, FAIL, numbers, L('Der Schalter der Pfeile steht auf AUS (Datei /dev/shmem/mst2-eu-feat-arrows beginnt mit 0): dann wird nichts gesendet. Das ist Absicht des Schalters, kein Fehler des Senders.', 'The arrow switch is OFF (file /dev/shmem/mst2-eu-feat-arrows begins with 0): nothing is sent then. That is what the switch is for, not a fault of the sender.'));
    else if (run.seconds !== undefined && run.seconds < 60) add('f2', T2, UNKNOWN, numbers, L('Der Lauf war kuerzer als 60 s: der Sender wartet bis zu 20 s auf die Ortsmeldung des Radios, bevor er fragt.', 'The run was shorter than 60 s: the sender waits up to 20 s for the radio\'s location message before it asks.'));
    else add('f2', T2, FAIL, numbers,
      snd('wait_loc_active') === 1 ? L('Der Sender wartet noch auf die Ortsmeldung des Radios (sie kommt aus dem iAP2-Protokoll; nach 20 s fragt er trotzdem). Steht das lange so, liest er den Marker mst2-eu-rgi-loc nicht oder der Sitzungswechsel wurde nicht bemerkt.', 'The sender is still waiting for the radio\'s location message (it comes from the iAP2 log; after 20 s it asks anyway). If that lasts, it does not read the marker mst2-eu-rgi-loc or did not notice the session change.')
        : snd('tx_5200_failed') > 0 ? L('Das Senden scheiterte (iap2_connect oder Rohversand): die Ereignisse der Gruppe rgisend nennen den Versuch.', 'Sending failed (iap2_connect or raw send): the events of the group rgisend name the attempt.')
          : L('Kein Sendeversuch und kein Fehler gezaehlt: der Sender wurde nicht freigegeben. Er braucht den Marker mst2-eu-rgi-ready = offered (die Komponente wurde angeboten, siehe f1) und die Freigabe mst2-eu-rgi-send = 1; die Datei mst2-eu-rgi-nosend sperrt ihn.', 'No attempt and no failure counted: the sender was not released. It needs the marker mst2-eu-rgi-ready = offered (the component was offered, see f1) and the permit mst2-eu-rgi-send = 1; the file mst2-eu-rgi-nosend blocks it.'));
  }

  // ---- f3: the iPhone answers
  const T3 = L('Das iPhone antwortet mit Zielfuehrungsmeldungen (0x5201 / 0x5202 / 0x5204)', 'The iPhone answers with route guidance messages (0x5201 / 0x5202 / 0x5204)');
  if (!relayNew) add('f3', T3, UNKNOWN, L('keine Zaehler rx_5201 / rx_5202 / rx_5204 des Relais (ab beta.25): ein Lauf einer aelteren Version', 'no counters rx_5201 / rx_5202 / rx_5204 of the relay (beta.25 and newer): a run of an older version'));
  else {
    const numbers = L(`0x5201 ${rgi('rx_5201')}, 0x5202 ${rgi('rx_5202')}, 0x5204 ${rgi('rx_5204')} (Spuren); 0x5203 ${n(rgi('rx_5203'))}, andere 0x52xx abgelehnt ${n(rgi('rx_52_other'))}; eigene 0x5200 im Protokoll ${n(rgi('own_5200_seen'))}; Ortsmeldung gesehen ${n(rgi('loc_seen'))}, erste Antwort ${rgi('first_rx_after_loc_ms') ? rgi('first_rx_after_loc_ms') + ' ms nach der Ortsmeldung' : 'keine'}; Sitzung ${n(rgi('session_no'))}`,
      `0x5201 ${rgi('rx_5201')}, 0x5202 ${rgi('rx_5202')}, 0x5204 ${rgi('rx_5204')} (lanes); 0x5203 ${n(rgi('rx_5203'))}, other 0x52xx refused ${n(rgi('rx_52_other'))}; own 0x5200 in the log ${n(rgi('own_5200_seen'))}; location seen ${n(rgi('loc_seen'))}, first answer ${rgi('first_rx_after_loc_ms') ? rgi('first_rx_after_loc_ms') + ' ms after the location' : 'none'}; session ${n(rgi('session_no'))}`);
    if (rx > 0) add('f3', T3, PASS, numbers);
    else if (senderNew && snd('tx_5200_total') > 0) add('f3', T3, FAIL, numbers, L(
      'Gesendet, aber vom iPhone kam in dieser Sitzung nichts zurueck: iPhone-Seite / keine Route in dieser Sitzung? Zu pruefen: laeuft in Apple Karten eine Route, die BEGONNEN wurde (nicht nur angesehen)? Nach Angabe des Projekteigners senden nur Apple Karten und Google Maps Zielfuehrung (nicht gemessen), andere Karten-Apps wie Waze nicht. In den frueheren Laeufen ohne Route kam ebenfalls nichts [aus Datei gelesen]; ob das iPhone ohne Route immer schweigt, ist UNBELEGT.',
      'Sent, but nothing came back from the iPhone in this session: iPhone side / no route in this session? Check: is a route STARTED in Apple Maps (not only looked at)? According to the project owner only Apple Maps and Google Maps send route guidance (not measured), other map apps such as Waze do not. In the earlier runs without a route nothing came either [read from a file]; whether the iPhone is always silent without a route is UNPROVEN.'));
    else add('f3', T3, UNKNOWN, numbers, L('Nichts empfangen, aber auch kein Senden belegt (siehe f2).', 'Nothing received, but no sending is proven either (see f2).'));
  }

  // ---- f4: the decoder applies them
  const T4 = L('Die Meldungen werden gelesen und angewendet (Dekoder, Routenmodell)', 'The messages are read and applied (decoder, route model)');
  const applied = rgi('route_messages_applied'), notApplied = rgi('route_messages_not_applied');
  if (!relayNew || applied === undefined) add('f4', T4, UNKNOWN, L('keine Zaehler des Relais (ab beta.25)', 'no counters of the relay (beta.25 and newer)'));
  else {
    const mismatch = notApplied !== undefined && rx !== applied + notApplied;
    const numbers = L(`angewendet ${applied}, nicht angewendet ${n(notApplied)}, Felder uebersprungen ${n(rgi('fields_ignored'))}; eigene 0x5200 ${n(rgi('own_5200_seen'))}; letzte Nachrichtennummer ${n(rgi('last_message_id'))}${mismatch ? `; ACHTUNG: rx_5201 + rx_5202 + rx_5204 (${rx}) ist nicht gleich angewendet + nicht angewendet (${applied + notApplied}), die Zaehler passen nicht zusammen` : ''}`,
      `applied ${applied}, not applied ${n(notApplied)}, fields skipped ${n(rgi('fields_ignored'))}; own 0x5200 ${n(rgi('own_5200_seen'))}; last message id ${n(rgi('last_message_id'))}${mismatch ? `; WARNING: rx_5201 + rx_5202 + rx_5204 (${rx}) does not equal applied + not applied (${applied + notApplied}), the counters do not match` : ''}`);
    if (applied > 0) add('f4', T4, PASS, numbers, rgi('fields_ignored') > 0 ? L('Einzelne Felder lagen ausserhalb des Bereichs und wurden uebersprungen (fields_ignored): das Modell ignoriert nur das Feld, nicht die Nachricht.', 'Single fields were out of range and skipped (fields_ignored): the model ignores only the field, not the message.') : null);
    else if (rx > 0 || (notApplied || 0) > 0) add('f4', T4, FAIL, numbers, L('Es kamen Meldungen, aber keine wurde angewendet: Rahmen oder Felder werden abgelehnt, oder die Komponente ist nicht die unsere (Zaehler route_messages_not_applied, rx_52_other).', 'Messages came, but none was applied: frames or fields are refused, or the component is not ours (counters route_messages_not_applied, rx_52_other).'));
    else add('f4', T4, UNKNOWN, numbers, L('Es kam nichts an (siehe f3).', 'Nothing arrived (see f3).'));
  }
  chain(x.filter((s) => ['f1', 'f2', 'f3', 'f4'].includes(s.id)));

  // ---- f5: the relay holds the arrow
  const T5 = L('Das Relais haelt den Pfeil (Zustaende, Pausen, Haltezeiten)', 'The relay holds the arrow (states, pauses, hold times)');
  if (!relayNew || !(rgi('rx_5201') > 0)) add('f5', T5, UNKNOWN, relayNew ? L(`keine 0x5201 empfangen: es gibt nichts zu halten; ${relayOps.de}`, `no 0x5201 received: there is nothing to hold; ${relayOps.en}`) : L('keine Zaehler des Relais (ab beta.25)', 'no counters of the relay (beta.25 and newer)'), relayNew ? relayNotes() : null);
  else {
    const gap = rgi('max_gap_5201_ms');
    const traceDe = rgiTrace && rgiTrace.lines.length ? `; Spur des Relais: ${rgiTrace.lines.length} Zeilen${Object.keys(rgiTrace.events).length ? ', Ereignisse ' + Object.entries(rgiTrace.events).map(([code, count]) => `${RGI_EVENT_NAMES[code] ? RGI_EVENT_NAMES[code].de : 'Code ' + code} ${count}x`).join(', ') : ''}${rgiTrace.clears ? `, ${rgiTrace.clears}x geleert (aeltere Zeilen fehlen)` : ''}` : '';
    const traceEn = rgiTrace && rgiTrace.lines.length ? `; relay trace: ${rgiTrace.lines.length} lines${Object.keys(rgiTrace.events).length ? ', events ' + Object.entries(rgiTrace.events).map(([code, count]) => `${RGI_EVENT_NAMES[code] ? RGI_EVENT_NAMES[code].en : 'code ' + code} ${count}x`).join(', ') : ''}${rgiTrace.clears ? `, emptied ${rgiTrace.clears}x (older lines are missing)` : ''}` : '';
    const numbers = L(`Zustandsfolge ${seq ? `(${seq.raw}) ` : ''}${seqText('de')}; letzter Zustand ${n(rgi('last_state'))}; laengste Pause zwischen zwei 0x5201 ${n(gap)} ms (Haltezeit ${RELAY_HIDE_MS} ms); versteckt wegen Stille ${n(rgi('hidden_by_silence'))}x, Ende durch Zustand 0 ${n(rgi('ended_by_state0'))}x, Cache vergessen ${n(rgi('forgotten_cache'))}x, neue Route ${n(rgi('new_route_detected'))}x, gezeigt jetzt ${n(rgi('route_active'))}; ${relayOps.de}${traceDe}`,
      `state sequence ${seq ? `(${seq.raw}) ` : ''}${seqText('en')}; longest pause between two 0x5201 ${n(gap)} ms (hold time ${RELAY_HIDE_MS} ms); hidden for silence ${n(rgi('hidden_by_silence'))}x, ended by state 0 ${n(rgi('ended_by_state0'))}x, cache forgotten ${n(rgi('forgotten_cache'))}x, new route ${n(rgi('new_route_detected'))}x, shown now ${n(rgi('route_active'))}; ${relayOps.en}${traceEn}`);
    if (gap !== undefined && gap > RELAY_HIDE_MS) add('f5', T5, FAIL, numbers, both(L(`Das Telefon schwieg zwischen zwei 0x5201 laenger als die Haltezeit von ${RELAY_HIDE_MS} ms: der Pfeil war in dieser Pause versteckt (die Route bleibt im Speicher und kommt mit der naechsten Meldung wieder). Der Stand-Test (40 s ohne Bewegung) trifft genau das.`, `The phone was silent between two 0x5201 for longer than the hold time of ${RELAY_HIDE_MS} ms: the arrow was hidden during that pause (the route stays in memory and returns with the next message). The standing test (40 s without moving) hits exactly this.`), relayNotes()));
    else if (gap === undefined) add('f5', T5, UNKNOWN, numbers, relayNotes());
    else add('f5', T5, PASS, numbers, both(rgi('hidden_by_silence') > 0 ? L('Versteckt wegen Stille gab es nur am Ende (keine Pause ueber der Haltezeit mitten in der Sitzung): so ist es, wenn die Verbindung getrennt wird, solange noch eine Route lief.', 'Hidden for silence happened only at the end (no pause above the hold time in the middle of the session): that is what happens when the connection is cut while a route was still running.') : null, relayNotes()));
  }

  // ---- f6: lanes (only when driven; never red)
  const T6 = L('Spurdaten (0x5204) kamen an (nur wenn eine Strecke mit Spuren befahren wird)', 'Lane data (0x5204) arrived (only when a road with lanes is driven)');
  if (!relayNew) add('f6', T6, UNKNOWN, L('keine Zaehler des Relais (ab beta.25)', 'no counters of the relay (beta.25 and newer)'));
  else if (rgi('rx_5204') > 0) add('f6', T6, PASS, L(`0x5204 empfangen: ${rgi('rx_5204')}`, `0x5204 received: ${rgi('rx_5204')}`));
  else add('f6', T6, UNKNOWN, L('keine 0x5204 empfangen: das ist kein Fehler (das iPhone schickt sie nur, wo es Spurinformation hat)', 'no 0x5204 received: not an error (the iPhone sends them only where it has lane information)'));

  // ---- f7: the HMI reads the state
  const T7 = L('Das HMI-Buendel liest den Zustand des Relais', 'The HMI bundle reads the relay\'s state');
  if (!has('hmi', 'state_reads_ok')) add('f7', T7, UNKNOWN, L('keine HMI-Zaehler im Lauf-Ordner', 'no HMI counters in the run folder'));
  else {
    const reads = hmi('state_reads_ok'), failed = hmi('state_reads_failed');
    const numbers = L(`Lesungen gut ${reads}, Fehler ${n(failed)}, Zustaende gelesen ${n(hmi('state_changes'))}, Felder uebersprungen ${n(hmi('state_fields_ignored'))}, letzter Zustand im HMI ${n(hmi('rgi_state_now'))}, Auffrischungen ueber die Zeit der Datei ${n(hmi('rgi_mtime_refreshes'))}, Runden ${n(hmi('reader_rounds'))}`,
      `reads good ${reads}, failed ${n(failed)}, states read ${n(hmi('state_changes'))}, fields skipped ${n(hmi('state_fields_ignored'))}, last state in the HMI ${n(hmi('rgi_state_now'))}, refreshes by the file's time ${n(hmi('rgi_mtime_refreshes'))}, rounds ${n(hmi('reader_rounds'))}`);
    if (reads > 0) add('f7', T7, PASS, numbers);
    else if ((relayNew || hmiNew) && ((rx || 0) > 0 || (failed || 0) > 0)) add('f7', T7, FAIL, numbers, L('Das HMI hat die Zustandsdatei /dev/shmem/mst2-eu-rgi.state nie gelesen, obwohl das Relais Meldungen bekam (oder das Lesen scheiterte): das Buendel liest nicht, die Datei fehlt, oder der Leser ist abgeschaltet.', 'The HMI never read the state file /dev/shmem/mst2-eu-rgi.state although the relay received messages (or reading failed): the bundle does not read, the file is missing, or the reader is switched off.'));
    else add('f7', T7, UNKNOWN, numbers, L('Keine gute Lesung, aber auch nichts, was gelesen werden musste.', 'No good read, but nothing that had to be read either.'));
  }

  // ---- f8: mode and switches allow the arrows
  const T8 = L('Modus und Schalter erlauben die Pfeile (nativ, Schalter an, CarPlay verbunden)', 'Mode and switches allow the arrows (native, switch on, CarPlay connected)');
  if (!has('hmi', 'switch_off_active')) add('f8', T8, UNKNOWN, L('keine Zaehler switch_off_active / instructions_* der Pfeilkette im Lauf-Ordner (ab beta.25)', 'no counters switch_off_active / instructions_* of the arrow chain in the run folder (beta.25 and newer)'));
  else {
    const connected = [L('unbekannt (zaehlt als verbunden)', 'unknown (counts as connected)'), L('NICHT verbunden', 'NOT connected'), L('verbunden', 'connected')][hmi('cp_connected_state')] || L(n(hmi('cp_connected_state')), n(hmi('cp_connected_state')));
    const numbers = L(`Modus CarPlay jetzt ${n(hmi('instructions_carplay_now'))} (Datei mst2-eu-instructions, gelesen ${n(hmi('instructions_reads'))}x); Schalter AUS jetzt ${n(hmi('switch_off_active'))}; CarPlay laut HMI: ${connected.de}; Selbstabschaltung ${n(hmi('guidance_selfoff'))}; Strassenzeile ${hmi('turnto_mode') === undefined ? '-' : hmi('turnto_mode') === 1 ? 'aktuelle Strasse zuerst' : 'Ziel-Strasse des Manoevers zuerst'}`,
      `mode CarPlay now ${n(hmi('instructions_carplay_now'))} (file mst2-eu-instructions, read ${n(hmi('instructions_reads'))}x); switch OFF now ${n(hmi('switch_off_active'))}; CarPlay according to the HMI: ${connected.en}; self switch-off ${n(hmi('guidance_selfoff'))}; street line ${hmi('turnto_mode') === undefined ? '-' : hmi('turnto_mode') === 1 ? 'current street first' : 'target street of the maneuver first'}`);
    if (hmi('instructions_carplay_now') === 1) add('f8', T8, FAIL, numbers, L('Das HMI steht im Modus "CarPlay": die Datei mst2-eu-instructions beginnt mit carplay, dann veroeffentlicht es nichts (das Telefon zeichnet die Fuehrung selbst als Karte oder Karte-mit-Anweisungen). Ursache ist meist die Voreinstellung Anweisungskarten (cards.mode = c); mit cards.mode = m (Karte) schreibt der Teil im CarPlay-Programm native.', 'The HMI is in mode "CarPlay": the file mst2-eu-instructions begins with carplay, so it publishes nothing (the phone draws the guidance itself as a map or as cards). The cause is usually the default, instruction cards (cards.mode = c); with cards.mode = m (map) the part in the CarPlay program writes native.'));
    else if (hmi('switch_off_active') === 1 || switchFile === '0') add('f8', T8, FAIL, numbers, L('Der Schalter der Pfeile steht auf AUS (Datei /dev/shmem/mst2-eu-feat-arrows beginnt mit 0): das HMI veroeffentlicht nichts und hat einmal zurueckgenommen. Absicht des Schalters.', 'The arrow switch is OFF (file /dev/shmem/mst2-eu-feat-arrows begins with 0): the HMI publishes nothing and took back once. That is what the switch is for.'));
    else if (hmi('guidance_selfoff') === 1) add('f8', T8, FAIL, numbers, L('Der Pfeilteil des HMI hat sich nach 5 Fehlern in 60 s selbst abgeschaltet (guidance_selfoff = 1, guidance_errors); steht guidance_errors auf 1, konnte die Pfeilkette beim ersten Gebrauch nicht gebaut werden; der Bild-Teil laeuft weiter. Die Meldung steht einmal in der Konsole des Radios.', 'The arrow part of the HMI switched itself off after 5 errors within 60 s (guidance_selfoff = 1, guidance_errors); with guidance_errors at 1 the arrow chain could not be built at first use; the picture part goes on. The message appears once on the radio console.'));
    else if (hmi('cp_connected_state') === 1 && (rx || 0) > 0) add('f8', T8, FAIL, numbers, L('Das HMI haelt CarPlay fuer NICHT verbunden (cp_connected_state = 1), obwohl das Telefon Meldungen schickte: dann nimmt es die Pfeile zurueck und veroeffentlicht nichts (Zaehler clears_disconnect). Bleibt der Wert dauerhaft 1, ist die Abfrage des Radios unzuverlaessig.', 'The HMI believes CarPlay is NOT connected (cp_connected_state = 1) although the phone sent messages: it then takes the arrows back and publishes nothing (counter clears_disconnect). If the value stays 1, the radio\'s query is unreliable.'));
    else add('f8', T8, PASS, numbers);
  }

  // ---- f9: the HMI publishes the arrows
  const T9 = L('Das HMI-Buendel veroeffentlicht die Pfeile (ASLNavBAPAPI)', 'The HMI bundle publishes the arrows (ASLNavBAPAPI)');
  if (!hmiNew) add('f9', T9, UNKNOWN, L('keine Zaehler arrows_sent / publish_* im Lauf-Ordner (ab beta.25)', 'no counters arrows_sent / publish_* in the run folder (beta.25 and newer)'));
  else {
    const sent = hmi('arrows_sent');
    const numbers = L(`Pfeil-Zustaende zum Zeichnen ${sent}, veroeffentlicht ok ${n(hmi('publish_ok'))}, Fehler ${n(hmi('publish_errors'))}, unveraendert uebersprungen ${n(hmi('publish_unchanged_skipped'))}, der Werksnavigation gewichen ${n(hmi('publish_yielded_factory'))}; ohne Abbildung ${n(hmi('maneuver_unmapped'))}, ferne Strecke als "der Strasse folgen" ${n(hmi('gate_far_publishes'))}, Neuberechnung gehalten ${n(hmi('reroute_held'))}, Ende gehalten ${n(hmi('end_held'))}, Ankunft gezeigt ${n(hmi('arrival_shown'))}, Restzeit verworfen ${n(hmi('rtt_invalidated'))}, Werte begrenzt ${n(hmi('values_clamped'))}, Strassenzeile aus Rueckfall ${n(hmi('street_fallback_used'))}, Fehler der Kette ${n(hmi('guidance_errors'))}`,
      `arrow states to draw ${sent}, published ok ${n(hmi('publish_ok'))}, errors ${n(hmi('publish_errors'))}, skipped as unchanged ${n(hmi('publish_unchanged_skipped'))}, yielded to the factory navigation ${n(hmi('publish_yielded_factory'))}; unmapped ${n(hmi('maneuver_unmapped'))}, far distance shown as "follow the road" ${n(hmi('gate_far_publishes'))}, reroute held ${n(hmi('reroute_held'))}, end held ${n(hmi('end_held'))}, arrival shown ${n(hmi('arrival_shown'))}, remaining time dropped ${n(hmi('rtt_invalidated'))}, values clamped ${n(hmi('values_clamped'))}, street line from fallback ${n(hmi('street_fallback_used'))}, chain errors ${n(hmi('guidance_errors'))}`);
    // the relay showed a route at some point: it is shown now, it was hidden or ended after being shown, or a route state with a maneuver was seen
    const relayShowed = relayNew && ((rgi('route_active') || 0) > 0 || (rgi('hidden_by_silence') || 0) > 0 || (rgi('ended_by_state0') || 0) > 0 || ((rgi('rx_5202') || 0) > 0 && seq !== null && seq.states.some((s) => s === 1 || s === 2 || s === 5)));
    if ((hmi('publish_errors') || 0) > 0) add('f9', T9, FAIL, numbers, L('Das Veroeffentlichen ueber ASLNavBAPAPI schlug fehl (publish_errors): die Konsole des Radios nennt den Fehler einmal.', 'Publishing through ASLNavBAPAPI failed (publish_errors): the radio console names the error once.'));
    else if (sent > 0 && (hmi('publish_ok') || 0) > 0) add('f9', T9, PASS, numbers, (hmi('maneuver_unmapped') || 0) > 0 ? L('Es gab Manoever ohne Symbol in der Tabelle (maneuver_unmapped): dort zeigt das Kombi das Symbol "der Strasse folgen" oder nichts.', 'There were maneuvers without a symbol in the table (maneuver_unmapped): the cluster shows the "follow the road" symbol or nothing there.') : null);
    else if ((hmi('publish_yielded_factory') || 0) > 0) add('f9', T9, FAIL, numbers, L('Das HMI hat nichts geschrieben, weil die Werksnavigation gerade fuehrte (publish_yielded_factory): ihre Pfeile haben Vorrang.', 'The HMI wrote nothing because the factory navigation was guiding (publish_yielded_factory): its arrows have priority.'));
    else if (sent > 0) add('f9', T9, FAIL, numbers, L('Es wurden Pfeil-Zustaende zum Zeichnen uebergeben, aber nichts wurde veroeffentlicht (publish_ok = 0): die Konsole des Radios und die Zaehler publish_* nennen den Grund.', 'Arrow states were handed over to be drawn, but nothing was published (publish_ok = 0): the radio console and the counters publish_* name the reason.'));
    else if (relayShowed) add('f9', T9, FAIL, numbers, L('Das Relais hat eine Route gezeigt, das HMI hat aber nie einen Pfeil zum Zeichnen bekommen (arrows_sent = 0): Modus, Schalter oder Verbindung prueft f8, das Lesen f7.', 'The relay showed a route, but the HMI never got an arrow to draw (arrows_sent = 0): f8 checks mode, switch and connection, f7 the reading.'));
    else add('f9', T9, UNKNOWN, numbers, L('Es gab nichts zu zeichnen (das Relais zeigte keine Route).', 'There was nothing to draw (the relay showed no route).'));
  }

  // ---- f10: withdrawals (information; a FAIL only comes from f8 / f9)
  const T10 = L('Ruecknahmen: warum etwas zurueckgenommen wurde', 'Withdrawals: why something was taken back');
  if (!has('hmi', 'clears_state0')) add('f10', T10, UNKNOWN, L('keine Zaehler clears_* im Lauf-Ordner (ab beta.25)', 'no counters clears_* in the run folder (beta.25 and newer)'));
  else {
    const c = { state0: hmi('clears_state0') || 0, silence: hmi('clears_silence') || 0, switch_: hmi('clears_switch') || 0, instructions: hmi('clears_instructions') || 0, disconnect: hmi('clears_disconnect') || 0, other: hmi('clears_other') || 0 };
    // The relay polls the arrow switch every second, the HMI every 2 s: when the switch is turned off the relay usually says active=0 (state unchanged) first, and the HMI
    // reads that as silence. So with the switch in play a clears_silence can belong to the switch (clears_switch then stays 0).
    const switchInPlay = (rgi('switch_off_active') || 0) > 0 || (rgi('switch_changes') || 0) > 0 || (snd('switch_changes') || 0) > 0 || (hmi('switch_off_active') || 0) > 0 || switchFile === '0';
    const switchHint = c.silence > 0 && switchInPlay ? L(`Der Pfeilschalter war im Lauf im Spiel (Relais: AUS ${n(rgi('switch_off_active'))}, Wechsel ${n(rgi('switch_changes'))}; Sender: Wechsel ${n(snd('switch_changes'))}; HMI: AUS ${n(hmi('switch_off_active'))}${switchFile === '0' ? '; Datei der Karte beginnt mit 0' : ''}): das Relais (Abfrage jede Sekunde) meldet active=0 meist vor dem HMI (alle 2 s), und das HMI zaehlt das als Stille. Ein Teil von clears_silence (${c.silence}) kann also vom Schalter stammen und fehlt dann bei clears_switch (${c.switch_}); in der Spur des HMI steht dann zuerst why=clear:silence.`,
      `The arrow switch was in play during the run (relay: OFF ${n(rgi('switch_off_active'))}, changes ${n(rgi('switch_changes'))}; sender: changes ${n(snd('switch_changes'))}; HMI: OFF ${n(hmi('switch_off_active'))}${switchFile === '0' ? '; the card file begins with 0' : ''}): the relay (polling every second) usually reports active=0 before the HMI (every 2 s), and the HMI counts that as silence. So part of clears_silence (${c.silence}) can belong to the switch and is then missing from clears_switch (${c.switch_}); the trace of the HMI then shows why=clear:silence first.`) : null;
    facts.withdrawals = { state0: c.state0, silence: c.silence, switch: c.switch_, instructions: c.instructions, disconnect: c.disconnect, other: c.other, silence_may_be_switch: !!switchHint };
    const total = c.state0 + c.silence + c.switch_ + c.instructions + c.disconnect + c.other;
    add('f10', T10, PASS, L(`insgesamt ${total}: Zustand 0 (Route zu Ende) ${c.state0}, Stille / Haltezeit abgelaufen ${c.silence}, Schalter ${c.switch_}, Modus CarPlay ${c.instructions}, CarPlay getrennt ${c.disconnect}, Zustand 3/4/6 ${c.other}; Leerungen ${n(hmi('publish_clears'))}; der Grund wird nur aus der Zustandsdatei abgeleitet, "Stille" deckt auch das Ende der Haltezeiten bei Neuberechnung und Ankunft ab`,
      `${total} in all: state 0 (route over) ${c.state0}, silence / hold time ran out ${c.silence}, switch ${c.switch_}, mode CarPlay ${c.instructions}, CarPlay disconnected ${c.disconnect}, state 3/4/6 ${c.other}; clears ${n(hmi('publish_clears'))}; the reason is derived from the state file only, "silence" also covers the end of the hold times at rerouting and arrival`), switchHint);
  }

  // ---- f11: the cluster shows it (a person looks; the tool only lays out the trace lines)
  const T11 = L('Das Kombi zeigt Pfeil, Entfernung und Strassenzeile (Sichtpruefung)', 'The cluster shows arrow, distance and street line (visual check)');
  const heardLines = linesNearPhoto(hmiTrace, photoMinute);
  facts.photo = { minute: photoMinute, lines: heardLines.map((l) => l.text) };
  const traceInfoDe = hmiTrace ? `Spur des HMI: ${hmiTrace.lines.length} Zeilen${hmiTrace.resets ? `, ${hmiTrace.resets}x geleert (aeltere Zeilen fehlen)` : ''}${hmiTrace.unreadable ? `, ${hmiTrace.unreadable} nicht lesbar` : ''}` : 'keine Spur des HMI im Lauf-Ordner (hook_mst2-eu-hmi.trace)';
  const traceInfoEn = hmiTrace ? `HMI trace: ${hmiTrace.lines.length} lines${hmiTrace.resets ? `, emptied ${hmiTrace.resets}x (older lines are missing)` : ''}${hmiTrace.unreadable ? `, ${hmiTrace.unreadable} not readable` : ''}` : 'no HMI trace in the run folder (hook_mst2-eu-hmi.trace)';
  // the counters the HMI keeps about its own trace (lines written, restarts of the file at 16 KiB, failed writes); they say what the trace file itself cannot
  let countDe = '', countEn = '';
  if (has('hmi', 'hmi_trace_lines') || has('hmi', 'hmi_trace_resets') || has('hmi', 'hmi_trace_errors')) {
    countDe = `; Zaehler des HMI: Zeilen geschrieben ${n(hmi('hmi_trace_lines'))}, Spur geleert (hmi_trace_resets) ${n(hmi('hmi_trace_resets'))}x, Schreibfehler (hmi_trace_errors) ${n(hmi('hmi_trace_errors'))}x`;
    countEn = `; counters of the HMI: lines written ${n(hmi('hmi_trace_lines'))}, trace emptied (hmi_trace_resets) ${n(hmi('hmi_trace_resets'))}x, failed writes (hmi_trace_errors) ${n(hmi('hmi_trace_errors'))}x`;
    if ((hmi('hmi_trace_errors') || 0) > 0) { countDe += '. ACHTUNG: Schreibfehler der Spur, sie ist unvollstaendig (die Zeilen fehlen, die Pfeile selbst sind davon nicht betroffen)'; countEn += '. WARNING: failed writes of the trace, it is incomplete (the lines are missing, the arrows themselves are not affected)'; }
    if ((hmi('hmi_trace_resets') || 0) > 0) { countDe += '. Die Spur wurde geleert: der Anfang einer langen Fahrt fehlt in der Kopie, das Fehlen einer Zeile beweist nichts'; countEn += '. The trace was emptied: the start of a long drive is missing in the copy, a missing line proves nothing'; }
  }
  let photoDe = '', photoEn = '';
  if (options.fotoZeit !== undefined && options.fotoZeit !== null) {
    if (photoMinute === null) { photoDe = '; --foto-zeit nicht lesbar (erwartet HHMM)'; photoEn = '; --foto-zeit not readable (expected HHMM)'; }
    else if (!hmiTrace) { photoDe = `; Foto ${hhmm(photoMinute)}: ohne Spur nicht zuzuordnen`; photoEn = `; photo ${hhmm(photoMinute)}: cannot be matched without a trace`; }
    else if (!heardLines.length) {
      const first = hmiTrace.lines[0], last = hmiTrace.lines[hmiTrace.lines.length - 1];
      photoDe = `; Foto ${hhmm(photoMinute)}: keine Zeile der Spur innerhalb von ${PHOTO_WINDOW_S} s${first ? ` (die Spur reicht von c=${first.c} bis c=${last.c})` : ''}`;
      photoEn = `; photo ${hhmm(photoMinute)}: no trace line within ${PHOTO_WINDOW_S} s${first ? ` (the trace runs from c=${first.c} to c=${last.c})` : ''}`;
    } else {
      photoDe = `; Zeilen der Spur um ${hhmm(photoMinute)}: ${heardLines.map((l) => `[${l.text}]`).join(' ')}`;
      photoEn = `; trace lines around ${hhmm(photoMinute)}: ${heardLines.map((l) => `[${l.text}]`).join(' ')}`;
    }
    if (clockWrong) { photoDe += `; ACHTUNG: die Uhr des Radios geht offensichtlich falsch (Jahr ${run.radioYear}), die Uhrzeit der Spur passt dann nicht zur Uhr im Kombi: nach Reihenfolge und Entfernung zuordnen`; photoEn += `; WARNING: the radio clock is obviously wrong (year ${run.radioYear}), so the time of day in the trace does not match the clock in the cluster: match by order and distance`; }
  }
  add('f11', T11, UNKNOWN, L(`Das sieht nur ein Mensch (Foto, Uhrzeit im Kombi lesbar). ${traceInfoDe}${countDe}${photoDe}`, `Only a person can see that (photo, the clock time in the cluster readable). ${traceInfoEn}${countEn}${photoEn}`),
    options.fotoZeit === undefined || options.fotoZeit === null ? L('Mit --foto-zeit HHMM druckt das Werkzeug die Zeilen der Spur um die Uhrzeit des Fotos.', 'With --foto-zeit HHMM the tool prints the trace lines around the time of the photo.') : null);

  // ---- f12: the arrival time of the cluster against the remaining time of the trace
  const T12 = L('Ankunftszeit im Kombi passt zur Restzeit der Spur (Foto gegen Radiouhr)', 'Arrival time in the cluster matches the remaining time of the trace (photo against radio clock)');
  const rttLines = hmiTrace ? hmiTrace.lines.filter((l) => l.rtt >= 0) : [];
  let pick = null;
  if (rttLines.length) {
    if (photoMinute !== null) {
      const middle = photoMinute * 60 + 30;
      const best = [...rttLines].sort((a, b) => circular(a.sec, middle, 86400) - circular(b.sec, middle, 86400))[0];
      if (circular(best.sec, middle, 86400) <= 120) pick = best;
    } else pick = rttLines[rttLines.length - 1];
  }
  if (!hmiTrace) add('f12', T12, UNKNOWN, L('keine Spur des HMI (hook_mst2-eu-hmi.trace): die Restzeit der Spur fehlt', 'no HMI trace (hook_mst2-eu-hmi.trace): the remaining time of the trace is missing'));
  else if (!rttLines.length) add('f12', T12, UNKNOWN, L('keine Zeile mit bekannter Restzeit (rtt >= 0) in der Spur: es wurde keine Restzeit veroeffentlicht', 'no line with a known remaining time (rtt >= 0) in the trace: no remaining time was published'));
  else if (!pick) add('f12', T12, UNKNOWN, L(`keine Zeile mit bekannter Restzeit innerhalb von 120 s um das Foto (${hhmm(photoMinute)})`, `no line with a known remaining time within 120 s of the photo (${hhmm(photoMinute)})`));
  else {
    const arrivalMin = Math.round((pick.sec + pick.rtt) / 60) % 1440;
    facts.eta = { line: pick.text, arrival_minute: arrivalMin, photo_minute: etaMinute, clock_year: run.radioYear === undefined ? null : run.radioYear };
    const computed = L(`Zeile [${pick.text}]: Uhr des Radios ${pick.c.slice(0, 2)}:${pick.c.slice(2, 4)}:${pick.c.slice(4, 6)} + Restzeit ${pick.rtt} s = Ankunft ${hhmm(arrivalMin)}`, `line [${pick.text}]: radio clock ${pick.c.slice(0, 2)}:${pick.c.slice(2, 4)}:${pick.c.slice(4, 6)} + remaining time ${pick.rtt} s = arrival ${hhmm(arrivalMin)}`);
    const zoneDe = hmiTrace.zone === null ? 'Zeitzone der JVM des Radios: UNBELEGT (keine Zeile S z=)' : `Uhr der JVM liegt ${hmiTrace.zone} min gegen UTC (Zeile S z=; ob das zur Uhr im Kombi passt, ist UNBELEGT)`;
    const zoneEn = hmiTrace.zone === null ? 'time zone of the radio JVM: UNPROVEN (no line S z=)' : `the JVM clock is ${hmiTrace.zone} min from UTC (line S z=; whether that matches the cluster clock is UNPROVEN)`;
    if (options.fotoEta !== undefined && options.fotoEta !== null && etaMinute === null) add('f12', T12, UNKNOWN, L(`${computed.de}; --foto-eta nicht lesbar (erwartet HHMM)`, `${computed.en}; --foto-eta not readable (expected HHMM)`));
    else if (etaMinute === null) add('f12', T12, UNKNOWN, L(`${computed.de}; zum Vergleich die Ankunftszeit des Fotos mit --foto-eta HHMM angeben (und --foto-zeit HHMM fuer die Zeile am Foto)`, `${computed.en}; to compare, give the arrival time of the photo with --foto-eta HHMM (and --foto-zeit HHMM for the line at the photo)`));
    else if (clockWrong) add('f12', T12, UNKNOWN, L(`${computed.de}; Foto ${hhmm(etaMinute)}; die Uhr des Radios geht offensichtlich falsch (Jahr ${run.radioYear}): kein Vergleich moeglich`, `${computed.en}; photo ${hhmm(etaMinute)}; the radio clock is obviously wrong (year ${run.radioYear}): no comparison possible`));
    else {
      const diff = circular(arrivalMin, etaMinute, 1440);
      facts.eta.difference_minutes = diff;
      const text = L(`${computed.de}; Foto ${hhmm(etaMinute)}; Unterschied ${diff} min (erlaubt ${ETA_TOLERANCE_MIN}); ${clockOk === null ? 'Uhr des Radios nicht geprueft (keine herzschlag.txt); ' : ''}${zoneDe}`, `${computed.en}; photo ${hhmm(etaMinute)}; difference ${diff} min (allowed ${ETA_TOLERANCE_MIN}); ${clockOk === null ? 'radio clock not checked (no herzschlag.txt); ' : ''}${zoneEn}`);
      if (diff <= ETA_TOLERANCE_MIN) add('f12', T12, PASS, text);
      else if (diff % 60 === 0) add('f12', T12, UNKNOWN, text, L('Der Unterschied betraegt ganze Stunden: vermutlich Zeitzone der JVM gegen die Uhr im Kombi (oder 12-Stunden-Anzeige) [Vermutung]; die Restzeit selbst ist damit weder belegt noch widerlegt.', 'The difference is whole hours: probably the JVM time zone against the cluster clock (or a 12-hour display) [assumption]; the remaining time itself is neither proven nor disproven.'));
      else if (clockOk === null) add('f12', T12, UNKNOWN, text);
      else add('f12', T12, FAIL, text, L('Die Ankunftszeit im Kombi weicht von Uhr + Restzeit der Spur ab: entweder ist die veroeffentlichte Restzeit falsch (rtt), oder das Kombi rechnet mit etwas anderem (eigene Uhr, Zeitzone). Die Zeilen am Foto (f11) zeigen, was zu dem Zeitpunkt veroeffentlicht war.', 'The arrival time in the cluster differs from clock + remaining time of the trace: either the published remaining time (rtt) is wrong, or the cluster calculates with something else (its own clock, time zone). The lines at the photo (f11) show what was published at that time.'));
    }
  }

  return { steps: x, facts };
}

// ---------------------------------------------------------------- the protection (first block of the report, beta.25)

const TRIP_MARK = 'PROTECTION TRIPPED';

/**
 * Has the protection tripped, and was the confirmation of this boot given up? Two independent protections are read:
 *  - the boot-loop breaker (journal_boot.txt phase T, hook_mst2-eu-boot-state "0", the line "PROTECTION TRIPPED: ..." of the part "boot", the breaker's kill file):
 *    EVERY part stays off;
 *  - the ladder of the CarPlay hooks (journal_ap.txt level X, lines "PROTECTION TRIPPED: CarPlay hooks off ..." in the event log and protokoll_ap.txt):
 *    only the CarPlay hooks stay off, the other parts run.
 * p1 = the verdict (FAIL = tripped, PASS = not tripped, UNKNOWN = the files that could say it are missing), p2 = the confirmation of the boot in the journal
 * (the retry of beta.25: "boot confirm failed" / "boot confirm worked" / "boot confirm gave up"). Both are independent of the chain of the other sections.
 */
/** The programs our parts live in, and what is lost when one of them crashes. */
const OUR_PROGRAMS = {
  NavigationServer: L('Unser Videoteil lebt in diesem Programm: ohne es gibt es kein Kartenbild im Kombi.', 'Our video part lives in that program: without it there is no map picture in the cluster.'),
  CarPlay: L('Unsere CarPlay-Haken leben in diesem Programm: ohne es gibt es kein CarPlay und kein Telefonbild.', 'Our CarPlay hooks live in that program: without it there is no CarPlay and no phone picture.'),
  MediaHandler: L('Dieses Programm bringt unseren Teil fuer die Zielfuehrung nach mm-ipod: ohne es gibt es keine Pfeile und keinen Text im Kombi.', 'That program brings our route guidance part into mm-ipod: without it there are no arrows and no text in the cluster.'),
  'mm-ipod': L('Unser Teil fuer die Zielfuehrung lebt in diesem Programm: ohne es gibt es keine Pfeile und keinen Text im Kombi.', 'Our route guidance part lives in that program: without it there are no arrows and no text in the cluster.'),
};
const SYSTEM_LOG_FILE = /^(dziennik-systemu\.txt|sloginfo.*\.txt)$/;   // saved from the menu | written by the card logger (sloginfo_aktuell.txt and its relatives)

/** The "run fault" lines of the radio's system log (a program crashed), per program: signals, count, first time stamp. null = no system log in the folder. */
function readFaults(run) {
  const texts = (run.files || []).filter((f) => SYSTEM_LOG_FILE.test(f)).sort().map((f) => readText(path.join(run.dir, f))).filter((x) => typeof x === 'string');
  if (!texts.length) return null;
  const seen = new Set(), byProgram = new Map();
  for (const text of texts) for (const line of text.split(/\r?\n/)) {
    const m = /^(\w{3} +\d+ \d\d:\d\d:\d\d)?.*\brun fault pid \d+ tid \d+ signal (\d+) .*\bip \S+\s+(\S+)\s*$/.exec(line);
    if (!m || seen.has(line)) continue;      // the same line in two copies of the log counts once
    seen.add(line);
    const program = m[3].split('/').pop().replace(/[^\w.+-]/g, '?').slice(0, 48);
    const f = byProgram.get(program) || { program, signals: [], count: 0, first: m[1] || null, ours: Object.hasOwn(OUR_PROGRAMS, program) };
    if (!f.signals.includes(Number(m[2]))) f.signals.push(Number(m[2]));
    f.count++;
    byProgram.set(program, f);
  }
  return [...byProgram.values()];
}

function evaluateProtection(run) {
  const jr = run.journal, apj = run.apJournal;
  const guardOf = (part) => run.guardNotes.filter((g) => g.part === part).map((g) => g.text);
  const eventOf = (part) => run.events.filter((e) => e.part === part).map((e) => (e.number !== null && !e.hex ? `${e.text} ${e.number}` : e.text));
  const tripLines = [...new Set([
    ...run.guardNotes.map((g) => g.text), ...run.events.map((e) => e.text), ...(run.apLog || []).map((l) => l.text),
  ].filter((t) => t.includes(TRIP_MARK)))];
  const isLadder = (t) => /CarPlay hooks/.test(t);
  const bootLines = tripLines.filter((t) => !isLadder(t)), ladderLines = tripLines.filter(isLadder);

  const bootEv = [];
  if (jr && jr.valid && jr.phase === 'T') bootEv.push(L(`journal_boot.txt: Phase T (${jr.boots} Starts ohne Bestaetigung, Grund ${jr.reason})`, `journal_boot.txt: phase T (${jr.boots} unconfirmed boots, reason ${jr.reason})`));
  if (run.bootState === '0') bootEv.push(L('hook_mst2-eu-boot-state = 0 (in diesem Start laesst der Schutz alle Teile aus)', 'hook_mst2-eu-boot-state = 0 (in this boot the breaker holds every part off)'));
  if (bootLines.length) bootEv.push(L(`Zeile "${bootLines[0]}"`, `line "${bootLines[0]}"`));
  if (typeof run.killRam === 'string' && /boot-loop breaker tripped/.test(run.killRam)) bootEv.push(L('hook_mst2-eu-disable: die Notfalldatei, die der Schutz selbst anlegt, war da', 'hook_mst2-eu-disable: the kill file the breaker itself creates was present'));
  const ladderEv = [];
  if (apj && apj.valid && apj.level === 'X') ladderEv.push(L(`journal_ap.txt: Stufe X (Obergrenze ${apj.cap}, Starts ${apj.starts}): die CarPlay-Haken werden nicht eingebaut`, `journal_ap.txt: level X (cap ${apj.cap}, starts ${apj.starts}): the CarPlay hooks are not installed`));
  if (ladderLines.length) ladderEv.push(L(`Zeile "${ladderLines[0]}"`, `line "${ladderLines[0]}"`));
  else if ((run.apLog || []).some((l) => l.level === 'X')) ladderEv.push(L('protokoll_ap.txt: Zeilen auf Stufe X', 'protokoll_ap.txt: lines at level X'));

  const bootTripped = bootEv.length > 0, ladderTripped = ladderEv.length > 0;
  const bootKnown = (jr && jr.valid) || run.bootState === '0' || run.bootState === '1';
  const ladderKnown = !!(apj && apj.valid) || (run.apLog || []).length > 0;
  const join = (list, lang) => list.map((x) => x[lang]).join('; ');
  const missing = [];
  if (!jr) missing.push('journal_boot.txt'); else if (!jr.valid) missing.push('journal_boot.txt (ungueltig / invalid)');
  if (run.bootState === null) missing.push('hook_mst2-eu-boot-state');
  if (!apj) missing.push('journal_ap.txt'); else if (!apj.valid) missing.push('journal_ap.txt (ungueltig / invalid)');
  const rearm = L('Wieder einschalten: neu installieren oder die Datei mst2-eu-rearm im Ordner mst2d-carplay-aid der SD-Karte anlegen (die Datei setzt das Journal zurueck). Erst die Ursache klaeren, sonst loest der Schutz nach wenigen Starts wieder aus.', 'To switch it on again: reinstall, or create the file mst2-eu-rearm in the folder mst2d-carplay-aid of the SD card (the file resets the journal). Find the cause first, otherwise the breaker trips again after a few boots.');

  let p1;
  if (bootTripped) {
    p1 = { group: 'P', id: 'p1', kind: ladderTripped ? 'both' : 'boot', state: FAIL,
      title: L('SCHUTZ AUSGELOEST: alle Teile aus', 'PROTECTION TRIPPED: all parts off'),
      evidence: L(join(bootEv, 'de') + (ladderTripped ? '; zusaetzlich: ' + join(ladderEv, 'de') : ''), join(bootEv, 'en') + (ladderTripped ? '; additionally: ' + join(ladderEv, 'en') : '')),
      hint: L(`Der Boot-Schleifen-Schutz hat ausgeloest: zu viele Starts in Folge, die keine zwei Minuten durchhielten (im Probelauf der 3., danach der 4. ohne Bestaetigung), oder die Bestaetigung des Starts konnte nicht geschrieben werden (siehe p2). Kein Teil von uns greift ein, das Radio laeuft wie ohne Mod. ${rearm.de}`, `The boot-loop breaker tripped: too many boots in a row that did not stay up for two minutes (in the trial run the 3rd, afterwards the 4th without confirmation), or the confirmation of the boot could not be written (see p2). No part of ours acts, the radio runs as without the mod. ${rearm.en}`) };
  } else if (ladderTripped) {
    p1 = { group: 'P', id: 'p1', kind: 'ladder', state: FAIL,
      title: L('SCHUTZ AUSGELOEST: CarPlay-Haken aus (Stufe X), die uebrigen Teile laufen', 'PROTECTION TRIPPED: CarPlay hooks off (level X), the other parts run'),
      evidence: L(join(ladderEv, 'de'), join(ladderEv, 'en')),
      hint: L(`Die Stufenleiter der CarPlay-Haken steht auf X (zwei schlechte Verbindungen oder zwei Abbrueche in Folge auf Stufe 0): das Radio zeigt sein Werk-CarPlay, der Boot-Schutz selbst hat NICHT ausgeloest. protokoll_ap.txt nennt die Sekunden jeder Verbindung; "never ended" heisst Absturz oder Reset waehrend einer Verbindung. ${rearm.de}`, `The ladder of the CarPlay hooks stands at X (two bad connections or two unfinished attempts in a row at level 0): the radio shows its stock CarPlay, the boot-loop breaker itself did NOT trip. protokoll_ap.txt has the seconds of every connection; "never ended" means a crash or reset during a connection. ${rearm.en}`) };
  } else if (bootKnown) {
    const how = [];
    if (jr && jr.valid) how.push(L(`Journal Phase ${jr.phase} (${jr.boots} Start(s) ohne Bestaetigung)`, `journal phase ${jr.phase} (${jr.boots} unconfirmed boot(s))`));
    if (run.bootState === '1') how.push(L('boot-state 1', 'boot-state 1'));
    if (apj && apj.valid) how.push(L(`Stufenleiter auf ${apj.level}`, `ladder at ${apj.level}`));
    p1 = { group: 'P', id: 'p1', kind: 'none', state: PASS,
      title: L('Schutz nicht ausgeloest', 'Protection not tripped'),
      evidence: L(`${join(how, 'de')}; keine Zeile PROTECTION TRIPPED${ladderKnown ? '' : '; die Stufenleiter (journal_ap.txt / protokoll_ap.txt) fehlt und ist nicht beurteilbar'}`, `${join(how, 'en')}; no line PROTECTION TRIPPED${ladderKnown ? '' : '; the ladder (journal_ap.txt / protokoll_ap.txt) is missing and cannot be judged'}`) };
  } else {
    p1 = { group: 'P', id: 'p1', kind: 'unknown', state: UNKNOWN,
      title: L('Schutz: unbekannt (Dateien fehlen)', 'Protection: unknown (files missing)'),
      evidence: L(`fehlt oder ungueltig: ${missing.join(', ') || '-'}; ohne diese Dateien ist nicht zu sagen, ob der Schutz ausgeloest hat (die Dateien gibt es ab beta.14 bzw. beta.18; der Logger der Karte muss sie mitkopieren)`, `missing or invalid: ${missing.join(', ') || '-'}; without these files it cannot be said whether the protection tripped (the files exist from beta.14 and beta.18 on; the card's logger has to copy them)`) };
  }

  // p2: the confirmation of this boot in the journal
  const bootNotes = [...guardOf('boot'), ...eventOf('boot')];
  const gaveUpLine = bootNotes.find((t) => /boot confirm gave up/.test(t));
  const gateHas = (k) => !!(run.stage.gate && k in run.stage.gate.values);
  const gateState = gateHas('boot_confirm_state') ? run.stage.gate.values.boot_confirm_state : undefined;
  const gateTries = gateHas('boot_confirm_tries') ? run.stage.gate.values.boot_confirm_tries : undefined;
  const failedSeen = bootNotes.some((t) => /boot confirm failed/.test(t));
  const confirmedSeen = bootNotes.some((t) => /boot confirmed \(stayed up\)|boot confirm worked/.test(t));
  const hmiConfirmed = run.stage.hmi && (run.stage.hmi.values.boot_confirmed || 0) > 0;
  const journalConfirmed = !!(jr && jr.valid && jr.phase === 'O' && jr.boots === 0 && jr.reason === '-');   // "O 00 <digit>" is a boot taken back at power-off, not a confirmed one
  const p2Title = L('Start im Journal bestaetigt (Wiederholung bis zum Erfolg, hoechstens 12 Versuche)', 'Boot confirmed in the journal (repeated until it works, at most 12 attempts)');
  const tries = gateTries !== undefined ? L(`; Videoteil: ${gateTries} Versuch(e)`, `; video part: ${gateTries} attempt(s)`) : L('', '');
  let p2;
  if (bootTripped) {
    p2 = { group: 'P', id: 'p2', state: SKIP, title: p2Title, evidence: L('Schutz ausgeloest: in einem ausgeschalteten Start wird nichts bestaetigt (Phase T wird nie bestaetigt)', 'protection tripped: nothing is confirmed in a boot that is held off (phase T is never confirmed)'), hint: null };
  } else if (gaveUpLine || gateState === 3) {
    p2 = { group: 'P', id: 'p2', state: FAIL, title: p2Title, evidence: L(`aufgegeben${gaveUpLine ? ` ("${gaveUpLine}")` : ''}${tries.de}`, `given up${gaveUpLine ? ` ("${gaveUpLine}")` : ''}${tries.en}`),
      hint: L('Die Bestaetigung wurde 12-mal im Abstand von 10 s versucht und gelang nie: dieser Start bleibt unbestaetigt, der naechste zaehlt einen mehr (der Schutz loest beim 3. solchen Start nach einer Installation aus, sonst beim 13.). Moegliche Ursachen: /persistence voll, schreibgeschuetzt oder fsync schlaegt fehl; "journal not readable" im Text heisst, dass das Journal nicht lesbar war.', 'The confirmation was tried 12 times, 10 s apart, and never worked: this boot stays unconfirmed, the next one counts one more (the breaker trips at the 3rd such boot after an install, otherwise at the 13th). Possible causes: /persistence full, read-only, or fsync fails; "journal not readable" in the text means the journal could not be read.') };
  } else if (failedSeen && !confirmedSeen && !journalConfirmed && !hmiConfirmed) {
    p2 = { group: 'P', id: 'p2', state: FAIL, title: p2Title, evidence: L(`Versuch fehlgeschlagen ("boot confirm failed"), bis zum Ende des Mitschnitts kein Erfolg${tries.de}`, `attempt failed ("boot confirm failed"), no success until the end of the log${tries.en}`),
      hint: L('Das Radio versucht es alle 10 s weiter (hoechstens 12-mal); Schreiben ins Journal klappt nicht: /persistence pruefen.', 'The radio keeps trying every 10 s (at most 12 times); writing the journal does not work: check /persistence.') };
  } else if (confirmedSeen || journalConfirmed || hmiConfirmed || gateState === 1) {
    const by = [];
    if (journalConfirmed) by.push(L('Journal O/00', 'journal O/00'));
    if (confirmedSeen) by.push(L('Zeile "boot confirmed"', 'line "boot confirmed"'));
    if (hmiConfirmed) by.push(L('HMI-Buendel meldet bestaetigt', 'HMI bundle reports confirmed'));
    if (gateState === 1) by.push(L('Videoteil bestaetigt', 'video part confirmed'));
    p2 = { group: 'P', id: 'p2', state: PASS, title: p2Title, evidence: L(`bestaetigt (${join(by, 'de')})${failedSeen ? '; ein erster Versuch war fehlgeschlagen, ein spaeterer gelang' : ''}${tries.de}`, `confirmed (${join(by, 'en')})${failedSeen ? '; a first attempt had failed, a later one worked' : ''}${tries.en}`), hint: null };
  } else {
    p2 = { group: 'P', id: 'p2', state: UNKNOWN, title: p2Title, evidence: L(`kein Beleg im Ordner (kein "boot confirmed", Journal nicht O/00, HMI-Zaehler boot_confirmed fehlt)${run.seconds !== undefined && run.seconds < 150 ? '; der Lauf war kuerzer als etwa 2 min, vorher wird nicht bestaetigt' : ''}`, `no evidence in the folder (no "boot confirmed", journal not O/00, HMI counter boot_confirmed missing)${run.seconds !== undefined && run.seconds < 150 ? '; the run was shorter than about 2 min, nothing is confirmed before that' : ''}`), hint: null };
  }
  // p3: crashes in the radio's system log ("run fault"); only a crash of a program our parts live in is a FAIL
  const faults = readFaults(run);
  const sayFault = (f, lang) => `${f.program} (${lang === 'de' ? 'Signal' : 'signal'} ${f.signals.join('/')}, ${f.count}${lang === 'de' ? '-mal' : f.count === 1 ? ' time' : ' times'}${f.first ? `, ${lang === 'de' ? 'zuerst' : 'first'} ${f.first}` : ''})`;
  const ours = (faults || []).filter((f) => f.ours), others = (faults || []).filter((f) => !f.ours);
  const otherNote = others.length ? L(`Abstuerze anderer Programme (keiner unserer Teile lebt dort): ${others.map((f) => sayFault(f, 'de')).join(', ')}`, `crashes of other programs (none of our parts lives there): ${others.map((f) => sayFault(f, 'en')).join(', ')}`) : null;
  const p3Title = L('Systemprotokoll des Radios: kein Absturz eines Programms, in dem unsere Teile leben', 'System log of the radio: no crash of a program our parts live in');
  let p3;
  if (!faults) p3 = { group: 'P', id: 'p3', state: UNKNOWN, title: p3Title, evidence: L('kein Systemprotokoll in diesem Ordner (dziennik-systemu.txt aus dem Menue oder sloginfo_aktuell.txt vom Logger der Karte)', 'no system log in this folder (dziennik-systemu.txt from the menu, or sloginfo_aktuell.txt of the card logger)'), hint: null };
  else if (ours.length) {
    p3 = { group: 'P', id: 'p3', state: FAIL,
      title: L(`ABSTURZ im Systemprotokoll: ${ours.map((f) => f.program).join(', ')}`, `CRASH in the system log: ${ours.map((f) => f.program).join(', ')}`),
      evidence: L(ours.map((f) => `Das Systemprotokoll des Radios zeigt einen Absturz: ${sayFault(f, 'de')}. ${OUR_PROGRAMS[f.program].de}`).join(' ') + (otherNote ? ` Ausserdem ${otherNote.de}.` : ''),
        ours.map((f) => `The radio's system log shows a crash: ${sayFault(f, 'en')}. ${OUR_PROGRAMS[f.program].en}`).join(' ') + (otherNote ? ` Also ${otherNote.en}.` : '')),
      hint: L('Die uebrigen Abschnitte lesen nur Zaehler: ein Programm, das weg ist, sehen sie nicht. Signal 11 = Zugriff auf falschen Speicher, Signal 6 = das Programm hat sich selbst beendet (abort).', 'The other sections only read counters: they cannot see a program that is gone. Signal 11 = access to wrong memory, signal 6 = the program ended itself (abort).') };
  } else p3 = { group: 'P', id: 'p3', state: PASS, title: p3Title, evidence: otherNote || L('keine Zeile "run fault" im Systemprotokoll', 'no line "run fault" in the system log'), hint: null };
  return { steps: [p1, p2, p3], facts: { crashes: faults, kind: p1.kind, boot_tripped: bootTripped, ladder_tripped: ladderTripped, gave_up: !!(gaveUpLine || gateState === 3), trip_lines: tripLines.slice(0, 6) } };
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

function analyse(run, followers, options = {}) {
  const result = evaluate(run, followers);
  const profile = deriveProfile(run.factoryText);
  const quality = evaluateQuality(run, profile);      // beta.17: independent steps, no chain
  const extras = evaluateExtras(run);                 // night mode, option files, rate limiter, frame rate, key frame pace: independent steps
  const cluster = evaluateCluster(run);               // beta.25: map switch, carrier, cluster picture, night hook, messages, HMI shell: independent steps
  const protection = evaluateProtection(run);         // beta.25: the first block of the report: did the protection trip, was the confirmation given up
  const arrows = evaluateArrows(run, options);        // beta.25: the native arrows f1..f12 (f1..f4 chained; options: fotoZeit, fotoEta as "HHMM")
  const firstFailProtection = protection.steps.find((s) => s.state === FAIL) || null;
  const firstFailGeneral = result.general.find((s) => s.state === FAIL) || null;
  const firstGuidance = chain(result.guidance);
  const firstVideo = chain(result.video);
  const firstUnknownVideo = result.video.find((s) => s.state === UNKNOWN && s.id !== 'b21') || null;
  const firstFailQuality = quality.steps.find((s) => s.state === FAIL) || null;
  const firstFailExtras = extras.steps.find((s) => s.state === FAIL) || null;
  const firstFailCluster = cluster.steps.find((s) => s.state === FAIL) || null;
  const firstFailArrows = arrows.steps.find((s) => s.state === FAIL) || null;
  const measure = evaluateMeasure(run);               // beta.44: processor load, pictures and delay over time (numbers to read, nothing fails)
  return { measure: measure.steps, measureFacts: measure.facts, measureRows: measure.rows, run, ...result, protection: protection.steps, protectionFacts: protection.facts, firstFailProtection, quality: quality.steps, qualityFacts: quality.facts, extras: extras.steps, extrasFacts: extras.facts, firstFailExtras, cluster: cluster.steps, clusterFacts: cluster.facts, firstFailCluster, arrows: arrows.steps, arrowsFacts: arrows.facts, firstFailArrows, firstFailQuality, firstFailGeneral, firstGuidance, firstVideo, firstUnknownVideo, profile };
}

/* ---- the measurement over time (beta.44): processor load, pictures and delay, one line of each kind every two minutes ----
 * Nothing here can FAIL: the numbers are for reading. A step is UNKNOWN without lines (older version, no debug file, or less than two minutes). */
const MEASURE_ROWS = 30;      // rows printed per kind; the report says when more were there
function evaluateMeasure(run) {
  const steps = [], facts = {}, rows = { cpu: [], pictures: [], delay: [] };
  const lines = run.measure || [];
  const of = (kind) => lines.filter((l) => l.kind === kind && l.ms > 0);
  const r1 = (x) => Math.round(x * 10) / 10;
  const avg = (a) => (a.length ? a.reduce((x, y) => x + y, 0) / a.length : null);
  const none = L('keine Zeilen (aeltere Version, keine Debug-Datei, oder das Radio lief weniger als zwei Minuten)', 'no lines (older version, no debug file, or the radio ran for less than two minutes)');
  const min = (t) => r1(t / 60000);

  // m1: processor
  const T1 = L('Prozessorlast im Verlauf (ganzes Radio, NavigationServer, Decoder-Programm)', 'Processor load over time (whole radio, NavigationServer, decoder program)');
  const cpu = of('cpu');
  if (!cpu.length) steps.push({ group: 'M', id: 'm1', title: T1, state: UNKNOWN, evidence: none, hint: null });
  else {
    const pct = (part, ms) => (part === null || part === undefined ? null : r1(part * 100 / ms));
    for (const l of cpu) rows.cpu.push({ min: min(l.t), radio: l.v.idle === null || l.v.idle === undefined ? null : r1(Math.max(0, 100 - l.v.idle * 100 / (2 * l.ms))), nav: pct(l.v.nav, l.ms), dec: pct(l.v.dec, l.ms) });
    const col = (k) => rows.cpu.map((r) => r[k]).filter((x) => x !== null);
    const say = (k) => { const c = col(k); return c.length ? `${r1(avg(c))} / ${Math.max(...c)}` : '-'; };
    facts.cpu_lines = cpu.length; facts.cpu_radio_avg = col('radio').length ? r1(avg(col('radio'))) : null; facts.cpu_radio_max = col('radio').length ? Math.max(...col('radio')) : null;
    facts.cpu_nav_avg = col('nav').length ? r1(avg(col('nav'))) : null; facts.cpu_dec_avg = col('dec').length ? r1(avg(col('dec'))) : null; facts.cpu_dec_max = col('dec').length ? Math.max(...col('dec')) : null;
    steps.push({ group: 'M', id: 'm1', title: T1, state: PASS, hint: null, evidence: L(
      `${cpu.length} Zeilen; Mittel / groesster Wert: ganzes Radio ${say('radio')} % (beide Kerne zusammen = 100), NavigationServer ${say('nav')} % eines Kerns, Decoder-Programm ${say('dec')} % eines Kerns`,
      `${cpu.length} lines; average / largest: whole radio ${say('radio')} % (both cores together = 100), NavigationServer ${say('nav')} % of one core, decoder program ${say('dec')} % of one core`) });
  }

  // m2: pictures
  const T2 = L('Bilder im Verlauf (vom iPhone, decodiert, neu am Encoder, vom Encoder ausgegeben)', 'Pictures over time (from the iPhone, decoded, new at the encoder, produced by the encoder)');
  const pic = of('pictures');
  if (!pic.length) steps.push({ group: 'M', id: 'm2', title: T2, state: UNKNOWN, evidence: none, hint: null });
  else {
    const per = (n, ms) => (n === null || n === undefined ? null : r1(n * 1000 / ms));
    for (const l of pic) rows.pictures.push({ min: min(l.t), in: per(l.v.in, l.ms), dec: per(l.v.dec, l.ms), fresh: per(l.v.gaps, l.ms), out: per(l.v.out, l.ms),
      work: l.v.dec ? r1((l.v.work_sum || 0) / l.v.dec) : null, gap_max: l.v.gap_max ?? null, gaps200: l.v.gaps200 ?? null, lost: l.v.lost ?? null });
    const moving = rows.pictures.filter((r) => r.in !== null && r.in >= 1);      // a map that stands sends next to nothing: not a low rate
    const col = (k, from) => (from || rows.pictures).map((r) => r[k]).filter((x) => x !== null);
    const worst = rows.pictures.reduce((a, r) => (r.gap_max !== null && (!a || r.gap_max > a.gap_max) ? r : a), null);
    facts.pictures_lines = pic.length; facts.pictures_moving_lines = moving.length;
    facts.in_avg = moving.length ? r1(avg(col('in', moving))) : null; facts.fresh_avg = moving.length ? r1(avg(col('fresh', moving))) : null; facts.fresh_min = moving.length ? Math.min(...col('fresh', moving)) : null;
    facts.work_avg = col('work').length ? r1(avg(col('work'))) : null; facts.gap_max = worst ? worst.gap_max : null; facts.gap_max_min = worst ? worst.min : null;
    facts.lost = col('lost').reduce((x, y) => x + y, 0);
    steps.push({ group: 'M', id: 'm2', title: T2, state: PASS, hint: null, evidence: !moving.length
      ? L(`${pic.length} Zeilen, in keiner kam mindestens 1 Bild/s vom iPhone (stehende Karte oder kein Bild)`, `${pic.length} lines, none with at least 1 picture/s from the iPhone (map standing still, or no picture)`)
      : L(`${pic.length} Zeilen, davon ${moving.length} mit laufendem Bild: im Mittel ${facts.in_avg} Bilder/s vom iPhone, ${facts.fresh_avg} neue Bilder/s am Encoder (schwaechste zwei Minuten: ${facts.fresh_min}); Decoder ${facts.work_avg ?? '-'} ms je Bild; laengste Luecke ${facts.gap_max ?? '-'} ms (bei Minute ${facts.gap_max_min ?? '-'}); verlorene Einheiten ${facts.lost}`,
          `${pic.length} lines, ${moving.length} of them with a running picture: on average ${facts.in_avg} pictures/s from the iPhone, ${facts.fresh_avg} new pictures/s at the encoder (weakest two minutes: ${facts.fresh_min}); decoder ${facts.work_avg ?? '-'} ms per picture; longest gap ${facts.gap_max ?? '-'} ms (at minute ${facts.gap_max_min ?? '-'}); units lost ${facts.lost}`) });
  }

  // m3: delay
  const T3 = L('Verzoegerung im Verlauf (eigener Anteil: vom iPhone-Bild im Bildteil bis in den Puffer des Encoders)', 'Delay over time (own share: from the iPhone picture in the video part to the buffer of the encoder)');
  const del = of('delay');
  if (!del.length) steps.push({ group: 'M', id: 'm3', title: T3, state: UNKNOWN, evidence: none, hint: null });
  else {
    for (const l of del) rows.delay.push({ min: min(l.t), n: l.v.n ?? null, avg: l.v.n ? r1((l.v.sum || 0) / l.v.n) : null, max: l.v.n ? l.v.max ?? null : null });
    const withPics = rows.delay.filter((r) => r.avg !== null);
    const total = del.reduce((a, l) => a + (l.v.n || 0), 0), sum = del.reduce((a, l) => a + (l.v.sum || 0), 0);
    const worst = withPics.reduce((a, r) => (r.max !== null && (!a || r.max > a.max) ? r : a), null);
    facts.delay_lines = del.length; facts.delay_pictures = total; facts.delay_avg = total ? r1(sum / total) : null; facts.delay_max = worst ? worst.max : null; facts.delay_max_min = worst ? worst.min : null;
    steps.push({ group: 'M', id: 'm3', title: T3, state: PASS, hint: null, evidence: !total
      ? L(`${del.length} Zeilen ohne ein Bild`, `${del.length} lines without a picture`)
      : L(`${del.length} Zeilen, ${total} Bilder: im Mittel ${facts.delay_avg} ms, groesster Wert ${facts.delay_max ?? '-'} ms (bei Minute ${facts.delay_max_min ?? '-'}). Encoder, Leitung und Kombi kommen dazu und sind vom Radio aus nicht zu sehen`,
          `${del.length} lines, ${total} pictures: on average ${facts.delay_avg} ms, largest ${facts.delay_max ?? '-'} ms (at minute ${facts.delay_max_min ?? '-'}). Encoder, line and cluster come on top and cannot be seen from the radio`) });
  }
  return { steps, facts, rows };
}

/** The rows of the measurement as a small table (at most MEASURE_ROWS per kind, the newest ones; the cut is named). */
function renderMeasure(rows, lang) {
  const out = [];
  const cell = (x, w) => String(x === null || x === undefined ? '-' : x).padStart(w);
  const part = (title, head, list, line) => {
    if (!list.length) return;
    const shown = list.slice(-MEASURE_ROWS);
    out.push(`  ${title}${list.length > shown.length ? (lang === 'de' ? ` (die letzten ${shown.length} von ${list.length} Zeilen)` : ` (the last ${shown.length} of ${list.length} lines)`) : ''}`, `  ${head}`);
    for (const r of shown) out.push(`  ${line(r)}`);
  };
  part(lang === 'de' ? 'Prozessor (% ; Radio: beide Kerne = 100, sonst: ein Kern = 100)' : 'Processor (% ; radio: both cores = 100, others: one core = 100)',
    `${cell('min', 7)}${cell('radio', 8)}${cell('nav', 8)}${cell('dec', 8)}`, rows.cpu, (r) => `${cell(r.min, 7)}${cell(r.radio, 8)}${cell(r.nav, 8)}${cell(r.dec, 8)}`);
  part(lang === 'de' ? 'Bilder je Sekunde (in = vom iPhone, dec = decodiert, new = neu am Encoder, out = vom Encoder); work = Decoder ms je Bild; gap = laengste Luecke ms' : 'Pictures per second (in = from the iPhone, dec = decoded, new = new at the encoder, out = from the encoder); work = decoder ms per picture; gap = longest gap ms',
    `${cell('min', 7)}${cell('in', 7)}${cell('dec', 7)}${cell('new', 7)}${cell('out', 7)}${cell('work', 7)}${cell('gap', 7)}${cell('>200', 6)}${cell('lost', 6)}`, rows.pictures,
    (r) => `${cell(r.min, 7)}${cell(r.in, 7)}${cell(r.dec, 7)}${cell(r.fresh, 7)}${cell(r.out, 7)}${cell(r.work, 7)}${cell(r.gap_max, 7)}${cell(r.gaps200, 6)}${cell(r.lost, 6)}`);
  part(lang === 'de' ? 'Verzoegerung ms (n = Bilder, avg = Mittel, max = groesster Wert)' : 'Delay ms (n = pictures, avg = average, max = largest)',
    `${cell('min', 7)}${cell('n', 7)}${cell('avg', 7)}${cell('max', 7)}`, rows.delay, (r) => `${cell(r.min, 7)}${cell(r.n, 7)}${cell(r.avg, 7)}${cell(r.max, 7)}`);
  return out;
}

// ---------------------------------------------------------------- report

const MARK = { PASS: '[ OK ]', FAIL: '[FAIL]', UNKNOWN: '[ ?  ]', SKIP: '[ -  ]' };

function renderRun(a, lang) {
  const t = (x) => (typeof x === 'string' ? x : x[lang]);
  const out = [];
  const run = a.run;
  out.push(`=== ${lang === 'de' ? 'Lauf' : 'Run'} ${run.name} ===`);
  const dur = run.seconds !== undefined ? (lang === 'de' ? `etwa ${Math.round(run.seconds / 60)} min (Zyklus ${run.cycle} von ${run.cycleMax})` : `about ${Math.round(run.seconds / 60)} min (cycle ${run.cycle} of ${run.cycleMax})`) : '?';
  // beta.25: FIRST of all: did the protection trip? (read before everything else; the steps p1 and p2)
  out.push('', `--- ${lang === 'de' ? 'Schutz (zuerst lesen: Boot-Schleifen-Schutz und Stufenleiter der CarPlay-Haken)' : 'Protection (read first: boot-loop breaker and the ladder of the CarPlay hooks)'}`);
  a.protection.forEach((s, i) => {
    out.push(`${MARK[s.state]} ${String(i + 1).padStart(2)}. ${t(s.title)}`);
    const ev = t(s.evidence);
    if (ev) out.push(`          ${ev}`);
    if (s.state === FAIL && s.hint) out.push(`          -> ${t(s.hint)}`);
  });
  out.push('');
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
    // never "all fine" below a crash of one of our programs (step p3 of the protection block)
    else if (a.protection.some((s) => s.id === 'p3' && s.state === FAIL)) out.push('', lang === 'de' ? 'Hier ist kein Schritt als FAIL belegt, aber das Systemprotokoll zeigt einen Absturz (siehe oben, Abschnitt Schutz).' : 'No step is proven FAIL here, but the system log shows a crash (see the section Protection above).');
    else out.push('', lang === 'de' ? 'Alle belegbaren Schritte sind in Ordnung.' : 'All provable steps are fine.');
  };
  show(lang === 'de' ? 'Allgemein' : 'General', a.general, a.firstFailGeneral, null);
  if (!run.hasStage) {
    out.push('', lang === 'de' ? '--- Zielfuehrung und Kartenbild: nicht auswertbar (keine Zaehler im Lauf-Ordner; sie gibt es erst ab beta.15).' : '--- Route guidance and map picture: cannot be evaluated (no counters in the run folder; they exist from beta.15 on).');
  } else {
    show(lang === 'de' ? 'Zielfuehrung (Text, Pfeile, Entfernung im Kombi)' : 'Route guidance (text, arrows, distance in the cluster)', a.guidance, a.firstGuidance, a.guidance.find((s) => s.state === UNKNOWN));
    show(lang === 'de' ? 'Kartenbild (CarPlay-Video im Kombi)' : 'Map picture (CarPlay video in the cluster)', a.video, a.firstVideo, a.firstUnknownVideo);
    show(lang === 'de' ? 'Bildqualitaet (Strom, Verluste, Takt; das Kombi selbst sieht das Werkzeug nicht)' : 'Picture quality (stream, losses, pacing; the tool cannot see the cluster itself)', a.quality, a.firstFailQuality, a.quality.find((s) => s.state === UNKNOWN));
    show(lang === 'de' ? 'Zusatzfunktionen (Nachtmodus, Optionen der Anzeige, Ratenbegrenzer, Bildrate, Takt der Schluesselbilder)' : 'Additional functions (night mode, display options, rate limiter, frame rate, key frame pace)', a.extras, a.firstFailExtras, a.extras.find((s) => s.state === UNKNOWN));
    show(lang === 'de' ? 'Kombi-Anzeige (Kartenwechsel, Uebernahme des Werksstroms, Nachtmodus-Haken, Meldungen zwischen den Teilen, HMI-Huelle)' : 'Cluster display (map switch, takeover of the factory stream, night hook, messages between the parts, HMI shell)', a.cluster, a.firstFailCluster, a.cluster.find((s) => s.state === UNKNOWN));
    show(lang === 'de' ? 'Pfeile (native Pfeile im Kombi: Startanfrage, Antwort des iPhones, Relais, HMI, Veroeffentlichung; das Kombi selbst sieht nur ein Mensch)' : 'Arrows (native arrows in the cluster: start request, answer of the iPhone, relay, HMI, publishing; only a person sees the cluster itself)', a.arrows, a.firstFailArrows, a.arrows.find((s) => s.state === UNKNOWN));
  }
  if (run.measure && run.measure.length) {
    show(lang === 'de' ? 'Messung im Verlauf (nur mit Debug-Datei; alle zwei Minuten je eine Zeile Prozessor, Bilder, Verzoegerung)' : 'Measurement over time (only with the debug file; every two minutes one line each of processor, pictures, delay)', a.measure, null, null);
    out.push(...renderMeasure(a.measureRows, lang));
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
  const args = { inputs: [], lang: 'both', json: false, tables: false, conf: null, variant: 'w', fotoZeit: null, fotoEta: null };
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--lang') args.lang = argv[++i];
    else if (a === '--json') args.json = true;
    else if (a === '--tables') args.tables = true;
    else if (a === '--write-conf') args.conf = argv[++i];
    else if (a === '--variant') args.variant = argv[++i];
    else if (a === '--foto-zeit') args.fotoZeit = argv[++i];
    else if (a === '--foto-eta') args.fotoEta = argv[++i];
    else if (a === '-h' || a === '--help') { args.help = true; } else args.inputs.push(a);
  }
  if (args.help || !args.inputs.length) {
    console.log('Aufruf / usage: node tools/diagnose.cjs <lauf-ordner|logs-ordner> [...] [--lang de|en|both] [--json] [--write-conf <datei>] [--tables] [--variant w|tetesh] [--foto-zeit HHMM] [--foto-eta HHMM]');
    console.log('  --foto-zeit HHMM  Uhrzeit im Kombi auf dem Foto: druckt die Zeilen der HMI-Spur um diese Zeit (Schritt f11) / clock time in the cluster on the photo: prints the HMI trace lines around it (step f11)');
    console.log('  --foto-eta HHMM   Ankunftszeit im Kombi auf dem Foto: Vergleich mit Radiouhr + Restzeit der Spur (Schritt f12) / arrival time in the cluster on the photo: compared with radio clock + remaining time of the trace (step f12)');
    return args.help ? 0 : 2;
  }
  for (const [flag, value] of [['--foto-zeit', args.fotoZeit], ['--foto-eta', args.fotoEta]]) {
    if (value !== null && parseHHMM(value) === null) { console.error(`${flag}: HHMM erwartet (zum Beispiel 1435) / expected HHMM (for example 1435)`); return 2; }
  }
  if (args.variant !== 'w' && args.variant !== 'tetesh') { console.error('--variant: w (Voreinstellung / default) oder / or tetesh'); return 2; }
  const runs = findRuns(args.inputs);
  if (!runs.length) { console.error('Keine Lauf-Ordner gefunden / no run folders found (erwartet: sd_lauf<N>_<KENNUNG> mit herzschlag.txt oder hook_mst2-eu-*, oder logs-from-menu/run-N mit mst2-eu-*).'); return 1; }
  const results = runs.map((run, i) => analyse(run, i < runs.length - 1 && runs[i + 1].number !== null && run.number !== null && path.dirname(runs[i + 1].dir) === path.dirname(run.dir), { fotoZeit: args.fotoZeit, fotoEta: args.fotoEta }));
  if (args.json) {
    console.log(JSON.stringify(results.map((r) => ({ run: r.run.name, fromMenu: r.run.fromMenu, measure: r.measureFacts, seconds: r.run.seconds ?? null, protection: { ...r.protectionFacts, verdict: r.protection[0].state, confirm: r.protection[1].state }, firstFailProtection: r.firstFailProtection && r.firstFailProtection.id, firstFailGeneral: r.firstFailGeneral && r.firstFailGeneral.id, firstFailGuidance: r.firstGuidance && r.firstGuidance.id, firstFailVideo: r.firstVideo && r.firstVideo.id, firstFailQuality: r.firstFailQuality && r.firstFailQuality.id, steps: [...r.protection, ...r.general, ...r.guidance, ...r.video, ...r.quality, ...r.extras, ...r.cluster, ...r.arrows].map((s) => ({ id: s.id, state: s.state })), quality: r.qualityFacts, extras: r.extrasFacts, firstFailExtras: r.firstFailExtras && r.firstFailExtras.id, cluster: r.clusterFacts, firstFailCluster: r.firstFailCluster && r.firstFailCluster.id, arrows: r.arrowsFacts, firstFailArrows: r.firstFailArrows && r.firstFailArrows.id, profile: r.profile })), null, 2));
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

module.exports = { parseMeasure, evaluateMeasure, findRuns, parseStage, parseEvents, parseJournal, parseApJournal, parseApLog, cycleSeconds, deriveProfile, confText, readPat, readPmt, analyse, evaluateProtection, evaluateQuality, evaluateExtras, evaluateCluster, evaluateArrows, decodeStateSeq, parseHmiTrace, parseRgiTrace, parseHHMM, radioYear, linesNearPhoto, factoryParamSets, findRuns, loadRun, PASS, FAIL, UNKNOWN, SKIP };
if (require.main === module) process.exitCode = main(process.argv.slice(2));
