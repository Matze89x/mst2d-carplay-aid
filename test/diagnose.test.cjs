'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { execFileSync } = require('node:child_process');
const d = require('../tools/diagnose.cjs');

const TOOL = path.join(__dirname, '..', 'tools', 'diagnose.cjs');

const MADE = [];   // every folder made here is removed at the end: nothing is left in the temporary directory
function tmp() { const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'diag-')); MADE.push(dir); return dir; }
test.after(() => { for (const dir of MADE) fs.rmSync(dir, { recursive: true, force: true }); });
function stage(part, values, t = 5000) { return `# mst2-eu stage v1 ${part} t=${t}\n` + Object.entries(values).map(([k, v]) => `${k}=${v}`).join('\n') + '\n'; }
function write(dir, name, text) { fs.mkdirSync(dir, { recursive: true }); fs.writeFileSync(path.join(dir, name), text); }

const AIR_OK = { hook_enabled: 1, info_calls: 2, info_with_display: 2, setup_calls: 1, setup_with_alt_stream: 1, master_key_at_setup: 1, receiver_started: 1, receiver_failed: 0, receiver_fail_code: 0, phone_connected_to_stream_port: 1, socket_reads: 400, receiver_end_reason: 0, ingress_begins: 1, bytes_fed: 900000, feed_errors: 0, screen_packets: 600, video_configs: 1, video_config_errors: 0, avc_profile: 66, avc_level: 31, video_frames_seen: 590, frames_published: 580, key_frames_published: 6, frames_dropped_before_key: 0, frame_errors: 0, other_errors: 0, keepalives: 3, largest_frame_bytes: 41000, last_frame_bytes: 1800 };
const GATE_OK = { iso_opens: 1, iso_fd_known: 1, worker_started: 1, slot_mapped: 1, clock_ok: 1, profile_u: 0, conf_state: 0, conf_error_line: 0, conf_keys: 0, access_units: 580, access_units_key: 6, access_units_waiting_for_key: 0, access_units_without_isotx: 0, sessions: 1, blocks_written_total: 5000, u_blocks_written: 0, video_packets: 9000, null_packets: 150000, queue_now: 3, queue_max: 120, largest_au_packets: 230, queue_overflows: 0, write_failures: 0, clock_resyncs: 0, map_ownership_on: 1, map_ownership_off: 0, map_ownership_now: 1, first_block_ms: 61000, last_stop_reason: 0, stop_slot_reset: 0, stop_phone_stopped: 0, stop_no_frames_2s: 0, stop_write_failed: 0, stop_packetizer: 0, stop_kill_switch: 0, stop_isotx_closed: 0 };
const RGI_OK = { iap2_log_opened: 1, iap2_log_open_failed: 0, iap2_log_bytes_read: 5000, route_messages_applied: 40, route_messages_not_applied: 0, last_message_id: 20992, route_active: 1, iap2_log_restarts: 0 };
const HMI_OK = { bundle_started: 1, reader_rounds: 300, state_reads_ok: 200, state_reads_failed: 100, state_changes: 40, state_published: 60, state_stale_resets: 0, publish_ok: 60, publish_errors: 0, video_header_ok: 280, video_header_bad: 20, video_sequence_changes: 250, video_active_now: 1, video_stale_resets: 0, map_hide_sent: 30, map_show_sent: 0, map_dispatch_errors: 0, kill_switch_seen: 0, boot_confirmed: 1 };
const EVENTS_OK = [
  't=0 airplay init: CarPlay hooks installed (info, setup, teardown)',
  't=100 ipod identification: route guidance component offered to the phone',
  't=900 rgisend 0x5200 start request sent to the phone, attempt 1',
  't=60000 airplay phone asked /info: our display was offered',
  't=61000 gate first block written: map ownership taken from the factory',
].join('\n') + '\n';

function makeRun(root, name, { air = AIR_OK, gate = GATE_OK, rgi = RGI_OK, hmi = HMI_OK, events = EVENTS_OK, cycle = 100, journal = 'J1 O 00 - 5483\n', guard = 'guard gate: isoTX opened: worker running\n', apJournal = null, apLog = null, apLogOld = null, date = 'Sun Feb 01 07:05:52 UTC 2015' } = {}) {
  const dir = path.join(root, name);
  write(dir, 'herzschlag.txt', `Zyklus=${cycle} von 800\n${date}\n`);
  if (air) write(dir, 'hook_mst2-eu-stage-airplay.txt', stage('airplay', air));
  if (gate) write(dir, 'hook_mst2-eu-stage-gate.txt', stage('gate', gate));
  if (rgi) write(dir, 'hook_mst2-eu-stage-rgi.txt', stage('rgi', rgi));
  if (hmi) write(dir, 'hook_mst2-eu-stage-hmi.txt', stage('hmi', hmi));
  if (events !== null) write(dir, 'hook_mst2-eu-stage-events.log', events);
  if (journal !== null) write(dir, 'journal_boot.txt', journal);
  if (guard !== null) write(dir, 'hook_mst2-eu-rgi.log', guard);
  if (apJournal !== null) write(dir, 'journal_ap.txt', apJournal);
  if (apLog !== null) write(dir, 'protokoll_ap.txt', apLog);
  if (apLogOld !== null) write(dir, 'protokoll_ap_alt.txt', apLogOld);
  return dir;
}

test('stage files, events and the journal are parsed', () => {
  const s = d.parseStage(stage('gate', { a: 1, b_c: 22 }, 77));
  assert.equal(s.part, 'gate'); assert.equal(s.t, 77); assert.deepEqual(s.values, { a: 1, b_c: 22 });
  assert.equal(d.parseStage('garbage'), null); assert.equal(d.parseStage(null), null);
  const e = d.parseEvents('t=5 gate first block written\nt=6 gate map stream: PMT PID 16\nt=7 airplay video config n=4 hex=01424d1f\nnoise\n');
  assert.equal(e.length, 3);
  assert.deepEqual([e[1].text, e[1].number], ['map stream: PMT PID', 16]);
  assert.equal(e[2].hex, '01424d1f'); assert.equal(e[0].number, null);
  // the same test vectors as the C and Java sides of the journal
  assert.equal(d.parseJournal('J1 O 00 - 5483\n').valid, true);
  assert.equal(d.parseJournal('J1 P 02 - 7882\n').boots, 2);
  assert.equal(d.parseJournal('J1 T 04 B 50CF\n').phase, 'T');
  assert.equal(d.parseJournal('J1 P 02 - 7883\n').valid, false);
  assert.equal(d.parseJournal('rubbish').valid, false);
  assert.equal(d.cycleSeconds(120), 600); assert.equal(d.cycleSeconds(121), 615); assert.equal(d.cycleSeconds(1), 5);
});

test('a complete run: no failing step, the cluster stays a question for a person', () => {
  const root = tmp();
  makeRun(root, 'sd_lauf1_AAAA0001');
  const [run] = d.findRuns([root]);
  const a = d.analyse(run, false);
  assert.equal(a.firstGuidance, null); assert.equal(a.firstVideo, null); assert.equal(a.firstFailGeneral, null);
  const state = (id) => [...a.general, ...a.guidance, ...a.video].find((s) => s.id === id).state;
  assert.equal(state('b17'), d.PASS); assert.equal(state('b20'), d.PASS); assert.equal(state('b21'), d.UNKNOWN);
});

test('the first failing step is named, later steps are not reached', () => {
  const root = tmp();
  makeRun(root, 'sd_lauf1_AAAA0001', { air: { ...AIR_OK, master_key_at_setup: 0, receiver_started: 0, receiver_failed: 1, receiver_fail_code: 1, phone_connected_to_stream_port: 0, socket_reads: 0, bytes_fed: 0, screen_packets: 0, video_configs: 0, video_frames_seen: 0, frames_published: 0, key_frames_published: 0 }, gate: null });
  const a = d.analyse(d.findRuns([root])[0], false);
  assert.equal(a.firstVideo.id, 'b5');
  const after = a.video.slice(a.video.indexOf(a.firstVideo) + 1);
  assert.ok(after.every((s) => s.state === d.SKIP), 'every later step is SKIP');
  assert.ok(a.firstGuidance === null, 'the guidance chain is judged by itself');
});

test('a closed socket / refused receiver names its reason', () => {
  const root = tmp();
  makeRun(root, 'sd_lauf1_AAAA0001', { air: { ...AIR_OK, receiver_started: 0, receiver_failed: 1, receiver_fail_code: 4 }, gate: null });
  const a = d.analyse(d.findRuns([root])[0], false);
  assert.equal(a.firstVideo.id, 'b6');
  assert.match(a.firstVideo.hint.en, /socket/i);
});

test('frames ready but no counters of the video part: the radio never opened isoTX', () => {
  const root = tmp();
  makeRun(root, 'sd_lauf1_AAAA0001', { gate: null });
  const a = d.analyse(d.findRuns([root])[0], false);
  assert.equal(a.firstVideo.id, 'b13');
  assert.match(a.firstVideo.evidence.en, /isoTX/);
});

test('isoTX opened, but writing fails: counted as a failure with a hint', () => {
  const root = tmp();
  makeRun(root, 'sd_lauf1_AAAA0001', { gate: { ...GATE_OK, blocks_written_total: 0, write_failures: 2, stop_write_failed: 2, map_ownership_on: 0, map_ownership_now: 0 } });
  const a = d.analyse(d.findRuns([root])[0], false);
  assert.equal(a.firstVideo.id, 'b16');
  assert.ok(a.firstVideo.hint.de.length > 10);
});

test('a refused settings file and a missing clock are shown', () => {
  const root = tmp();
  makeRun(root, 'sd_lauf1_AAAA0001', { gate: { ...GATE_OK, clock_ok: 0, profile_u: 1, conf_state: 101, conf_error_line: 2 } });
  const a = d.analyse(d.findRuns([root])[0], false);
  const b15 = a.video.find((s) => s.id === 'b15');
  assert.match(b15.evidence.en, /REFUSED \(status 1, line 2\)/);
  assert.match(b15.evidence.en, /NO \(profile U\)/);
});

test('the guidance chain finds the part that did not answer', () => {
  const root = tmp();
  makeRun(root, 'sd_lauf1_AAAA0001', { rgi: { ...RGI_OK, iap2_log_opened: 0, iap2_log_open_failed: 12, iap2_log_bytes_read: 0, route_messages_applied: 0 }, hmi: { ...HMI_OK, state_changes: 0, publish_ok: 0 } });
  const a = d.analyse(d.findRuns([root])[0], false);
  assert.equal(a.firstGuidance.id, 'a3');
});

test('a tripped breaker and a switched-off part are failures of the general part', () => {
  const root = tmp();
  makeRun(root, 'sd_lauf1_AAAA0001', { journal: 'J1 T 04 B 50CF\n', guard: 'guard gate: boot-loop breaker: part off for this boot\n' });
  const a = d.analyse(d.findRuns([root])[0], false);
  assert.equal(a.general.find((s) => s.id === 'journal').state, d.FAIL);
  assert.equal(a.general.find((s) => s.id === 'guard').state, d.FAIL);
});

test('beta.18: the journal of the hook levels is parsed with the same check value as the C code, a damaged one is refused', () => {
  // the literals of native/delphi-qnx/test/ap_host.c
  const p = d.parseApJournal('A1 1 3 0 0 07 6FD2\n');
  assert.deepEqual([p.valid, p.level, p.cap, p.strikes, p.open, p.starts], [true, '1', 3, 0, false, 7]);
  const x = d.parseApJournal('A1 X 0 9 1 99 AD07\n');
  assert.deepEqual([x.valid, x.level, x.cap, x.strikes, x.open, x.starts], [true, 'X', 0, 9, true, 99]);
  assert.equal(d.parseApJournal('A1 0 3 0 0 00 BC38\n').valid, true);
  assert.equal(d.parseApJournal('A1 2 2 1 0 12 F1F9\n').valid, true);
  assert.equal(d.parseApJournal('A1 1 3 0 0 07 6FD3\n').valid, false);   // one digit of the check value off
  assert.equal(d.parseApJournal('A1 4 3 0 0 07 6FD2\n').valid, false);   // no such level
  assert.equal(d.parseApJournal('rubbish').valid, false);
  assert.equal(d.parseApJournal(null), null);
  const log = d.parseApLog('s01 t=0 L0 start: journal read\n', 's01 t=5000 L0 attempt GOOD: the connection stayed up, seconds 20\nnoise\n');
  assert.equal(log.length, 2);
  assert.deepEqual([log[1].starts, log[1].t, log[1].level, log[1].text, log[1].number], [1, 5000, '0', 'attempt GOOD: the connection stayed up, seconds', 20]);
});

test('beta.18: the levels row - a good ladder passes, a lowered cap, a bad connection or the off state fail with the reason', () => {
  const row = (opts) => {
    const root = tmp();
    makeRun(root, 'sd_lauf1_AAAA0001', opts);
    return d.analyse(d.findRuns([root])[0], false).general.find((s) => s.id === 'levels');
  };
  assert.equal(row({}).state, d.UNKNOWN);   // a card from before beta.18 has no such file
  const good = row({ apJournal: 'A1 2 3 0 0 03 ' + '0000' + '\n', apLog: null });
  assert.equal(good.state, d.FAIL);   // the check value is wrong: refused, and the row says so
  assert.match(good.evidence.de, /ungueltig/);
  const ok = row({ apJournal: 'A1 1 3 0 0 07 6FD2\n', apLog: 's07 t=0 L0 start: journal read\ns07 t=9000 L0 attempt GOOD: the connection stayed up, seconds 33\n' });
  assert.equal(ok.state, d.PASS);
  assert.match(ok.evidence.de, /Stufe 1 \(Obergrenze 3\)/);
  assert.match(ok.evidence.de, /1 gut, 0 schlecht, 0x ohne Ende/);
  assert.match(ok.evidence.en, /next connection at level 1 \(cap 3\)/);
  assert.match(ok.evidence.en, /last connection good after 33 s/);
  const lowered = row({ apJournal: 'A1 2 2 1 0 12 F1F9\n', apLog: 's11 t=0 L3 start: two strikes in a row: the level went one down\ns11 t=8000 L3 attempt BAD: the phone ended the connection too soon, seconds 4\n' });
  assert.equal(lowered.state, d.FAIL);
  assert.match(lowered.evidence.de, /1 schlecht/);
  assert.match(lowered.hint.en, /cap blocks the failed level/);
  const off = row({ apJournal: 'A1 X 0 9 1 99 AD07\n', apLog: 's99 t=0 L0 start: the last attempt never ended (crash, reset, or power off in the first seconds): one strike counted, strikes now 2\n' });
  assert.equal(off.state, d.FAIL);
  assert.match(off.evidence.de, /Stufe AUS/);
  assert.match(off.evidence.de, /1x ohne Ende \(Absturz\/Reset\)/);
  assert.match(off.hint.en, /hooks are OFF/);
  // the older log file is read first
  const both = row({ apJournal: 'A1 1 3 0 0 07 6FD2\n', apLogOld: 's05 t=7000 L0 attempt GOOD: the connection stayed up, seconds 40\n', apLog: 's06 t=0 L1 start: journal read\n' });
  assert.match(both.evidence.en, /last connection good after 40 s/);
});

test('beta.18: hooks left out by the journal show up as the reason of step b1', () => {
  const root = tmp();
  makeRun(root, 'sd_lauf1_AAAA0001', {
    air: { ...AIR_OK, hook_enabled: 0, hook_resolve_code: 9, info_calls: 0 },
    events: 't=0 airplay init: the attempt journal cannot be read and written: the CarPlay hooks are not installed, the radio runs stock CarPlay\n',
  });
  const a = d.analyse(d.findRuns([root])[0], false);
  const b1 = a.video.find((s) => s.id === 'b1');
  assert.equal(b1.state, d.FAIL);
  assert.match(b1.evidence.en, /journal is not usable/);
});

test('a folder of beta.14 (no stage files) is reported as such, not as a failing chain', () => {
  const root = tmp();
  makeRun(root, 'sd_lauf1_AAAA0001', { air: null, gate: null, rgi: null, hmi: null, events: null });
  const a = d.analyse(d.findRuns([root])[0], false);
  assert.equal(a.general.find((s) => s.id === 'stage').state, d.FAIL);
  assert.ok([...a.guidance, ...a.video].every((s) => s.state !== d.FAIL));
});

test('a following run means the radio restarted: step 20 fails and names the first block time', () => {
  const root = tmp();
  makeRun(root, 'sd_lauf1_AAAA0001');
  makeRun(root, 'sd_lauf2_BBBB0002', { cycle: 5 });
  const out = JSON.parse(execFileSync(process.execPath, [TOOL, root, '--json']).toString());
  assert.equal(out.length, 2);
  assert.equal(out[0].steps.find((s) => s.id === 'b20').state, 'FAIL');
  assert.notEqual(out[1].steps.find((s) => s.id === 'b20').state, 'FAIL');
});

test('the report is German and English and never throws on empty or binary files', () => {
  const root = tmp();
  const dir = makeRun(root, 'sd_lauf1_AAAA0001');
  fs.writeFileSync(path.join(dir, 'hook_mst2-eu-stage-events.log'), Buffer.from([0, 255, 1, 2, 3, 10, 116, 61, 10]));
  fs.writeFileSync(path.join(dir, 'hook_mst2-eu-stage-hmi.txt'), '');
  const text = execFileSync(process.execPath, [TOOL, root]).toString();
  assert.match(text, /DEUTSCH/); assert.match(text, /ENGLISH/); assert.match(text, /ERSTER FEHLSCHRITT|Alle belegbaren Schritte|erster Schritt ohne Daten/);
  const empty = tmp();
  fs.mkdirSync(path.join(empty, 'sd_lauf1_EEEE0001'));
  fs.writeFileSync(path.join(empty, 'sd_lauf1_EEEE0001', 'herzschlag.txt'), 'xx');
  assert.doesNotThrow(() => execFileSync(process.execPath, [TOOL, empty, '--lang', 'en']));
  assert.throws(() => execFileSync(process.execPath, [TOOL, tmp()], { stdio: 'pipe' }));
});

// ---- the factory capture

function tsPacket(pid, pusi, payload) {
  const p = Buffer.alloc(188, 0xff);
  p[0] = 0x47; p[1] = (pusi ? 0x40 : 0) | ((pid >> 8) & 0x1f); p[2] = pid & 0xff; p[3] = 0x10;
  payload.copy(p, 4);
  return p;
}
function patPacket(pmtPid) {
  const s = Buffer.from([0, 0, 0xb0, 0x0d, 0, 1, 0xc1, 0, 0, 0, 1, 0xe0 | (pmtPid >> 8), pmtPid & 0xff, 0, 0, 0, 0]);   // pointer field, then the section
  return tsPacket(0, true, s);
}
function pmtPacket(pmtPid, pcrPid, videoPid, withDescriptor) {
  const es = withDescriptor ? [0x28, 4, 0x42, 0xc0, 0x1f, 0x3f] : [];
  const body = [2, 0xb0, 0, 0, 1, 0xc1, 0, 0, 0xe0 | (pcrPid >> 8), pcrPid & 0xff, 0xf0, 0, 0x1b, 0xe0 | (videoPid >> 8), videoPid & 0xff, 0xf0, es.length, ...es, 0, 0, 0, 0];
  body[2] = body.length - 3;
  return tsPacket(pmtPid, true, Buffer.from([0, ...body]));
}
function captureText({ pmtPid = 0x10, pcrPid = 0x1000, videoPid = 0x11, blockMs = 13, packets = 34, lead = 320, withDts = true, rai = 0, psiEvery = 0, clock = 'ok' } = {}) {
  const lines = [`# mst2-eu factory-stream capture v1: structure only (headers), no picture data. clock=${clock}`, 'O t=0 slot=0 iso=1',
    `B t=0 what=PAT pid=0 n=188 hex=${patPacket(pmtPid).toString('hex')}`, `B t=0 what=PMT pid=${pmtPid.toString(16)} n=188 hex=${pmtPacket(pmtPid, pcrPid, videoPid, true).toString('hex')}`];
  let pcr = 27000000 * 5;
  for (let i = 0; i < 60; i++) {
    const t = i * blockMs;
    const hasPat = i === 0 || (psiEvery && i % psiEvery === 0);
    lines.push(`W t=${t} slot=0 n=${packets * 188} seg=1 pk=${packets} sync=0 left=0 cc=0 bad=0 nosync=0 pids=${hasPat ? '0:1,' + pmtPid.toString(16) + ':1,' : ''}${pcrPid.toString(16)}:1,${videoPid.toString(16)}:${i % 3 ? 5 : 20},1fff:${packets - 8}`);
    lines.push(`C t=${t} pid=${pcrPid.toString(16)} pcr=${pcr} pk=0 disc=0`);
    if (i % 3 === 0) lines.push(`P t=${t} pid=${videoPid.toString(16)} sid=e0 pts=${Math.round(pcr / 300 + lead * 90)}${withDts ? ` dts=${Math.round(pcr / 300 + lead * 90)}` : ' dts=-'} f=${withDts ? 3 : 2} rai=${rai} len=0 pk=3 nal=${i % 9 === 0 ? '7,8,5' : '1'}`);
    pcr += blockMs * 27000;
  }
  return lines.join('\n') + '\n';
}

test('PAT and PMT packets are read', () => {
  assert.equal(d.readPat(patPacket(0x10)), 0x10);
  const pmt = d.readPmt(pmtPacket(0x10, 0x1000, 0x11, true));
  assert.equal(pmt.pcr, 0x1000); assert.deepEqual(pmt.streams.map((s) => [s.type, s.pid]), [[0x1b, 0x11]]); assert.equal(pmt.descriptorBytes, 6);
  assert.equal(d.readPat(Buffer.alloc(10)), null); assert.equal(d.readPmt(Buffer.alloc(188)), null);
});

test('the numbers of the factory stream are derived from the capture', () => {
  const p = d.deriveProfile(captureText());
  assert.equal(p.ok, true);
  assert.deepEqual([p.derived.pat_pid, p.derived.pmt_pid, p.derived.pcr_pid, p.derived.video_pid], [0, 0x10, 0x1000, 0x11]);
  assert.equal(p.derived.block_ms, 13); assert.equal(p.derived.block_packets, 34); assert.equal(p.derived.lead_ms, 320);
  assert.equal(p.derived.pes_dts, 1); assert.equal(p.derived.psi_repeat, 0); assert.equal(p.derived.pmt_descriptors, 1);
});

// the real capture of the tester's radio (beta.15): every TS packet is written as 4 bytes + 184 bytes, in bursts; only a few clock marks, far apart
function fragmentedCaptureText() {
  const lines = ['# mst2-eu factory-stream capture v1: structure only (headers, timestamps, PAT/PMT, SPS/PPS), no picture data. clock=ok', 'O t=0 slot=0 iso=1',
    `B t=50 what=PAT pid=0 n=188 hex=${patPacket(0x10).toString('hex')}`, `B t=50 what=PMT pid=10 n=188 hex=${pmtPacket(0x10, 0x1000, 0x11, true).toString('hex')}`];
  for (const pid of ['0:1', '10:1', '1000:1']) lines.push(`W t=50 slot=0 n=188 seg=1 pk=1 sync=0 left=0 cc=0 bad=0 nosync=0 pids=${pid}`);
  lines.push('C t=50 pid=1000 pcr=13266234000 pk=0 disc=0');
  for (let i = 0; i < 120; i++) { const t = 50 + (i >> 5); lines.push(`W t=${t} slot=0 n=4 seg=1 pk=0 sync=0 left=4 cc=0 bad=0 nosync=0 pids=`, `W t=${t} slot=0 n=184 seg=1 pk=0 sync=none left=0 cc=0 bad=0 nosync=1 pids=`); }
  lines.push('C t=78102 pid=1000 pcr=15373611000 pk=0 disc=0', 'C t=138132 pid=1000 pcr=16994448000 pk=0 disc=0', 'C t=410142 pid=1000 pcr=24338718000 pk=0 disc=0');
  return lines.join('\n') + '\n';
}

test('a capture whose writes are fragmented gives PIDs and descriptors, never block numbers made of noise', () => {
  const p = d.deriveProfile(fragmentedCaptureText());
  assert.equal(p.ok, true);
  assert.deepEqual([p.derived.pat_pid, p.derived.pmt_pid, p.derived.pcr_pid, p.derived.video_pid], [0, 0x10, 0x1000, 0x11]);
  assert.equal(p.derived.pmt_descriptors, 1);
  for (const k of ['block_packets', 'block_ms', 'psi_repeat', 'lead_ms']) assert.equal(p.derived[k], undefined, `${k} must not be invented`);
  assert.ok(p.notes.some((n) => /pieces/.test(n)), 'the reason is named');
  const text = d.confText(p, true);
  assert.ok(!/^(block_packets|block_ms|psi_repeat|lead_ms)=/m.test(text));
  // the alternative file still brings the pacing of its own
  const alt = d.confText(p, false, 'tetesh');
  assert.match(alt, /^block_packets=34$/m); assert.match(alt, /^lead_ms=840$/m);
});

test('numbers outside what the parser of the radio accepts are dropped, not written', () => {
  const p = d.deriveProfile(captureText({ blockMs: 250, packets: 70 }));
  assert.equal(p.derived.block_ms, undefined); assert.equal(p.derived.block_packets, undefined);
  assert.ok(p.notes.some((n) => /dropped/.test(n)));
});

test('another radio: other PIDs, no DTS, a repeated PAT, another block time are derived as they are', () => {
  const p = d.deriveProfile(captureText({ pmtPid: 0x100, pcrPid: 0x101, videoPid: 0x102, blockMs: 20, packets: 40, lead: 200, withDts: false, rai: 1, psiEvery: 10 }));
  assert.deepEqual([p.derived.pmt_pid, p.derived.pcr_pid, p.derived.video_pid], [0x100, 0x101, 0x102]);
  assert.equal(p.derived.block_ms, 20); assert.equal(p.derived.block_packets, 40); assert.equal(p.derived.lead_ms, 200);
  assert.equal(p.derived.pes_dts, 0); assert.equal(p.derived.key_rai, 1); assert.equal(p.derived.psi_repeat, 10);
});

test('the settings file text has only lines the C parser accepts', () => {
  const p = d.deriveProfile(captureText());
  const text = d.confText(p, false);
  const known = new Set(['profile', 'pat_pid', 'pmt_pid', 'pcr_pid', 'video_pid', 'block_packets', 'block_ms', 'psi_repeat', 'lead_ms', 'pes_dts', 'key_rai', 'pmt_descriptors', 'pat_hex', 'pmt_hex']);
  const lines = text.split('\n').filter((l) => l && !l.startsWith('#'));
  assert.ok(lines.length >= 10);
  for (const line of lines) { const m = /^([a-z_]+)=(\S+)$/.exec(line); assert.ok(m, line); assert.ok(known.has(m[1]), line); if (/_pid$/.test(m[1])) assert.match(m[2], /^0x[0-9a-f]+$/); else if (!/_hex$|^profile$/.test(m[1])) assert.match(m[2], /^\d+$/); }
  assert.ok(!/^pat_hex=/m.test(text) && /^# pat_hex=[0-9a-f]{376}$/m.test(text), 'tables are off by default');
  const withTables = d.confText(p, true);
  assert.match(withTables, /^pat_hex=[0-9a-f]{376}$/m); assert.match(withTables, /^pmt_hex=[0-9a-f]{376}$/m);
});

test('the tetesh-like variant changes only the pacing, keeps PIDs and takes the tables over', () => {
  const p = d.deriveProfile(captureText({ pmtPid: 0x100, pcrPid: 0x101, videoPid: 0x102, blockMs: 20, packets: 26, lead: 0, withDts: false, rai: 0, psiEvery: 0 }));
  const std = d.confText(p, false);
  const alt = d.confText(p, false, 'tetesh');
  assert.match(std, /^block_packets=26$/m); assert.match(std, /^lead_ms=0$/m);
  for (const [k, v] of [['block_packets', 34], ['block_ms', 13], ['lead_ms', 840], ['pes_dts', 1], ['psi_repeat', 3], ['pmt_descriptors', 1]]) assert.match(alt, new RegExp(`^${k}=${v}$`, 'm'), k);
  assert.match(alt, /^pmt_pid=0x100$/m); assert.match(alt, /^pcr_pid=0x101$/m); assert.match(alt, /^video_pid=0x102$/m);
  assert.match(alt, /^pat_hex=[0-9a-f]{376}$/m, 'the tables come along without --tables'); assert.match(alt, /^pmt_hex=[0-9a-f]{376}$/m);
  assert.match(alt, /ALTERNATIV/); assert.ok(!/ALTERNATIV/.test(std));
  assert.equal(p.derived.block_packets, 26, 'the derived numbers are not changed in place');
  assert.equal(d.confText(p, true, 'w'), d.confText(p, true), 'variant w is the standard file');
});

test('no capture, a capture without a clock, and garbage', () => {
  assert.equal(d.deriveProfile(null).ok, false);
  assert.equal(d.deriveProfile('hello').ok, false);
  const p = d.deriveProfile(captureText({ clock: 'none' }));
  assert.ok(p.notes.some((n) => /clock/.test(n)));
  assert.equal(p.derived.block_ms, 13, 'the PCR still gives the block time');
});

test('--write-conf writes the file from the capture of the last run that has one', () => {
  const root = tmp();
  const dir = makeRun(root, 'sd_lauf1_AAAA0001');
  fs.writeFileSync(path.join(dir, 'hook_mst2-eu-factory-ts.log'), captureText());
  const target = path.join(root, 'out.conf');
  execFileSync(process.execPath, [TOOL, root, '--write-conf', target, '--lang', 'en'], { stdio: 'pipe' });
  assert.match(fs.readFileSync(target, 'utf8'), /^profile=w$/m);
  assert.match(fs.readFileSync(target, 'utf8'), /^block_ms=13$/m);
});

// ---- the file the tool writes is accepted by the C parser that runs in the radio (needs a C compiler; skipped without one)
function haveClang() { try { execFileSync('clang', ['--version'], { stdio: 'pipe' }); return true; } catch { return false; } }
test('the written settings file is accepted by the parser of the radio (dcc_tsconf.h)', { skip: !haveClang() && 'no clang' }, () => {
  const root = tmp();
  const dir = makeRun(root, 'sd_lauf1_AAAA0001');
  fs.writeFileSync(path.join(dir, 'hook_mst2-eu-factory-ts.log'), captureText({ pmtPid: 0x100, pcrPid: 0x101, videoPid: 0x102, blockMs: 20, packets: 40, lead: 200, withDts: false, psiEvery: 10 }));
  const exe = path.join(root, 'conf_file_check');
  const native = path.join(__dirname, '..', 'native', 'video');
  execFileSync('clang', ['-std=gnu99', '-Wall', '-Wextra', '-Werror', `-I${path.join(native, 'include')}`, '-o', exe, path.join(native, 'tests', 'conf_file_check.c'), path.join(native, 'src', 'dcc_tsf.c')], { stdio: 'pipe' });
  for (const tables of [false, true]) {
    const target = path.join(root, tables ? 'tables.conf' : 'numbers.conf');
    execFileSync(process.execPath, [TOOL, root, '--write-conf', target, '--lang', 'en', ...(tables ? ['--tables'] : [])], { stdio: 'pipe' });
    const text = execFileSync(exe, tables ? [target, '--tables-required'] : [target]).toString();
    assert.match(text, /status=0 line=0/); assert.match(text, /pmt=0x100 pcr=0x101 video=0x102 packets=40 ms=20 lead90k=18000/);
    assert.match(text, tables ? /tables=1/ : /tables=0/);
  }
  // the tetesh-like variant: accepted by the same parser, with tables, 34 packets, 13 ms, lead 840 ms = 75600 ticks of 90 kHz
  const alt = path.join(root, 'alt.conf');
  execFileSync(process.execPath, [TOOL, root, '--write-conf', alt, '--variant', 'tetesh', '--lang', 'en'], { stdio: 'pipe' });
  const altText = execFileSync(exe, [alt, '--tables-required']).toString();
  assert.match(altText, /status=0 line=0/); assert.match(altText, /pmt=0x100 pcr=0x101 video=0x102 packets=34 ms=13 lead90k=75600 tables=1/);
  assert.throws(() => execFileSync(process.execPath, [TOOL, root, '--write-conf', path.join(root, 'bad.conf'), '--variant', 'nonsense'], { stdio: 'pipe' }));
});

test('beta.17 counters: hook layers with their steps, the schema, showUI and PlatformControl show up in the evidence', () => {
  const root = tmp();
  const air = {
    ...AIR_OK,
    hook_got_mask: 11, hook_patch_mask: 4, hook_calls_via_got: 7, hook_calls_via_patch: 1, hook_slots_changed: 0,
    hook_got_step_info: 0, hook_got_kind_info: 1, hook_got_step_setup: 0, hook_got_kind_setup: 2,
    hook_got_step_teardown: 6, hook_got_errno_teardown: 13, hook_got_value_teardown: 0,
    hook_patch_step_teardown: 0, hook_patch_flags_teardown: 1,
    hook_got_step_platform: 0, hook_got_kind_platform: 1,
    info_schema_a: 1, info_schema_b: 1, info_schema_c: 2, alt_stream_schema_a: 0, alt_stream_schema_b: 0, alt_stream_schema_c: 1, schema_sticky: 3, schema_cursor: 0, schema_file: 0,
    platform_control_calls: 9, platform_suggest_ui: 2, platform_suggest_ui_made_ok: 2, platform_suggest_ui_stock_status: 4294960582,
    send_command_ready: 1, control_started: 1, control_start_failed: 0,
    showui_sent: 2, showui_refused: 0, showui_completed_ok: 1, showui_completed_failed: 1, showui_last_status: 0, keyframe_sent: 1, keyframe_completed_ok: 1, keyframe_last_status: 0,
  };
  const events = EVENTS_OK + 't=70 airplay PlatformControl command seen: suggestUI, stock status 4294960582\nt=71 airplay PlatformControl command seen: modesChanged, stock status 0\n';
  makeRun(root, 'sd_lauf1_BBBB0001', { air, events });
  const [run] = d.findRuns([root]);
  const a = d.analyse(run, false);
  const step = (id) => a.video.find((s) => s.id === id);
  const text = (s) => `${s.evidence.en} || ${s.evidence.de}`;
  assert.match(text(step('b1')), /info: GOT ok \(kind 1\)/);
  assert.match(text(step('b1')), /teardown: GOT refused, step 6 \(write permission for the GOT page refused\).*errno 13, patch ok \(flags 1\)/);
  assert.match(text(step('b1')), /platform: GOT ok/);
  assert.match(text(step('b2')), /calls via GOT=7, via patch=1/);
  assert.match(text(step('b2')), /suggestUI=2 \(stock status 4294960582, made OK 2\); commands: suggestUI=4294960582, modesChanged=0/);
  assert.match(text(step('b3')), /schema offered: A=1, B=1, C=2; stream 111 asked for after: A=0, B=0, C=1; kept=C, next=C/);
  assert.match(text(step('b7')), /showUI: sent 2, refused 0, accepted by the phone 1, failed 1/);
  assert.match(text(step('b7')), /forceKeyFrame: sent 1, accepted 1/);
  // a run of beta.16 (no such counters) still evaluates: the new texts read absent counters as 0 instead of failing
  const root2 = tmp();
  makeRun(root2, 'sd_lauf1_CCCC0001');
  const b = d.analyse(d.findRuns([root2])[0], false);
  assert.ok(b.video.find((s) => s.id === 'b3').evidence.en.includes('schema offered: A=0, B=0, C=0'));
  // layer 1 refused and layer 2 refused: both reasons are named
  const root3 = tmp();
  makeRun(root3, 'sd_lauf1_DDDD0001', { air: { ...AIR_OK, hook_enabled: 0, hook_got_mask: 0, hook_patch_mask: 0, hook_got_step_info: 5, hook_got_value_info: 30984, hook_patch_step_info: 5, hook_patch_errno_info: 13 },
    events: 't=0 airplay init: the hooks could not be installed, hooks stay off. Bit mask done through the GOT slot 0\n' });
  const c = d.analyse(d.findRuns([root3])[0], false);
  assert.match(text(c.video.find((s) => s.id === 'b1')), /info: GOT refused, step 5 \(GOT slot holds something unexpected\), value 30984.*patch refused, step 5 \(write permission on the code page refused, clone not possible\), errno 13/);
});

// ---------------------------------------------------------------- beta.17: the picture quality section (steps q1..q11)

const probe = require('../tools/h264probe.cjs');
const SPS_HIGH41 = '67640029acd9407805bb0110000003001000000303c0f1831960', PPS_HIGH41 = '68ebe3cb22c0';   // High 4.1, 1920x720, B-frames, CABAC (libx264)
const SPS_BASE31 = '6742c01fda0320f6c044000003000400000300c83c60ca80', PPS_BASE31 = '68ce0f2c80';         // Constrained Baseline 3.1, 800x480 (libx264)
const cfgEvent = (sps, pps, t = 70) => `t=${t} airplay video config (avcC: version, profile, compat, level, SPS, PPS) n=${probe.buildAvcC(sps, pps).length} hex=${probe.buildAvcC(sps, pps).toString('hex')}\n`;
const GATE_EVENTS = 't=62000 gate map stream: packets per block 26\nt=62001 gate map stream: block interval ms 13\nt=62002 gate map stream: lead ms 320\n';
const AIR17 = { ...AIR_OK, slices_p: 560, slices_b: 0, slices_i: 20, slices_sp_si: 0, slices_unreadable: 0, largest_frame_seen_bytes: 41000, oversize_frames_dropped: 0, video_configs_empty: 0, video_configs_repeated: 2, last_refused_packet_opcode: 0, last_refused_packet_bytes: 0,
  key_requests_from_gate: 0, key_request_reasons_from_gate: 0, loss_episodes_this_side: 0, recover_episodes: 0, recover_requests_sent: 0, recover_requests_refused: 0, recover_completed_ok: 0, recover_completed_failed: 0, recover_last_status: 0, recover_resolved_by_key_frame: 0, recover_given_up: 0, recover_open_now: 0, recover_wait_last_ms: 0, recover_wait_max_ms: 0 };
const GATE17 = { ...GATE_OK, stop_no_key_frame: 0, slot_has_way_back: 1, slot_loss_events: 0, slot_publishes_lost: 0, key_requests_raised: 0, key_request_reasons: 0, key_request_no_channel: 0, key_request_open_now: 0, key_wait_max_ms: 0, overflow_key_fitted: 0, queue_over_half: 0,
  au_gap_max_ms: 60, au_gaps_over_100ms: 0, au_gaps_over_250ms: 0, au_gaps_over_1000ms: 0, idr_count_gaps: 5, idr_gap_min_ms: 2000, idr_gap_max_ms: 2100, idr_gap_last_ms: 2000, bytes_in_kb: 70000,
  windows_1s: 700, window_au_sum: 17500, window_au_min: 20, window_au_max: 30, window_kb_sum: 70000, window_kb_max: 160 };

function quality(opts = {}) {
  const root = tmp();
  makeRun(root, 'sd_lauf1_QQQQ0001', { air: { ...AIR17, ...(opts.air || {}) }, gate: opts.gate === null ? null : { ...GATE17, ...(opts.gate || {}) }, events: opts.events !== undefined ? opts.events : EVENTS_OK + GATE_EVENTS + cfgEvent(SPS_HIGH41, PPS_HIGH41) });
  const a = d.analyse(d.findRuns([root])[0], false);
  const step = (id) => a.quality.find((s) => s.id === id);
  return { a, step, text: (id) => `${step(id).evidence.en} || ${step(id).evidence.de}` };
}

test('quality: a clean run - the stream is read, the rates fit, nothing was lost', () => {
  const { a, step, text } = quality();
  assert.equal(a.quality.length, 11);
  assert.equal(a.firstFailQuality, null);
  // the quality steps never touch the chain of the map picture
  assert.equal(a.firstVideo, null);
  // q1: High 4.1 1920x720 CABAC with B-frames differs from the factory stream: UNKNOWN (only a person sees whether the cluster shows it), with the list
  assert.equal(step('q1').state, d.UNKNOWN);
  assert.match(text('q1'), /High 4\.1, 1920x720, 4 reference frame\(s\), CABAC, B-frames possible \(reorder 2\), announces 30 frames\/s/);
  assert.match(text('q1'), /Factory: Baseline 3\.1, 800x480, 1 reference frame\(s\), CAVLC, no B-frames/);
  assert.match(text('q1'), /profile High instead of Baseline, level 4\.1 instead of 3\.1, size 1920x720 instead of 800x480, CABAC instead of CAVLC, B-frames/);
  assert.ok(step('q1').hint);
  assert.equal(a.qualityFacts.stream.profile, 'High');
  assert.equal(a.qualityFacts.factory.from, 'default');
  // q2: 17500 access units in 700 windows = 25 per second
  assert.equal(step('q2').state, d.PASS);
  assert.match(text('q2'), /on average 25\.0 frames\/s over 700 s \(smallest second 20, largest 30\); the phone announces 30 frames\/s/);
  // q3: 100 KB/s against 26 packets per 13 ms (25 payload packets of 184 bytes per 13 ms = 345.6 KB/s)
  assert.equal(step('q3').state, d.PASS);
  assert.match(text('q3'), /100\.0 KB\/s on average \(0\.82 Mbit\/s\), strongest second 160 KB/);
  assert.match(text('q3'), /channel: 26 packets per 13 ms = 345\.6 KB\/s of video data, lead 320 ms; load on average 29 %, strongest second 46 %/);
  assert.equal(a.qualityFacts.utilisation, 29.1);
  for (const id of ['q4', 'q5', 'q6', 'q7', 'q8', 'q9', 'q10']) assert.equal(step(id).state, d.PASS, id);
  assert.match(text('q4'), /smallest distance 2000 ms, largest 2100 ms/);
  assert.equal(step('q11').state, d.PASS);
  assert.match(text('q11'), /measured stream time 700 s \(about 12 min\)/);
});

test('quality: a stream of the same class as the factory stream is a PASS, with "no differences"', () => {
  const { step, text } = quality({ events: EVENTS_OK + GATE_EVENTS + cfgEvent(SPS_BASE31, PPS_BASE31) });
  assert.equal(step('q1').state, d.PASS);
  assert.match(text('q1'), /iPhone: Constrained Baseline 3\.1, 800x480, 1 reference frame\(s\), CAVLC, no B-frames, announces 25 frames\/s\. Factory: .* Differences: none/);
  assert.equal(step('q1').hint, null);
});

test('quality: the configuration changed during the run - both are named, the change is a finding but no FAIL', () => {
  const { step, text } = quality({ events: EVENTS_OK + GATE_EVENTS + cfgEvent(SPS_BASE31, PPS_BASE31, 70) + cfgEvent(SPS_HIGH41, PPS_HIGH41, 5000), air: { video_configs: 2 } });
  assert.match(text('q1'), /the configuration changed 1x, last: High 4\.1, 1920x720/);
  assert.equal(step('q10').state, d.UNKNOWN);
  assert.match(text('q10'), /different configurations 2; repeated unchanged 2; empty 0; errors 0/);
  const bad = quality({ air: { video_config_errors: 1 } });
  assert.equal(bad.step('q10').state, d.FAIL);
});

test('quality: a stream that does not fit the channel is a FAIL with the numbers', () => {
  // 357 KB/s average against 345.6 KB/s of payload: it cannot be sustained
  const over = quality({ gate: { window_kb_sum: 250000, window_kb_max: 420 } });
  assert.equal(over.step('q3').state, d.FAIL);
  assert.match(over.text('q3'), /\(2\.93 Mbit\/s\).*load on average 103 %, strongest second 122 %/);
  assert.equal(over.a.firstFailQuality.id, 'q3');
  assert.equal(over.step('q11').state, d.UNKNOWN, 'a run with a finding proves nothing about a longer drive');
  // 86 % of the channel is "tight": not proven bad, not good either
  const tight = quality({ gate: { window_kb_sum: 206000 } });
  assert.equal(tight.step('q3').state, d.UNKNOWN);
  // other pacing numbers change the capacity: 34 packets per 13 ms hold what 26 do not
  const wide = quality({ gate: { window_kb_sum: 250000, window_kb_max: 420 }, events: EVENTS_OK + 't=62000 gate map stream: packets per block 34\nt=62001 gate map stream: block interval ms 13\n' + cfgEvent(SPS_HIGH41, PPS_HIGH41) });
  assert.equal(wide.step('q3').state, d.PASS);
  assert.match(wide.text('q3'), /channel: 34 packets per 13 ms = 456\.1 KB\/s/);
  // without the pacing numbers in the event log the capacity is not computable
  const unknown = quality({ events: EVENTS_OK + cfgEvent(SPS_HIGH41, PPS_HIGH41) });
  assert.equal(unknown.step('q3').state, d.UNKNOWN);
  assert.match(unknown.text('q3'), /capacity cannot be computed/);
});

test('quality: few frames per second is a finding for a person, not a failure', () => {
  const { step, text } = quality({ gate: { window_au_sum: 2100, window_au_min: 0, window_au_max: 12, au_gaps_over_250ms: 40, au_gaps_over_1000ms: 12, au_gap_max_ms: 9000 } });
  assert.equal(step('q2').state, d.UNKNOWN);
  assert.match(text('q2'), /on average 3\.0 frames\/s over 700 s \(smallest second 0, largest 12\)/);
  assert.equal(step('q5').state, d.UNKNOWN);
  assert.match(text('q5'), /largest gap 9000 ms; gaps over 100 ms: 0, over 250 ms: 40, over 1 s: 12; seconds with no picture at all: yes/);
  const stale = quality({ gate: { stop_no_frames_2s: 3 } });
  assert.equal(stale.step('q5').state, d.UNKNOWN);
  assert.match(stale.text('q5'), /stream ended by "no frame for 2 s": 3x/);
});

test('quality: a long distance between key frames is named, a short one is fine', () => {
  const { step, text } = quality({ gate: { idr_gap_max_ms: 20000, idr_gap_last_ms: 20000 } });
  assert.equal(step('q4').state, d.UNKNOWN);
  assert.match(text('q4'), /largest 20000 ms/);
  assert.ok(step('q4').hint);
  const one = quality({ gate: { idr_count_gaps: 0, idr_gap_min_ms: 0, idr_gap_max_ms: 0, idr_gap_last_ms: 0 } });
  assert.equal(one.step('q4').state, d.UNKNOWN);
  assert.match(one.text('q4'), /only one in the run/);
});

test('quality: losses that were made good are a PASS, losses that were not are a FAIL', () => {
  // two losses, two requests, both ended by a new key frame
  const good = quality({ gate: { slot_loss_events: 2, slot_publishes_lost: 5, key_requests_raised: 2, key_request_reasons: 1, key_wait_max_ms: 380 },
    air: { loss_episodes_this_side: 2, recover_episodes: 2, recover_requests_sent: 2, recover_completed_ok: 2, recover_resolved_by_key_frame: 2, recover_wait_max_ms: 380 } });
  assert.equal(good.step('q6').state, d.PASS);
  assert.match(good.text('q6'), /losses in the shared slot 2 \(pictures lost 5\); key frame requests 2 \(reasons as bit mask 1\); commands sent to the iPhone 2, accepted 2, failed 0; episodes 2, ended by a new key frame 2, given up 0; longest wait for the key frame 380 ms/);
  // the phone never answered: given up
  const given = quality({ gate: { slot_loss_events: 1, key_requests_raised: 1, key_request_reasons: 4 }, air: { recover_episodes: 1, recover_requests_sent: 12, recover_completed_ok: 12, recover_given_up: 1 } });
  assert.equal(given.step('q6').state, d.FAIL);
  assert.match(given.step('q6').hint.en, /forceKeyFrame/);
  // the map was handed back because no key frame came within 5 s
  const nokey = quality({ gate: { stop_no_key_frame: 1, key_requests_raised: 1 }, air: { recover_episodes: 1, recover_requests_sent: 5 } });
  assert.equal(nokey.step('q6').state, d.FAIL);
  // a request without a way back
  const noway = quality({ gate: { key_requests_raised: 1, key_request_no_channel: 1, slot_has_way_back: 0 } });
  assert.equal(noway.step('q6').state, d.FAIL);
  assert.match(noway.step('q6').hint.en, /no way back/);
  // an episode still open at the end of the run: not proven bad
  const open = quality({ gate: { slot_loss_events: 1, key_requests_raised: 1 }, air: { recover_episodes: 1, recover_requests_sent: 1, recover_resolved_by_key_frame: 0 } });
  assert.equal(open.step('q6').state, d.UNKNOWN);
});

test('quality: queue overflow, oversize frames, unreadable data and B-frames', () => {
  const ovf = quality({ gate: { queue_overflows: 3, queue_max: 1536, overflow_key_fitted: 2, queue_over_half: 9 } });
  assert.equal(ovf.step('q7').state, d.FAIL);
  assert.match(ovf.text('q7'), /overflows 3 \(key frame re-queued 2x\); queue at most 1536 of 1536 packets; over half 9x/);
  assert.equal(quality().step('q7').state, d.PASS);
  const big = quality({ air: { oversize_frames_dropped: 1, largest_frame_seen_bytes: 400000 } });
  assert.equal(big.step('q8').state, d.FAIL);
  assert.match(big.text('q8'), /oversize pictures dropped 1; largest picture 400000 bytes/);
  const errs = quality({ air: { frame_errors: 2 } });
  assert.equal(errs.step('q8').state, d.FAIL);
  const b = quality({ air: { slices_b: 30 } });
  assert.equal(b.step('q9').state, d.UNKNOWN);
  assert.match(b.text('q9'), /P 560, B 30, I 20/);
  assert.match(b.step('q9').hint.en, /factory stream has none/);
});

test('quality: a short run proves nothing about a longer drive', () => {
  const short = quality({ gate: { windows_1s: 90, window_au_sum: 2250, window_kb_sum: 9000 } });
  assert.equal(short.step('q11').state, d.UNKNOWN);
  assert.match(short.step('q11').hint.en, /at least 30 minutes/);
});

test('quality: runs without a stream or from before beta.17 say so instead of inventing numbers', () => {
  // beta.16 style: stage files without the new counters, a stream that did run
  const root = tmp();
  makeRun(root, 'sd_lauf1_OLD00001');
  const old = d.analyse(d.findRuns([root])[0], false);
  assert.equal(old.quality.length, 11);
  assert.equal(old.firstFailQuality, null);
  const q2 = old.quality.find((s) => s.id === 'q2'), q9 = old.quality.find((s) => s.id === 'q9');
  assert.equal(q2.state, d.UNKNOWN); assert.match(q2.evidence.en, /version without these counters \(beta\.17 and newer\)/);
  assert.equal(q9.state, d.UNKNOWN);
  // q1 from the counters only
  assert.match(old.quality.find((s) => s.id === 'q1').evidence.en, /counters only: profile 66, level 31/);
  // a run where no picture ever arrived (as in beta.15 and beta.16)
  const root2 = tmp();
  makeRun(root2, 'sd_lauf1_NOSTREAM', { air: { ...AIR_OK, frames_published: 0, key_frames_published: 0, video_frames_seen: 0 }, gate: { ...GATE_OK, access_units: 0, sessions: 0 } });
  const none = d.analyse(d.findRuns([root2])[0], false);
  assert.ok(none.quality.every((s) => s.state === d.UNKNOWN));
  assert.match(none.quality[0].evidence.en, /no picture stream arrived/);
  // no stage files at all
  const root3 = tmp();
  makeRun(root3, 'sd_lauf1_NOSTAGE1', { air: null, gate: null, rgi: null, hmi: null, events: null });
  const bare = d.analyse(d.findRuns([root3])[0], false);
  assert.ok(bare.quality.every((s) => s.state === d.UNKNOWN));
  assert.match(bare.quality[0].evidence.en, /no counters in the run folder/);
});

test('quality: the SPS and PPS of the factory stream are found in a RAW chunk of the capture, and replace the built-in numbers', () => {
  // a chunk like the ones of the factory capture (beta.15): PES header chunk first, then start code + SPS + PPS + the first bytes of a key frame (cut short on purpose: the parameter sets are the point, no picture data is kept)
  const raw = 'B t=50 what=RAW pid=0 n=19 hex=000001e07d0280c00a310a8b82db110a8b82d9\nB t=50 what=RAW pid=0 n=30 hex=000000012742801f8b9501907b200000000128de01ae2000000001258880\n';
  const ps = d.factoryParamSets(raw, {});
  assert.equal(ps.sps_hex, '2742801f8b9501907b20');
  assert.equal(ps.pps_hex, '28de01ae20');
  // a PES stream id 0xe7 looks like NAL type 7 but has the forbidden bit set: never taken
  assert.deepEqual(d.factoryParamSets('B t=1 what=RAW pid=0 n=12 hex=000001e7112233445566000001e0\n', {}), {});
  // a unit that is cut off at the end of the chunk is not complete and not taken
  assert.deepEqual(d.factoryParamSets('B t=1 what=RAW pid=0 n=12 hex=000000012742801f8b95\n', {}), {});
  // the lines of a newer capture format win
  assert.equal(d.factoryParamSets(raw, { SPS: { hex: '6742c01f' }, PPS: { hex: '68ce0f2c80' } }).sps_hex, '6742c01f');
  // the whole path: capture text -> profile evidence -> description of the factory stream in step q1
  const cap = captureText() + raw;
  const profile = d.deriveProfile(cap);
  assert.equal(profile.evidence.sps_hex, '2742801f8b9501907b20');
  const run = { stage: {}, events: [], guardNotes: [], hasStage: true, factoryText: cap };
  run.stage.airplay = { part: 'airplay', t: 1, values: { ...AIR17 } };
  run.stage.gate = { part: 'gate', t: 1, values: { ...GATE17 } };
  run.events = d.parseEvents(EVENTS_OK + GATE_EVENTS + cfgEvent(SPS_HIGH41, PPS_HIGH41));
  const out = d.evaluateQuality(run);
  assert.equal(out.facts.factory.from, 'capture');
  assert.equal(out.facts.factory.profile, 'Baseline');
  assert.equal(out.facts.factory.width, 800);
  assert.equal(out.steps.find((s) => s.id === 'q1').state, d.UNKNOWN);
});

test('quality: the report (German and English) and the JSON carry the section', () => {
  const root = tmp();
  makeRun(root, 'sd_lauf1_REPORT01', { air: AIR17, gate: GATE17, events: EVENTS_OK + GATE_EVENTS + cfgEvent(SPS_HIGH41, PPS_HIGH41) });
  const text = execFileSync(process.execPath, [TOOL, root, '--lang', 'both']).toString();
  assert.match(text, /--- Bildqualitaet \(Strom, Verluste, Takt/);
  assert.match(text, /--- Picture quality \(stream, losses, pacing/);
  assert.match(text, /Bildrate \(am Eingang des Radios gemessen\)/);
  assert.match(text, /on average 25\.0 frames\/s over 700 s/);
  const json = JSON.parse(execFileSync(process.execPath, [TOOL, root, '--json']).toString());
  assert.equal(json[0].firstFailQuality, null);
  assert.equal(json[0].steps.filter((s) => /^q\d+$/.test(s.id)).length, 11);
  assert.equal(json[0].quality.fps_avg, 25);
  assert.equal(json[0].quality.stream.width, 1920);
  assert.equal(json[0].quality.block_packets, 26);
});

// ---- the additions after beta.18: night mode, display options, rate limiter, frame rate, key frame pace (steps x1..x5) ----
const AIR_X = { ...AIR17,
  cluster_max_fps: 20, ingress_assumed_fps: 20, recover_step_first_ms: 250, recover_step_last_ms: 8000,
  night_switch_off_seen: 0, night_known: 1, night_value: 1, night_info_seen: 4, night_info_written_back: 4, night_info_unreadable: 0, night_no_boolean_constants: 0, night_changes: 1,
  night_sent: 2, night_refused: 0, night_completed_ok: 2, night_completed_failed: 0, night_last_status: 0, night_given_up: 0,
  mode_cards_view: 0, mode_eta: 1, mode_speed_limit: 0, mode_layout: 0, mode_state_word: 2, mode_urls_built: 2, mode_switch_off_seen: 0, mode_polls: 30, mode_cluster_off_info: 0, mode_cluster_off_setup: 0,
  mode_url_watch_valid: 1, mode_url_changes: 1, mode_url_sent: 1, mode_url_refused: 0, mode_url_completed_ok: 1, mode_url_completed_failed: 0, mode_url_last_status: 0,
  rate_budget_kbps: 6000, rate_waits: 0, rate_waited_ms: 0, rate_read_kb: 70000, rate_streams: 1 };

function extras(opts = {}) {
  const root = tmp();
  makeRun(root, 'sd_lauf1_XXXX0001', { air: opts.air === null ? null : { ...AIR_X, ...(opts.air || {}) }, gate: { ...GATE17 }, events: EVENTS_OK + GATE_EVENTS + cfgEvent(SPS_BASE31, PPS_BASE31) });
  if (opts.rateState) write(path.join(root, 'sd_lauf1_XXXX0001'), 'hook_mst2-eu-rate.state', opts.rateState);
  const a = d.analyse(d.findRuns([root])[0], false);
  const step = (id) => a.extras.find((s) => s.id === id);
  return { a, step, text: (id) => `${step(id).evidence.en} || ${step(id).evidence.de}` };
}

test('extras: a clean run - night mode delivered, options applied, limiter idle, 20 frames/s, the new key frame pace', () => {
  const { a, step, text } = extras();
  assert.equal(a.extras.length, 5);
  assert.equal(a.firstFailExtras, null);
  for (const id of ['x1', 'x2', 'x3', 'x4', 'x5']) assert.equal(step(id).state, d.PASS, id);
  assert.match(text('x1'), /value read from \/info 4x \(last night\), changes 1; command sent 2, refused 0, accepted 2, failed 0, given up 0/);
  assert.match(text('x2'), /view map, arrival time on, speed limit off, layout top, state word 2; URL built 2x; changes while running 1, requestUI sent 1, refused 0, accepted 1/);
  assert.match(text('x3'), /budget 6000 kbit\/s; waits 0, together 0 ms; read 70000 KB; streams 1/);
  assert.match(text('x4'), /offered 20 frames\/s; the timeline of the video part assumes 20/);
  assert.match(text('x5'), /steps from 250 ms to 8000 ms/);
  assert.equal(a.extrasFacts.night.sent, 2);
  assert.equal(a.extrasFacts.mode.state_word, 2);
  assert.equal(a.extrasFacts.rate.budget_kbps, 6000);
  assert.equal(a.extrasFacts.fps_offered, 20);
  // the extras never touch the chain of the map picture or the picture-quality steps
  assert.equal(a.firstVideo, null); assert.equal(a.firstFailQuality, null);
});

test('extras: night mode - not delivered is a FAIL, "known but never sent" and "switch off" are only questions', () => {
  assert.equal(extras({ air: { night_sent: 0, night_refused: 3, night_completed_ok: 0 } }).step('x1').state, d.FAIL);
  assert.equal(extras({ air: { night_completed_ok: 0, night_completed_failed: 2 } }).step('x1').state, d.FAIL);
  assert.equal(extras({ air: { night_given_up: 1 } }).step('x1').state, d.FAIL);
  const never = extras({ air: { night_sent: 0, night_completed_ok: 0 } });
  assert.equal(never.step('x1').state, d.UNKNOWN);
  assert.match(never.text('x1'), /nothing was sent/);
  const off = extras({ air: { night_known: 0, night_value: 0, night_info_seen: 0, night_switch_off_seen: 3, night_sent: 0, night_completed_ok: 0, night_changes: 0 } });
  assert.equal(off.step('x1').state, d.UNKNOWN);
  assert.match(off.text('x1'), /feat-night/);
  assert.match(extras({ air: { night_known: 0, night_info_seen: 0, night_no_boolean_constants: 2, night_sent: 0, night_completed_ok: 0 } }).text('x1'), /boolean constants of the library are missing/);
  assert.match(extras({ air: { night_completed_ok: 0 } }).text('x1'), /day|night/);
});

test('extras: display options - the view, the changes, a URL that never arrived, carplay.cluster off', () => {
  const cards = extras({ air: { mode_cards_view: 1, mode_layout: 2 } });
  assert.equal(cards.step('x2').state, d.PASS);
  assert.match(cards.text('x2'), /view instruction cards.*layout right/);
  assert.match(cards.text('x2'), /can lower the iPhone frame rate a lot/, 'the warning about the cards view');
  assert.equal(extras({ air: { mode_url_sent: 0, mode_url_refused: 4, mode_url_completed_ok: 0 } }).step('x2').state, d.FAIL);
  assert.equal(extras({ air: { mode_url_completed_ok: 0, mode_url_completed_failed: 1 } }).step('x2').state, d.FAIL);
  const off = extras({ air: { mode_cluster_off_info: 2, mode_urls_built: 0 } });
  assert.equal(off.step('x2').state, d.UNKNOWN);
  assert.match(off.text('x2'), /carplay\.cluster says "off"/);
  assert.equal(extras({ air: { mode_urls_built: 0 } }).step('x2').state, d.UNKNOWN);
});

test('extras: rate limiter - the numbers, "off", the state file as a source, and a limiter that holds the phone back too long', () => {
  const held = extras({ air: { rate_waits: 40, rate_waited_ms: 3000 } });
  assert.equal(held.step('x3').state, d.PASS);
  assert.match(held.text('x3'), /waits 40, together 3000 ms/);
  assert.match(held.text('x3'), /held the iPhone back at times/);
  assert.equal(extras({ air: { rate_budget_kbps: 0 } }).step('x3').state, d.UNKNOWN);
  const stuck = extras({ air: { rate_waits: 900, rate_waited_ms: 500000 } });   /* 700 s measured: more than half of it waited */
  assert.equal(stuck.step('x3').state, d.UNKNOWN);
  assert.match(stuck.text('x3'), /more than half the time/);
  // only the state file (the stage file of the airplay part is missing the limiter keys): the four numbers come from it
  const air = { ...AIR_X };
  for (const k of Object.keys(air)) if (k.startsWith('rate_')) delete air[k];
  const root = tmp();
  const dir = makeRun(root, 'sd_lauf1_STATE001', { air, gate: GATE17, events: EVENTS_OK });
  write(dir, 'hook_mst2-eu-rate.state', stage('rate', { budget_kbps: 3000, waits: 2, waited_ms: 40, read_kb: 1234 }));
  const a = d.analyse(d.findRuns([root])[0], false);
  const x3 = a.extras.find((s) => s.id === 'x3');
  assert.equal(x3.state, d.PASS);
  assert.match(x3.evidence.en, /budget 3000 kbit\/s; waits 2, together 40 ms; read 1234 KB/);
  assert.equal(a.run.stage.rate.values.read_kb, 1234);
});

test('extras: the frame rate offered and the key frame pace - older versions say so', () => {
  assert.equal(extras({ air: { cluster_max_fps: 25, ingress_assumed_fps: 25 } }).step('x4').state, d.UNKNOWN);
  assert.match(extras({ air: { cluster_max_fps: 25, ingress_assumed_fps: 25 } }).text('x4'), /more than 20 frames\/s/);
  assert.equal(extras({ air: { cluster_max_fps: 20, ingress_assumed_fps: 30 } }).step('x4').state, d.UNKNOWN);
  assert.equal(extras({ air: { recover_step_first_ms: 1000, recover_step_last_ms: 8000 } }).step('x5').state, d.UNKNOWN);
  // a run of an older version (AIR17 has none of the counters) and a run without counters
  const old = (() => { const root = tmp(); makeRun(root, 'sd_lauf1_OLD00001', { air: AIR17, gate: GATE17 }); return d.analyse(d.findRuns([root])[0], false); })();
  for (const s of old.extras) { assert.equal(s.state, d.UNKNOWN, s.id); assert.match(`${s.evidence.en}`, /version without|no counters/); }
  const none = (() => { const root = tmp(); makeRun(root, 'sd_lauf1_NONE0001', { air: null, gate: null, rgi: null, hmi: null, events: null }); return d.analyse(d.findRuns([root])[0], false); })();
  for (const s of none.extras) assert.equal(s.state, d.UNKNOWN, s.id);
});

test('extras: the report (German and English) and the JSON carry the section', () => {
  const root = tmp();
  makeRun(root, 'sd_lauf1_REPORTX1', { air: AIR_X, gate: GATE17, events: EVENTS_OK + GATE_EVENTS + cfgEvent(SPS_BASE31, PPS_BASE31) });
  const text = execFileSync(process.execPath, [TOOL, root, '--lang', 'both']).toString();
  assert.match(text, /--- Zusatzfunktionen \(Nachtmodus, Optionen der Anzeige, Ratenbegrenzer/);
  assert.match(text, /--- Additional functions \(night mode, display options, rate limiter/);
  assert.match(text, /Nachtmodus der zweiten Anzeige \(setNightMode\)/);
  assert.match(text, /Night mode of the second display \(setNightMode\)/);
  const json = JSON.parse(execFileSync(process.execPath, [TOOL, root, '--json']).toString());
  assert.equal(json[0].firstFailExtras, null);
  assert.equal(json[0].steps.filter((s) => /^x\d+$/.test(s.id)).length, 5);
  assert.equal(json[0].extras.night.changes, 1);
  assert.equal(json[0].extras.rate.waits, 0);
});

// ---- beta.25: the cluster section (steps c1..c7): map switch gate, carrier state, picture in the stream, night hook, messages between the parts, the HMI shell ----
// the HMI counters of beta.25 as Stage.java names them (the cross-check test in build-stage.test.cjs compares every name this tool reads with that file)
const HMI_C = { ...HMI_OK, map_switch_sent: 1, map_switch_override: 0, map_switch_state: 2, map_switch_errors: 0, map_switch_gate: 0, map_switch_flag: 140, map_switch_flag_set: 1, map_switch_nav_state: 100, map_switch_ic_state: 10, map_switch_available: 1,
  map_owner_mode: 1, map_owner_hidden_now: 1, map_owner_masked: 4, map_owner_passed: 2, map_owner_acks: 4, map_owner_errors: 0, map_owner_fallbacks: 0, map_owner_restores: 3,
  nav_proxy_state: 1, nav_proxy_installs: 1, nav_proxy_errors: 0, nav_proxy_notifies: 8, nav_proxy_repairs: 0,
  cp_proxy_state: 1, cp_proxy_installs: 1, cp_proxy_errors: 0, cp_proxy_notifies: 5, cp_proxy_suppressed: 2, cp_proxy_repairs: 0, cp_connected_state: 2,
  recovery_state: 0, recovery_errors: 0, recovery_rate_seen: 6, recovery_cycles: 2, recovery_takeovers: 1, recovery_reenables: 1, recovery_sync_requests: 3, recovery_unavailable: 0, recovery_gfx_state: 1,
  recovery_data_rate: 12, recovery_sync_stuck_cycles: 0, recovery_stop_restores: 1, recovery_carrier_episodes: 1, recovery_sync_immediate: 1, recovery_immediate_ticks: 4,
  video_lease_extended: 40, video_released_disconnected: 1, video_keepalive_bits: 118, carrier_mode_now: 1, carrier_alive_now: 1 };
const AIR_C = { ...AIR_X,
  hook_attempts: 1, hook_night_calls: 12, hook_night_last_value: 1, hook_night_changes: 2, hook_night_switch_off_seen: 0,
  hook_got_step_night: 0, hook_got_value_night: 0, hook_got_errno_night: 0, hook_got_kind_night: 2, hook_night_resolve_code: 1, hook_night_resolve_delta: 4660, hook_night_resolve_word0: 0, hook_night_resolve_word1: 0,
  setup_alt_bad_id: 0, instructions_native: 1, instructions_writes: 1, instructions_errors: 0, keepalive_seen: 300, keepalive_flag_writes: 300,
  gop_mapped: 1, gop_map_fail: 0, gop_off: 0, gop_appended: 1000, gop_restarts: 20, gop_resets: 1, gop_broken: 0, gop_skipped: 0, gop_errors: 0, gop_entries_max: 60, gop_bytes_max: 90000 };
const CAR_C = { enabled: 1, engaged: 1, state: 2, last_reason: 0, arm_why: 1, session_now: 1, sessions: 2, takeovers: 2, retakes: 1, returns: 1, leaves: 1, hard_exits: 0, leave_stop: 1, units_out: 580, key_units_out: 6,
  arm_fail_pmt: 0, arm_fail_controller: 0, arm_fail_source: 0, arm_fail_key: 3, arm_fail_block: 0,
  pts_minus_pcr_valid: 1, pts_minus_pcr_ms_abs: 120, pts_minus_pcr_ms_negative: 0, pts_minus_pcr_min_abs: 30, pts_minus_pcr_min_negative: 0, pts_minus_pcr_max_abs: 400, pts_minus_pcr_max_negative: 0,
  patch_profile_idc: 100, patch_compat: 0, patch_level: 31, sps_width: 1010, sps_height: 376, sps_unreadable: 0, keepalive_bits_seen: 120, alive_notes: 120, pts_bumps: 0,
  sync_req_seen: 3, sync_req_value: 3, sync_req_acted: 3, sync_req_sent: 3, sync_req_idle: 0, sync_req_held: 2, sync_req_bad: 1, sync_req_missing: 200,
  health_sat_now: 0, health_sat_edges: 1, health_hard_events: 1, health_backlog_last: 8, health_writes: 4, health_write_errors: 0,
  gop_mapped: 1, gop_map_fail: 0, gop_off: 0, gop_fill_events: 60, gop_fill_aus: 61, gop_fill_partial: 0, gop_fill_fail_empty: 1, gop_fill_fail_dropped: 0, gop_fill_fail_sequence: 0, gop_fill_fail_backlog: 0, gop_fill_fail_carrier: 0, gop_fill_fail_torn: 0, gop_fill_fail_unavailable: 0,
  gop_rearm_tries: 5, gop_rearm_ok: 3, gop_rearm_aus: 30, gop_rearm_lag_max_90k: 9000, gop_rearm_fail_empty: 0, gop_rearm_fail_dropped: 0, gop_rearm_fail_sequence: 0, gop_rearm_fail_backlog: 2, gop_rearm_fail_carrier: 0, gop_rearm_fail_torn: 0, gop_rearm_fail_unavailable: 0 };

function cluster(opts = {}) {
  const root = tmp();
  const dir = makeRun(root, 'sd_lauf1_CLUSTER1', { air: opts.air === null ? null : { ...AIR_C, ...(opts.air || {}) }, gate: { ...GATE17 }, hmi: opts.hmi === null ? null : { ...HMI_C, ...(opts.hmi || {}) }, events: EVENTS_OK + GATE_EVENTS + cfgEvent(SPS_BASE31, PPS_BASE31) });
  if (opts.car !== null) write(dir, 'hook_mst2-eu-carrier.state', stage('carrier', { ...CAR_C, ...(opts.car || {}) }));
  if (opts.rateState) write(dir, 'hook_mst2-eu-rate.state', opts.rateState);
  const a = d.analyse(d.findRuns([root])[0], false);
  const step = (id) => a.cluster.find((s) => s.id === id);
  return { a, step, root, text: (id) => `${step(id).evidence.en} || ${step(id).evidence.de}${step(id).hint ? ` || ${step(id).hint.en}` : ''}` };
}

test('cluster: a clean run - seven steps, all PASS, the numbers in plain words (English and German)', () => {
  const c = cluster({ rateState: stage('rate', { budget_kbps: 0, waits: 0, waited_ms: 0, read_kb: 900, kf_sent: 9, kf_deferred: 2 }) });
  assert.equal(c.a.cluster.length, 7);
  assert.equal(c.a.firstFailCluster, null);
  for (const id of ['c1', 'c2', 'c3', 'c4', 'c5', 'c6', 'c7']) assert.equal(c.step(id).state, d.PASS, id);
  assert.match(c.text('c1'), /last look: code 0 \(event sent\); sent 1x, driver switched back 0x, errors 0; flag 140 \(set 1\), navigation service 100, cluster service 10, switch available yes; map last in the cluster/);
  assert.match(c.text('c1'), /Wechsel verfuegbar ja; Karte zuletzt im Kombi/);
  assert.match(c.text('c2'), /last state TAKEOVER \(phone picture in the stream\); sessions 2, takeovers 2 \(of them again 1\), returns 1, exits 1 \(hard 0\); reasons: the phone ended the picture 1x; pictures out 580 \(key 6\)/);
  assert.match(c.text('c2'), /Austritte 1 \(hart 0\); Gruende: Telefon beendete das Bild 1x/);
  assert.match(c.text('c3'), /takeover seen, pictures in the stream 580; picture time minus clock \(PTS - PCR\): last 120 ms, smallest 30 ms, largest 400 ms/);
  assert.match(c.text('c4'), /hook called 12x, last value night, changes 2, switch seen off 0x; install: step 0, kind slot pointed to the stock function; resolve: code 1, delta 4660/);
  assert.match(c.text('c5'), /HMI sync request: seen 3x \(last number 3\), answered 3x, key frame asked for 3x, held back 2x; file without a number 1x; output health: now ok, changes to saturated 1x, hard events 1, written 4x, write errors 0/);
  assert.match(c.text('c5'), /gaps filled 60x \(61 pictures, partial 0x; failed: empty 1\), restarts from the history 3 of 5 tries \(largest lag 100 ms; failed: backlog 2\)/);
  assert.match(c.text('c5'), /phone side\): 1000 pictures stored, restarts 20, resets 1, broken 0, errors 0, largest level 60 pictures \/ 90000 bytes/);
  assert.match(c.text('c6'), /stream ID unusable \(0 or unreadable\) 0x; file mst2-eu-instructions: native \(map form\), written 1x, errors 0; key frame requests 9, of them deferred 2/);
  assert.equal(c.a.clusterFacts.map_switch.gate, 0);
  assert.equal(c.a.clusterFacts.carrier.takeovers, 2);
  assert.equal(c.a.clusterFacts.messages.sync_req_acted, 3);
  assert.equal(c.a.clusterFacts.display.kf_deferred, 2);
});

test('cluster: the map switch - every gate code names the condition that holds it back', () => {
  const expect = {
    1: [d.FAIL, /flag for the map switch is not set/],
    2: [d.FAIL, /navigation service is not fully operable \(state 7, expected 100\)/],
    3: [d.FAIL, /no cluster map service/],
    4: [d.UNKNOWN, /driver switched back \(override\)/],
    5: [d.FAIL, /map is not in the display \(state is not VISIBLE_IN_ABT\)/],
    6: [d.FAIL, /cluster map service is not ready \(icState 3, expected READY = 10\)/],
    7: [d.FAIL, /isMapSwitchFunctionAvailableInKombi = no/],
    8: [d.UNKNOWN, /Waiting for the retry time/],
  };
  for (const [code, [state, re]] of Object.entries(expect)) {
    const c = cluster({ hmi: { map_switch_gate: Number(code), map_switch_sent: 0, map_switch_nav_state: 7, map_switch_ic_state: 3, map_switch_available: 0 } });
    assert.equal(c.step('c1').state, state, `gate ${code}`);
    assert.match(c.text('c1'), re, `gate ${code}`);
    assert.equal(c.a.clusterFacts.map_switch.blocked_by, Number(code));
    if (state === d.FAIL) assert.match(c.step('c1').hint.en, /never sent/, `gate ${code}`);
  }
  // the German text of the first and the last blocking code
  assert.match(cluster({ hmi: { map_switch_gate: 2, map_switch_sent: 0, map_switch_nav_state: 7 } }).step('c1').hint.de, /Navigationsdienst ist nicht voll betriebsbereit \(Zustand 7, erwartet 100\)/);
  assert.match(cluster({ hmi: { map_switch_gate: 6, map_switch_sent: 0, map_switch_ic_state: 3 } }).step('c1').hint.de, /icState 3, erwartet READY = 10/);
  // sent before: the later block is only noted
  const later = cluster({ hmi: { map_switch_gate: 5, map_switch_sent: 2 } });
  assert.equal(later.step('c1').state, d.PASS);
  assert.match(later.text('c1'), /Last held back by: The map is not in the display/);
  // never checked, an error, no counters, an older version
  assert.equal(cluster({ hmi: { map_switch_gate: 0, map_switch_sent: 0 } }).step('c1').state, d.UNKNOWN);
  assert.equal(cluster({ hmi: { map_switch_errors: 2 } }).step('c1').state, d.FAIL);
  assert.equal(cluster({ hmi: null }).step('c1').state, d.UNKNOWN);
  assert.match(cluster({ hmi: null }).text('c1'), /no HMI counters/);
  const oldHmi = (() => { const root = tmp(); makeRun(root, 'sd_lauf1_OLDHMI01', { air: AIR_C, gate: GATE17 }); return d.analyse(d.findRuns([root])[0], false); })();
  assert.equal(oldHmi.cluster.find((s) => s.id === 'c1').state, d.UNKNOWN);
  assert.match(oldHmi.cluster.find((s) => s.id === 'c1').evidence.en, /version without the counters map_switch_\* \(beta\.25 and newer\)/);
});

test('cluster: the carrier - states, takeovers, exits and the reasons in plain words', () => {
  // a session that never got a takeover: FAIL, and the numbers of "start prevented" name the reason
  const none = cluster({ car: { takeovers: 0, retakes: 0, units_out: 0, state: 0, arm_fail_key: 12, arm_fail_block: 2 } });
  assert.equal(none.step('c2').state, d.FAIL);
  assert.match(none.text('c2'), /start prevented: PMT 0, controller 0, source 0, key frame 12, block time 2/);
  assert.equal(none.a.firstFailCluster.id, 'c2');
  // hard exits: a question with the reasons, never a PASS
  const hard = cluster({ car: { hard_exits: 2, leaves: 3, leave_write: 1, leave_sync: 1, leave_stop: 1, state: 0 } });
  assert.equal(hard.step('c2').state, d.UNKNOWN);
  assert.match(hard.text('c2'), /last state PASS \(factory stream unchanged\)/);
  assert.match(hard.text('c2'), /write to isoTX failed \(hard\) 1x/);
  assert.match(hard.text('c2'), /packet sync lost \(hard\) 1x/);
  assert.match(hard.text('c2'), /gave the stream back to the factory at once/);
  assert.equal(hard.a.clusterFacts.carrier.leave_reasons.leave_write, 1);
  // switched off, no phone session, no file
  assert.equal(cluster({ car: { enabled: 0 } }).step('c2').state, d.UNKNOWN);
  assert.equal(cluster({ car: { sessions: 0, takeovers: 0, units_out: 0 } }).step('c2').state, d.UNKNOWN);
  const nofile = cluster({ car: null });
  for (const id of ['c2', 'c3', 'c5']) { assert.equal(nofile.step(id).state, d.UNKNOWN, id); assert.match(nofile.text(id), /no file hook_mst2-eu-carrier\.state/); }
  // every state has a name
  assert.match(cluster({ car: { state: 3 } }).text('c2'), /HOLD_PHONE \(last picture held\)/);
  assert.match(cluster({ car: { state: 4 } }).text('c2'), /RETURN_HOLD/);
});

test('cluster: "the cluster gets the picture" - takeover seen and the picture time against the clock', () => {
  assert.equal(cluster({ car: { takeovers: 0 } }).step('c3').state, d.UNKNOWN);
  assert.match(cluster({ car: { takeovers: 0 } }).text('c3'), /never got a phone picture/);
  assert.equal(cluster({ car: { units_out: 0 } }).step('c3').state, d.FAIL);
  assert.match(cluster({ car: { units_out: 0 } }).text('c3'), /no picture went into the stream/);
  const late = cluster({ car: { pts_minus_pcr_min_abs: 80, pts_minus_pcr_min_negative: 1 } });
  assert.equal(late.step('c3').state, d.UNKNOWN);
  assert.match(late.text('c3'), /smallest -80 ms/);
  assert.match(late.text('c3'), /behind the clock at times/);
  assert.equal(cluster({ car: { pts_minus_pcr_max_abs: 2600 } }).step('c3').state, d.UNKNOWN);
  assert.match(cluster({ car: { pts_minus_pcr_max_abs: 2600 } }).text('c3'), /far AHEAD of the clock/);
  assert.equal(cluster({ car: { pts_minus_pcr_valid: 0 } }).step('c3').state, d.UNKNOWN);
  // the stream is fine, but the map switch never happened: the cluster keeps the factory map
  const blocked = cluster({ hmi: { map_switch_gate: 6, map_switch_sent: 0, map_switch_ic_state: 3 } });
  assert.equal(blocked.step('c3').state, d.UNKNOWN);
  assert.match(blocked.text('c3'), /never switched over \(see c1\)/);
  assert.equal(blocked.a.clusterFacts.cluster_picture.takeover_seen, true);
  // a run of an older version
  const old = (() => { const root = tmp(); const dir = makeRun(root, 'sd_lauf1_OLDCAR01', { air: AIR_C, gate: GATE17 }); write(dir, 'hook_mst2-eu-carrier.state', stage('carrier', { enabled: 1, takeovers: 1, units_out: 10 })); return d.analyse(d.findRuns([root])[0], false); })();
  assert.equal(old.cluster.find((s) => s.id === 'c3').state, d.UNKNOWN);
  assert.match(old.cluster.find((s) => s.id === 'c3').evidence.en, /without the counters pts_minus_pcr_\*/);
});

test('cluster: the night hook counters - called, not installed, switched off, older version', () => {
  assert.equal(cluster().step('c4').state, d.PASS);
  const broken = cluster({ air: { hook_night_calls: 0, hook_got_step_night: 6, hook_got_value_night: 0x1f4, hook_got_errno_night: 13 } });
  assert.equal(broken.step('c4').state, d.FAIL);
  assert.match(broken.text('c4'), /install: step 6 \(value 0x1f4, errno 13\)/);
  assert.match(broken.step('c4').hint.en, /write permission refused/);
  const never = cluster({ air: { hook_night_calls: 0 } });
  assert.equal(never.step('c4').state, d.UNKNOWN);
  assert.match(never.text('c4'), /never called/);
  const off = cluster({ air: { hook_night_calls: 0, hook_night_switch_off_seen: 4 } });
  assert.equal(off.step('c4').state, d.UNKNOWN);
  assert.match(off.text('c4'), /feat-night/);
  assert.equal(cluster({ air: { hook_night_calls: 5, hook_night_last_value: 0 } }).a.clusterFacts.night_hook.last_value, 0);
  const air = { ...AIR_C };
  for (const k of Object.keys(air)) if (k.startsWith('hook_night_')) delete air[k];
  const root = tmp(); makeRun(root, 'sd_lauf1_OLDHOOK1', { air, gate: GATE17 });
  const old = d.analyse(d.findRuns([root])[0], false).cluster.find((s) => s.id === 'c4');
  assert.equal(old.state, d.UNKNOWN);
  assert.match(old.evidence.en, /without the counters hook_night_\*/);
});

test('cluster: the beta.25 counters - sync request, output health, picture history, stream ID, instructions file', () => {
  const noHealth = cluster({ car: { health_writes: 0, health_write_errors: 5 } });
  assert.equal(noHealth.step('c5').state, d.FAIL);
  assert.match(noHealth.step('c5').hint.en, /never be written/);
  const noGop = cluster({ air: { gop_appended: 0, gop_errors: 3 } });
  assert.equal(noGop.step('c5').state, d.FAIL);
  assert.match(noGop.step('c5').hint.en, /never keep the picture history/);
  const off = cluster({ car: { gop_off: 1, gop_mapped: 0 } });
  assert.equal(off.step('c5').state, d.PASS);
  assert.match(off.text('c5'), /switched off by the file \/dev\/shmem\/mst2-eu-gop\.off/);
  assert.match(cluster({ car: { health_sat_now: 1 } }).text('c5'), /now saturated \(sat\)/);
  const oldCar = (() => { const root = tmp(); const dir = makeRun(root, 'sd_lauf1_OLD27001', { air: AIR_C, gate: GATE17 }); write(dir, 'hook_mst2-eu-carrier.state', stage('carrier', { enabled: 1, takeovers: 1 })); return d.analyse(d.findRuns([root])[0], false); })();
  assert.equal(oldCar.cluster.find((s) => s.id === 'c5').state, d.UNKNOWN);
  // the stream ID of the second display
  const bad = cluster({ air: { setup_alt_bad_id: 2 } });
  assert.equal(bad.step('c6').state, d.FAIL);
  assert.match(bad.step('c6').hint.en, /streamConnectionID was missing or 0/);
  assert.equal(cluster({ air: { instructions_errors: 4, instructions_writes: 0 } }).step('c6').state, d.UNKNOWN);
  assert.match(cluster({ air: { instructions_native: 0 } }).text('c6'), /file mst2-eu-instructions: carplay/);
  assert.match(cluster().text('c6'), /key frame requests -, of them deferred -/);
  const airOld = { ...AIR_C }; delete airOld.setup_alt_bad_id;
  const root = tmp(); makeRun(root, 'sd_lauf1_OLD27002', { air: airOld, gate: GATE17 });
  assert.equal(d.analyse(d.findRuns([root])[0], false).cluster.find((s) => s.id === 'c6').state, d.UNKNOWN);
  // no stage files at all
  const none = (() => { const r = tmp(); makeRun(r, 'sd_lauf1_NONE0002', { air: null, gate: null, rgi: null, hmi: null, events: null }); return d.analyse(d.findRuns([r])[0], false); })();
  for (const s of none.cluster) assert.equal(s.state, d.UNKNOWN, s.id);
});

test('cluster: c3 names what the PMT was patched to and the picture size from the SPS (beta.25), and stays as it was for older runs', () => {
  const c = cluster();
  assert.equal(c.step('c3').state, d.PASS);
  assert.match(c.text('c3'), /largest 400 ms; PMT patched to profile 100 \(High\), level 3\.1; picture size from the SPS 1010 x 376/);
  assert.match(c.text('c3'), /PMT gepatcht auf Profil 100 \(High\), Stufe 3\.1; Bildgroesse aus dem SPS 1010 x 376/);
  assert.deepEqual([c.a.clusterFacts.cluster_picture.patch_profile_idc, c.a.clusterFacts.cluster_picture.patch_compat, c.a.clusterFacts.cluster_picture.patch_level], [100, 0, 31]);
  assert.deepEqual([c.a.clusterFacts.cluster_picture.sps_width, c.a.clusterFacts.cluster_picture.sps_height, c.a.clusterFacts.cluster_picture.sps_unreadable], [1010, 376, 0]);
  // an SPS that could not be read: the size is not shown as 0 x 0, the number of failures is
  const unread = cluster({ car: { sps_width: 0, sps_height: 0, sps_unreadable: 2 } });
  assert.equal(unread.step('c3').state, d.PASS);
  assert.match(unread.text('c3'), /picture size from the SPS not read \(SPS unreadable 2x\)/);
  assert.match(unread.text('c3'), /Bildgroesse aus dem SPS nicht gelesen \(SPS nicht lesbar 2x\)/);
  // nothing patched yet (profile 0): said so
  assert.match(cluster({ car: { patch_profile_idc: 0, patch_level: 0 } }).text('c3'), /PMT patched to profile 0 \(\?\), level 0\.0 \(no takeover yet\)/);
  // High 4:4:4 and Baseline have names, another number does not
  assert.match(cluster({ car: { patch_profile_idc: 66, patch_level: 40 } }).text('c3'), /profile 66 \(Baseline\), level 4\.0/);
  // a run whose carrier file has no such counters (beta.24): the text is the one it was, nothing is invented, the state does not change
  const car = { ...CAR_C };
  for (const k of ['patch_profile_idc', 'patch_compat', 'patch_level', 'sps_width', 'sps_height', 'sps_unreadable']) delete car[k];
  const root = tmp(); const dir = makeRun(root, 'sd_lauf1_OLDPATCH', { air: AIR_C, gate: GATE17, hmi: HMI_C });
  write(dir, 'hook_mst2-eu-carrier.state', stage('carrier', car));
  const a = d.analyse(d.findRuns([root])[0], false);
  const old = a.cluster.find((s) => s.id === 'c3');
  assert.equal(old.state, d.PASS);
  assert.doesNotMatch(old.evidence.en, /PMT patched|picture size from the SPS/);
  assert.doesNotMatch(old.evidence.de, /PMT gepatcht|Bildgroesse/);
  assert.equal(a.clusterFacts.cluster_picture.patch_profile_idc, null);
  assert.equal(a.clusterFacts.cluster_picture.sps_width, null);
});

test('cluster: c7 the HMI shell - PASS with the core values in plain words (English and German)', () => {
  const c = cluster();
  assert.equal(c.step('c7').state, d.PASS);
  assert.equal(c.step('c7').title.en, 'HMI shell: map owner, proxies around navigation and CarPlay, recovery, video lease');
  assert.match(c.text('c7'), /map owner: mode 1 \(DSI path runs\), map now hidden, masked 4x, passed 2x, acknowledged 4x, fallbacks 0, restored 3x, errors 0; /);
  assert.match(c.text('c7'), /navigation service proxy: state 1, installed 1x, repaired 0x, notifications 8, errors 0; CarPlay service proxy: state 1, installed 1x, repaired 0x, notifications 5, suppressed 2, errors 0; CarPlay according to the HMI 2 \(connected\); /);
  assert.match(c.text('c7'), /recovery: state 0, cycles 2, takeovers 1, re-enabled 1, sync requests 3 \(immediate 1, ticks 4, stuck 0\), carrier episodes 1, stop restores 1, rate seen 6 \(data rate 12\), graphics state 1, unavailable 0, errors 0; /);
  assert.match(c.text('c7'), /video lease: picture now active, carrier in a session and alive, extended 40x, released on disconnect 1x, reset for silence 0x; sign-of-life chain: the phone side counted 300 keepalive packets \(written to the slot 300\), the video part saw 120 counter changes \(told to the carrier 120x\), the HMI read changed counter bits 118x/);
  assert.match(c.text('c7'), /Kartenbesitzer: Modus 1 \(DSI-Weg laeuft\), Karte jetzt ausgeblendet, ausgeblendet 4x, durchgelassen 2x, bestaetigt 4x, Rueckfaelle 0, wiederhergestellt 3x, Fehler 0; /);
  assert.match(c.text('c7'), /Huelle Navigationsdienst: Zustand 1, eingebaut 1x, repariert 0x, Meldungen 8, Fehler 0; Huelle CarPlay-Dienst: Zustand 1, eingebaut 1x, repariert 0x, Meldungen 5, unterdrueckt 2, Fehler 0; CarPlay laut HMI 2 \(verbunden\)/);
  assert.match(c.text('c7'), /Bild-Lease: Bild jetzt aktiv, Traeger in Sitzung und lebendig, verlaengert 40x, frei gegeben bei Trennung 1x, Zuruecksetzen wegen Stille 0x; Lebenszeichen-Kette: Telefonseite zaehlte 300 Keepalive-Pakete \(in den Slot geschrieben 300\)/);
  assert.equal(c.step('c7').hint, null);
  const f = c.a.clusterFacts.hmi_shell;
  assert.deepEqual([f.map_owner_mode, f.map_owner_hidden_now, f.map_owner_masked, f.map_owner_passed, f.map_owner_acks, f.map_owner_fallbacks, f.map_owner_restores], [1, 1, 4, 2, 4, 0, 3]);
  assert.deepEqual([f.nav_proxy_installs, f.cp_proxy_installs, f.cp_connected_state, f.recovery_cycles, f.video_lease_extended, f.video_keepalive_bits, f.carrier_alive_now], [1, 1, 2, 2, 40, 118, 1]);
  assert.deepEqual([f.keepalive_seen, f.keepalive_flag_writes, f.keepalive_bits_seen, f.alive_notes], [300, 300, 120, 120]);
  // the mode words
  assert.match(cluster({ hmi: { map_owner_mode: 2, map_owner_fallbacks: 1 } }).text('c7'), /mode 2 \(fallback to the radio's events\)/);
  assert.match(cluster({ hmi: { map_owner_mode: 2, map_owner_fallbacks: 1 } }).text('c7'), /Modus 2 \(Rueckfall auf die Ereignisse des Radios\)/);
  assert.match(cluster({ hmi: { map_owner_mode: 0, map_owner_hidden_now: 0 } }).text('c7'), /mode 0 \(idle\), map now visible/);
});

test('cluster: c7 FAIL - no proxy installed despite errors, map owner errors, the picture flapping while the carrier lives', () => {
  // the proxy around the navigation service: errors and never installed
  const nav = cluster({ hmi: { nav_proxy_errors: 3, nav_proxy_installs: 0 } });
  assert.equal(nav.step('c7').state, d.FAIL);
  assert.match(nav.step('c7').hint.en, /proxy around the navigation service could never be installed \(nav_proxy_errors > 0, nav_proxy_installs = 0\)/);
  assert.match(nav.step('c7').hint.de, /Huelle \(Proxy\) um den Navigationsdienst konnte nie eingebaut werden/);
  assert.equal(nav.a.firstFailCluster.id, 'c7');
  assert.match(nav.text('c7'), /navigation service proxy: state 1, installed 0x, repaired 0x, notifications 8, errors 3/);
  // errors but it was installed once (and repaired): not this failure
  assert.equal(cluster({ hmi: { nav_proxy_errors: 3, nav_proxy_installs: 2, nav_proxy_repairs: 1 } }).step('c7').state, d.PASS);
  // no errors and no installation (nothing wanted it): not a failure
  assert.equal(cluster({ hmi: { nav_proxy_errors: 0, nav_proxy_installs: 0 } }).step('c7').state, d.PASS);
  // the map owner
  const owner = cluster({ hmi: { map_owner_errors: 2, map_owner_mode: 2, map_owner_fallbacks: 1 } });
  assert.equal(owner.step('c7').state, d.FAIL);
  assert.match(owner.step('c7').hint.en, /map owner .* reported errors \(map_owner_errors > 0\).*Mode 2 means it fell back to the radio's events/);
  assert.match(owner.step('c7').hint.de, /Der Kartenbesitzer des HMI .* Fehler \(map_owner_errors > 0\)/);
  assert.equal(owner.a.firstFailCluster.id, 'c7');
  // flapping: a reset for silence while the carrier is alive
  const flap = cluster({ hmi: { video_stale_resets: 4, carrier_alive_now: 1, video_keepalive_bits: 0 } });
  assert.equal(flap.step('c7').state, d.FAIL);
  assert.match(flap.step('c7').hint.en, /reset the picture for silence \(video_stale_resets > 0\) although the carrier is alive \(carrier_alive_now = 1\).*flapping/);
  assert.match(flap.step('c7').hint.en, /counter bits in the slot do not count \(video_keepalive_bits stays 0\)/);
  assert.match(flap.step('c7').hint.de, /Flattern/);
  assert.match(flap.text('c7'), /reset for silence 4x/);
  // the same resets with a carrier that is not alive (the phone really went away): no flapping, no failure
  assert.equal(cluster({ hmi: { video_stale_resets: 4, carrier_alive_now: 0 } }).step('c7').state, d.PASS);
  // resets that did not happen: no failure while the carrier lives
  assert.equal(cluster({ hmi: { video_stale_resets: 0, carrier_alive_now: 1 } }).step('c7').state, d.PASS);
  // the first of two failures is the one named (the proxy)
  const both = cluster({ hmi: { nav_proxy_errors: 1, nav_proxy_installs: 0, map_owner_errors: 1 } });
  assert.equal(both.step('c7').state, d.FAIL);
  assert.match(both.step('c7').hint.en, /navigation service/);
  // the other steps of the section are not touched by any of this
  for (const id of ['c1', 'c2', 'c3', 'c4', 'c5', 'c6']) assert.equal(both.step(id).state, d.PASS, id);
  assert.equal(cluster({ hmi: { nav_proxy_errors: 1, nav_proxy_installs: 0 } }).a.firstFailCluster.id, 'c7');
});

test('cluster: c7 UNKNOWN - no HMI counter file, an older version, and the notes on cp_connected_state', () => {
  // no counter file of the HMI: said with the name of the file
  const none = cluster({ hmi: null });
  assert.equal(none.step('c7').state, d.UNKNOWN);
  assert.match(none.text('c7'), /the file \/dev\/shmem\/mst2-eu-stage-hmi\.txt \(hook_mst2-eu-stage-hmi\.txt in the run folder\) is missing/);
  assert.match(none.text('c7'), /did not run \(not loaded or crashed\), or the logger does not copy the file/);
  assert.match(none.text('c7'), /Datei \/dev\/shmem\/mst2-eu-stage-hmi\.txt .* fehlt/);
  assert.equal(none.a.clusterFacts.hmi_shell, undefined);
  // a version without the map owner counters (HMI_OK is the beta.15 file): UNKNOWN with the reason, FAIL conditions that need only old counters still apply
  const root = tmp(); makeRun(root, 'sd_lauf1_OLDSHELL', { air: AIR_C, gate: GATE17 });
  const old = d.analyse(d.findRuns([root])[0], false).cluster.find((s) => s.id === 'c7');
  assert.equal(old.state, d.UNKNOWN);
  assert.match(old.evidence.en, /version without the counters map_owner_\* \(beta\.25 and newer\)/);
  assert.match(old.evidence.de, /Version ohne die Zaehler map_owner_\* \(ab beta\.25\)/);
  const root2 = tmp(); makeRun(root2, 'sd_lauf1_OLDSHELL2', { air: AIR_C, gate: GATE17, hmi: { ...HMI_OK, nav_proxy_errors: 2, nav_proxy_installs: 0 } });
  assert.equal(d.analyse(d.findRuns([root2])[0], false).cluster.find((s) => s.id === 'c7').state, d.FAIL);
  // cp_connected_state: not 2 while a picture ran is a note (isCarPlayActive unreliable), not a failure
  const unsure = cluster({ hmi: { cp_connected_state: 1 } });
  assert.equal(unsure.step('c7').state, d.PASS);
  assert.match(unsure.text('c7'), /CarPlay according to the HMI 1 \(not connected\)/);
  assert.match(unsure.step('c7').evidence.en, /Note: a phone picture ran, but cp_connected_state is not 2 \(connected\).*isCarPlayActive query is unreliable/);
  assert.match(unsure.step('c7').evidence.de, /ist die Abfrage isCarPlayActive des Radios unzuverlaessig/);
  assert.equal(unsure.step('c7').hint, null);
  assert.equal(cluster({ hmi: { cp_connected_state: 0 } }).step('c7').state, d.PASS);
  assert.match(cluster({ hmi: { cp_connected_state: 0 } }).text('c7'), /\(unknown\)/);
  // no picture ran at all: no note
  assert.doesNotMatch(cluster({ hmi: { cp_connected_state: 1, video_active_now: 0, video_header_ok: 0 } }).text('c7'), /isCarPlayActive/);
  // connected: no note
  assert.doesNotMatch(cluster({ hmi: { cp_connected_state: 2 } }).text('c7'), /isCarPlayActive/);
  // the chain of the sign of life without the new native counters (an older video part): shown with dashes
  const air = { ...AIR_C }; delete air.keepalive_seen; delete air.keepalive_flag_writes;
  const car = { ...CAR_C }; delete car.keepalive_bits_seen; delete car.alive_notes;
  const root3 = tmp(); const dir3 = makeRun(root3, 'sd_lauf1_NOCHAIN1', { air, gate: GATE17, hmi: HMI_C, events: EVENTS_OK + GATE_EVENTS + cfgEvent(SPS_BASE31, PPS_BASE31) });
  write(dir3, 'hook_mst2-eu-carrier.state', stage('carrier', car));
  const a3 = d.analyse(d.findRuns([root3])[0], false);
  assert.equal(a3.cluster.find((s) => s.id === 'c7').state, d.PASS);
  assert.doesNotMatch(a3.cluster.find((s) => s.id === 'c7').evidence.en, /sign-of-life chain/);
  assert.equal(a3.clusterFacts.hmi_shell.keepalive_seen, null);
  assert.equal(a3.clusterFacts.hmi_shell.alive_notes, null);
});

test('cluster: the limiter is off by default now - the text says so', () => {
  const x = extras({ air: { rate_budget_kbps: 0 } });
  assert.equal(x.step('x3').state, d.UNKNOWN);
  assert.match(x.text('x3'), /off \(the default since beta\.25/);
  assert.match(x.text('x3'), /Voreinstellung seit beta\.25/);
});

test('cluster: the report (German and English) and the JSON carry the section', () => {
  const c = cluster({ hmi: { map_switch_gate: 6, map_switch_sent: 0, map_switch_ic_state: 3 } });
  const text = execFileSync(process.execPath, [TOOL, c.root, '--lang', 'both']).toString();
  assert.match(text, /--- Kombi-Anzeige \(Kartenwechsel, Uebernahme des Werksstroms, Nachtmodus-Haken, Meldungen zwischen den Teilen, HMI-Huelle\)/);
  assert.match(text, /--- Cluster display \(map switch, takeover of the factory stream, night hook, messages between the parts, HMI shell\)/);
  assert.match(text, /HMI-Huelle: Kartenbesitzer, Huellen um Navigation und CarPlay, Wiederherstellung, Bild-Lease/);
  assert.match(text, /HMI shell: map owner, proxies around navigation and CarPlay, recovery, video lease/);
  assert.match(text, /Kartenwechsel ins Kombi: welche Bedingung haelt ihn auf/);
  assert.match(text, /Map switch to the cluster: which condition holds it back/);
  assert.match(text, /The switch was never sent\. It is held back by: The cluster map service is not ready \(icState 3, expected READY = 10\)/);
  assert.match(text, /Es haelt auf: Der Kartendienst des Kombis ist nicht bereit/);
  const json = JSON.parse(execFileSync(process.execPath, [TOOL, c.root, '--json']).toString());
  assert.equal(json[0].firstFailCluster, 'c1');
  assert.equal(json[0].steps.filter((s) => /^c\d+$/.test(s.id)).length, 7);
  assert.equal(json[0].cluster.map_switch.blocked_by, 6);
  assert.equal(json[0].cluster.hmi_shell.map_owner_mode, 1);
  assert.equal(json[0].cluster.cluster_picture.sps_width, 1010);
  assert.equal(json[0].cluster.carrier.takeovers, 2);
  assert.equal(json[0].cluster.night_hook.calls, 12);
});

// ---- beta.25: the protection block at the very top of every report (steps p1, p2)

const NATIVE_INC = path.join(__dirname, '..', 'native', 'delphi-qnx', 'include');
/** a text constant of a C header: #define NAME "text" (the same literals the radio writes, so the tool cannot drift away from the code) */
function cDefine(file, name) {
  const m = new RegExp(`#define ${name} "([^"]*)"`).exec(fs.readFileSync(path.join(NATIVE_INC, file), 'utf8'));
  assert.ok(m, `${name} in ${file}`);
  return m[1];
}
const TRIP_BOOT_LINE = 'guard boot: PROTECTION TRIPPED: boot 3 in a row did not stay up: every part off now, journal phase T (reinstall or rearm file ends it)\n';   // as dcc_boot_tripped() writes it
const TRIP_BOOT_EVENT = 't=0 boot PROTECTION TRIPPED: boot 3 in a row did not stay up: every part off now, journal phase T (reinstall or rearm file ends it)\n';
const AP_OK = 'A1 1 3 0 0 07 6FD2\n';          // level 1, cap 3: the vector of the C test
const AP_OFF = 'A1 X 0 9 1 99 AD07\n';         // level X: the vector of the C test
const J_TRIP = 'J1 T 04 B 50CF\n';

function protection(options, extra = {}) {
  const root = tmp();
  const dir = makeRun(root, 'sd_lauf1_PROT0001', options);
  for (const [name, text] of Object.entries(extra)) write(dir, name, text);
  const a = d.analyse(d.findRuns([root])[0], false);
  const step = (id) => a.protection.find((s) => s.id === id);
  return { root, dir, a, p1: step('p1'), p2: step('p2'), de: (s) => s.title.de + ' | ' + s.evidence.de + ' | ' + (s.hint ? s.hint.de : ''), en: (s) => s.title.en + ' | ' + s.evidence.en + ' | ' + (s.hint ? s.hint.en : '') };
}

test('protection: a normal run says "not tripped" and "confirmed"', () => {
  const p = protection({ apJournal: AP_OK });
  assert.equal(p.p1.state, d.PASS); assert.equal(p.p1.title.de, 'Schutz nicht ausgeloest'); assert.equal(p.p1.title.en, 'Protection not tripped');
  assert.equal(p.p2.state, d.PASS);
  assert.equal(p.a.firstFailProtection, null);
  assert.equal(p.a.protectionFacts.kind, 'none');
  assert.equal(p.a.firstFailGeneral, null, 'the old general part is not touched by the new block');
  // the fixture of the real beta.24 run folder: no boot-state file, one trial boot: still "not tripped"
  const q = protection({ journal: 'J1 P 01 - 0423\n', hmi: { ...HMI_OK, boot_confirmed: 0 } }, { 'hook_mst2-eu-boot-state': '1' });
  assert.equal(q.p1.state, d.PASS);
  assert.equal(q.p2.state, d.UNKNOWN, 'no proof of the confirmation in the folder: unknown, not "ok"');
});

test('protection: every sign of a tripped breaker is enough, the report says "alle Teile aus" and how to switch it on again', () => {
  const signs = {
    'journal phase T': [{ journal: J_TRIP }, {}],
    'boot-state 0': [{}, { 'hook_mst2-eu-boot-state': '0' }],
    'the line PROTECTION TRIPPED in the guard log': [{ guard: TRIP_BOOT_LINE }, {}],
    'the line PROTECTION TRIPPED in the event log': [{ events: EVENTS_OK + TRIP_BOOT_EVENT }, {}],
    'the kill file of the breaker': [{}, { 'hook_mst2-eu-disable': 'boot-loop breaker tripped\n' }],
  };
  for (const [name, [options, extra]] of Object.entries(signs)) {
    const p = protection({ apJournal: AP_OK, ...options }, extra);
    assert.equal(p.p1.state, d.FAIL, name);
    assert.equal(p.p1.title.de, 'SCHUTZ AUSGELOEST: alle Teile aus', name);
    assert.equal(p.p1.title.en, 'PROTECTION TRIPPED: all parts off', name);
    assert.equal(p.a.firstFailProtection.id, 'p1', name);
    assert.equal(p.a.protectionFacts.kind, 'boot', name);
    assert.match(p.de(p.p1), /mst2-eu-rearm/, name); assert.match(p.de(p.p1), /neu installieren/, name);
    assert.match(p.en(p.p1), /mst2-eu-rearm/, name); assert.match(p.en(p.p1), /reinstall/, name);
    assert.equal(p.p2.state, d.SKIP, `${name}: nothing is confirmed in a boot that is held off`);
  }
  // all signs together name all of them
  const all = protection({ journal: J_TRIP, guard: TRIP_BOOT_LINE, events: EVENTS_OK + TRIP_BOOT_EVENT, apJournal: AP_OK }, { 'hook_mst2-eu-boot-state': '0', 'hook_mst2-eu-disable': 'boot-loop breaker tripped\n' });
  assert.match(all.de(all.p1), /Phase T \(4 Starts/); assert.match(all.de(all.p1), /boot-state = 0/); assert.match(all.de(all.p1), /Zeile "PROTECTION TRIPPED: boot 3 in a row/); assert.match(all.de(all.p1), /Notfalldatei/);
  assert.match(all.en(all.p1), /phase T \(4 unconfirmed boots/); assert.match(all.en(all.p1), /kill file the breaker itself creates/);
});

test('protection: level X of the ladder is a trip of the CarPlay hooks only, and says so', () => {
  const onlyJournal = protection({ apJournal: AP_OFF });
  assert.equal(onlyJournal.p1.state, d.FAIL);
  assert.equal(onlyJournal.a.protectionFacts.kind, 'ladder');
  assert.match(onlyJournal.p1.title.de, /^SCHUTZ AUSGELOEST: CarPlay-Haken aus \(Stufe X\)/);
  assert.match(onlyJournal.p1.title.en, /^PROTECTION TRIPPED: CarPlay hooks off \(level X\)/);
  assert.doesNotMatch(onlyJournal.p1.title.de, /alle Teile aus/, 'the other parts run: it must not claim "all parts off"');
  assert.match(onlyJournal.de(onlyJournal.p1), /NICHT ausgeloest/);
  assert.match(onlyJournal.de(onlyJournal.p1), /mst2-eu-rearm/);
  assert.equal(onlyJournal.p2.state, d.PASS, 'the boot itself was confirmed');
  // the line of the radio in the persistent log (and no journal copy): still found, and the level X lines too
  const line = 's99 t=0 LX ' + cDefine('dcc_ap.h', 'DCC_AP_TRIP_START_STORED') + '\n';
  const onlyLog = protection({ apJournal: null, apLog: line });
  assert.equal(onlyLog.p1.state, d.FAIL); assert.equal(onlyLog.a.protectionFacts.kind, 'ladder');
  const onlyLevelLines = protection({ apJournal: null, apLog: 's05 t=0 LX start: level of the next connection (0 pass-through, 1 schema A, 2 + sender, 3 + map options, 9 = off) 9\n' });
  assert.equal(onlyLevelLines.p1.state, d.FAIL, 'lines at level X are a sign, too (runs of beta.18 to beta.24)');
  // both together: the verdict is the stronger one, the ladder is named as well
  const both = protection({ journal: J_TRIP, apJournal: AP_OFF });
  assert.equal(both.a.protectionFacts.kind, 'both'); assert.equal(both.p1.title.de, 'SCHUTZ AUSGELOEST: alle Teile aus'); assert.match(both.de(both.p1), /zusaetzlich: journal_ap\.txt: Stufe X/);
  // a lowered level that is not X is not a trip
  const lowered = protection({ apJournal: 'A1 2 2 1 0 12 F1F9\n' });
  assert.equal(lowered.p1.state, d.PASS);
});

test('protection: "unknown (Dateien fehlen)" when nothing can be read, never a false "not tripped"', () => {
  const none = protection({ journal: null, guard: null, events: null, hmi: null, air: null, gate: null, rgi: null });
  assert.equal(none.p1.state, d.UNKNOWN); assert.equal(none.p1.title.de, 'Schutz: unbekannt (Dateien fehlen)'); assert.equal(none.p1.title.en, 'Protection: unknown (files missing)');
  assert.match(none.p1.evidence.de, /journal_boot\.txt/); assert.match(none.p1.evidence.de, /hook_mst2-eu-boot-state/);
  const damaged = protection({ journal: 'J1 O 00 - 0000\n', guard: null });
  assert.equal(damaged.p1.state, d.UNKNOWN, 'a damaged journal tells nothing');
  const apOnly = protection({ journal: null, guard: null, apJournal: AP_OK });
  assert.equal(apOnly.p1.state, d.UNKNOWN, 'only the ladder is known: the breaker cannot be judged');
  const stateOnly = protection({ journal: null, guard: null }, { 'hook_mst2-eu-boot-state': '1' });
  assert.equal(stateOnly.p1.state, d.PASS, 'the state file of this boot says the parts ran');
  assert.equal(none.a.firstFailProtection, null, 'unknown is not a failure');
});

test('protection: "boot confirm gave up" is found, a retry that worked is told apart', () => {
  const gaveUpLine = 'guard boot: boot confirm gave up after 12 attempts (journal not written), this boot stays unconfirmed, the next boot counts one more\n';
  const gave = protection({ journal: 'J1 P 01 - 0423\n', hmi: { ...HMI_OK, boot_confirmed: 0 }, guard: gaveUpLine });
  assert.equal(gave.p1.state, d.PASS, 'the breaker itself did not trip');
  assert.equal(gave.p2.state, d.FAIL); assert.equal(gave.a.firstFailProtection.id, 'p2');
  assert.match(gave.p2.evidence.de, /boot confirm gave up after 12 attempts/); assert.match(gave.p2.hint.de, /12-mal/);
  assert.match(gave.en(gave.p2), /never worked/); assert.equal(gave.a.protectionFacts.gave_up, true);
  // the same through the event log
  const viaEvent = protection({ journal: 'J1 P 01 - 0423\n', hmi: { ...HMI_OK, boot_confirmed: 0 }, events: EVENTS_OK + 't=230000 boot boot confirm gave up after 12 attempts (journal not readable), this boot stays unconfirmed, the next boot counts one more\n' });
  assert.equal(viaEvent.p2.state, d.FAIL);
  // the counters of the video part
  const viaCounter = protection({ journal: 'J1 P 01 - 0423\n', hmi: { ...HMI_OK, boot_confirmed: 0 }, gate: { ...GATE_OK, boot_confirm_tries: 12, boot_confirm_state: 3 } });
  assert.equal(viaCounter.p2.state, d.FAIL); assert.match(viaCounter.p2.evidence.de, /12 Versuch/);
  // failed, then worked
  const worked = protection({ guard: 'guard boot: boot confirm failed, trying again every 10 s (at most 12 attempts)\nguard boot: boot confirm worked after an earlier failed attempt\nguard boot: boot confirmed (stayed up)\n', gate: { ...GATE_OK, boot_confirm_tries: 3, boot_confirm_state: 1 } });
  assert.equal(worked.p2.state, d.PASS); assert.match(worked.p2.evidence.de, /erster Versuch war fehlgeschlagen/); assert.match(worked.p2.evidence.de, /3 Versuch/);
  // failed and still failing at the end of the log
  const failing = protection({ journal: 'J1 P 01 - 0423\n', hmi: { ...HMI_OK, boot_confirmed: 0 }, guard: 'guard boot: boot confirm failed, trying again every 10 s (at most 12 attempts)\n' });
  assert.equal(failing.p2.state, d.FAIL); assert.match(failing.p2.evidence.de, /kein Erfolg/);
  // the HMI bundle confirmed in the end although the video part gave up
  const hmiWon = protection({ journal: 'J1 O 00 - 5483\n', guard: gaveUpLine });
  assert.equal(hmiWon.p2.state, d.FAIL, 'the line is a fact of this run and is shown, even if the HMI bundle confirmed meanwhile');
});

test('protection: the texts the C code writes are the ones the tool reads (the literals are taken from the headers)', () => {
  const trip = cDefine('dcc_boot.h', 'DCC_BOOT_TRIP_TEXT');
  assert.equal(trip, 'PROTECTION TRIPPED: ');
  for (const name of ['DCC_AP_TRIP_DOWN', 'DCC_AP_TRIP_START_OPEN', 'DCC_AP_TRIP_START_STORED']) {
    const text = cDefine('dcc_ap.h', name);
    assert.ok(text.startsWith(trip), `${name} starts like the breaker's line`);
    assert.match(text, /CarPlay hooks/, `${name} names the hooks (how the tool tells it from the breaker's line)`);
    assert.ok(text.length <= 183 - 20, `${name} fits a line of the persistent log with the longest prefix`);
    const p = protection({ apJournal: null, apLog: `s07 t=1234 LX ${text}\n` });
    assert.equal(p.p1.state, d.FAIL, name); assert.equal(p.a.protectionFacts.kind, 'ladder', name);
    const viaEvents = protection({ apJournal: AP_OK, events: EVENTS_OK + `t=0 airplay ${text}\n` });
    assert.equal(viaEvents.a.protectionFacts.kind, 'ladder', `${name} through the event log`);
  }
  // the breaker's three lines (the deciding process, a later boot, another process) are read as "all parts off"
  const src = fs.readFileSync(path.join(NATIVE_INC, 'dcc_boot.h'), 'utf8');
  const bits = [...src.matchAll(/dcc_boot_tripped(?:_seen)?\("([^"]*)"/g)].map((m) => m[1]);
  assert.ok(bits.length >= 4, 'the header has its trip lines');
  for (const bit of bits) {
    const p = protection({}, { 'hook_mst2-eu-rgi.log': `guard boot: ${trip}${bit}\n` });
    assert.equal(p.p1.state, d.FAIL, bit); assert.equal(p.a.protectionFacts.kind, 'boot', bit);
  }
  // the gave-up text of the C code
  const gave = /dcc_stage_text\(text, sizeof\(text\), 0, "(boot confirm gave up[^"]*)"\)/.exec(src);
  assert.ok(gave, 'the header has the gave-up line');
  const p = protection({ journal: 'J1 P 01 - 0423\n', hmi: { ...HMI_OK, boot_confirmed: 0 } }, { 'hook_mst2-eu-rgi.log': `guard boot: ${gave[1]}12 attempts (journal not written)\n` });
  assert.equal(p.p2.state, d.FAIL);
  // the fields the tool reads from the video part exist in the C code
  const gateSrc = fs.readFileSync(path.join(__dirname, '..', 'native', 'delphi-qnx', 'src', 'video_gate.c'), 'utf8');
  assert.match(gateSrc, /ITEM\("boot_confirm_tries"/); assert.match(gateSrc, /ITEM\("boot_confirm_state"/);
});

test('protection: the block is the FIRST section of every report (German and English) and in the JSON', () => {
  const root = tmp();
  const dir = makeRun(root, 'sd_lauf1_PROT0002', { journal: J_TRIP, guard: TRIP_BOOT_LINE, apJournal: AP_OK });
  write(dir, 'hook_mst2-eu-boot-state', '0');
  const text = execFileSync(process.execPath, [TOOL, root, '--lang', 'both']).toString();
  for (const [head, headline] of [['--- Schutz (zuerst lesen', 'SCHUTZ AUSGELOEST: alle Teile aus'], ['--- Protection (read first', 'PROTECTION TRIPPED: all parts off']]) {
    const at = text.indexOf(head);
    assert.ok(at > 0, head);
    const sectionsBefore = text.slice(text.lastIndexOf('=== ', at), at).split('\n').filter((l) => l.startsWith('--- '));
    assert.equal(sectionsBefore.length, 0, `${head}: no other section before it`);
    const next = text.indexOf('--- ', at + 4);
    const block = text.slice(at, next);
    assert.ok(block.includes(headline), `${head}: the headline is in the block`);
    assert.match(block, /\[FAIL\]  1\. /);
    assert.ok(text.indexOf(headline) < text.indexOf(head === '--- Schutz (zuerst lesen' ? '--- Allgemein' : '--- General', at), `${head}: before the general part`);
    const dur = text.indexOf(head === '--- Schutz (zuerst lesen' ? 'Dauer: ' : 'Duration: ', at);
    assert.ok(dur > at && dur > text.indexOf(headline, at), `${head}: the duration line follows the protection block`);
  }
  const json = JSON.parse(execFileSync(process.execPath, [TOOL, root, '--json']).toString());
  assert.equal(json[0].firstFailProtection, 'p1');
  assert.deepEqual(json[0].steps.slice(0, 2).map((s) => [s.id, s.state]), [['p1', 'FAIL'], ['p2', 'SKIP']]);
  assert.equal(json[0].protection.kind, 'boot'); assert.equal(json[0].protection.verdict, 'FAIL'); assert.equal(json[0].protection.boot_tripped, true);
  // a run that is fine: the first block says so, it is still the first one
  const ok = tmp();
  makeRun(ok, 'sd_lauf1_PROT0003', { apJournal: AP_OK });
  const okText = execFileSync(process.execPath, [TOOL, ok, '--lang', 'de']).toString();
  assert.ok(okText.indexOf('Schutz nicht ausgeloest') > 0 && okText.indexOf('Schutz nicht ausgeloest') < okText.indexOf('--- Allgemein'));
  // several runs: each has its own block
  makeRun(ok, 'sd_lauf2_PROT0004', { journal: J_TRIP, cycle: 5 });
  const two = execFileSync(process.execPath, [TOOL, ok, '--lang', 'de']).toString();
  assert.equal((two.match(/--- Schutz \(zuerst lesen/g) || []).length, 2);
  assert.equal((two.match(/SCHUTZ AUSGELOEST: alle Teile aus/g) || []).length, 1);
});

test('protection: a folder without any file of the radio never throws', () => {
  const root = tmp();
  fs.mkdirSync(path.join(root, 'sd_lauf1_EMPTY001'));
  fs.writeFileSync(path.join(root, 'sd_lauf1_EMPTY001', 'herzschlag.txt'), 'xx');
  fs.writeFileSync(path.join(root, 'sd_lauf1_EMPTY001', 'hook_mst2-eu-boot-state'), Buffer.from([0, 255, 7]));
  fs.writeFileSync(path.join(root, 'sd_lauf1_EMPTY001', 'hook_mst2-eu-disable'), '');
  const out = execFileSync(process.execPath, [TOOL, root, '--lang', 'de']).toString();
  assert.match(out, /Schutz: unbekannt \(Dateien fehlen\)/);
});

// ---- beta.25: the arrows section (steps f1..f12). All data is SYNTHETIC: invented numbers, no street, place or position anywhere.

const { spawnSync } = require('node:child_process');

const SND_OK = { tx_5200_total: 3, tx_5200_in_session: 3, wait_loc_active: 0, loc_fallback_used: 0, sessions_seen: 1, session_no: 1, tx_5200_failed: 0, loc_wait_last_ms: 1800, switch_off_active: 0, switch_changes: 0 };
// state_seq 1031 = the states 0, 3, 1; 120 + 14 + 6 messages = 140 = applied + not applied
const RGI_NEW = { ...RGI_OK, route_messages_applied: 140, route_messages_not_applied: 0, route_active: 1, rx_5201: 120, rx_5202: 14, rx_5203: 0, rx_5204: 6, rx_52_other: 0, own_5200_seen: 3, last_state: 1, loc_seen: 1, session_no: 1, hidden_by_silence: 0, ended_by_state0: 0, forgotten_cache: 0, new_route_detected: 0, max_gap_5201_ms: 9200, fields_ignored: 0, first_rx_after_loc_ms: 2400, state_seq: 1031, switch_off_active: 0, switch_changes: 0, marker_write_failed: 0, trace_clears: 0 };
const HMI_NEW = { ...HMI_OK, state_fields_ignored: 0, rgi_state_now: 1, guidance_hidden: 0, publish_unchanged_skipped: 30, publish_yielded_factory: 0, rtt_invalidated: 0, street_fallback_used: 2, maneuver_unmapped: 0, gate_far_publishes: 12, reroute_held: 0, arrival_shown: 0, switch_off_active: 0, turnto_mode: 0, clears_state0: 1, clears_silence: 0, clears_switch: 0, clears_instructions: 0, clears_disconnect: 0, clears_other: 0, guidance_errors: 0, guidance_selfoff: 0, arrows_sent: 90, values_clamped: 0, hmi_trace_lines: 40, hmi_trace_resets: 0, hmi_trace_errors: 0, end_held: 1, instructions_reads: 100, instructions_carplay_now: 0, cp_connected_state: 2, publish_clears: 1, rgi_mtime_refreshes: 5 };
const HMI_TRACE_OK = ['S z=0',
  'c=101500 main=13 dir=64 dist=480 bar=-1 rtt=1500 dest=14000 ln=0 why=gate',
  'c=101510 main=13 dir=64 dist=190 bar=95 rtt=1490 dest=13900 ln=0 why=publish',
  'c=101520 main=13 dir=64 dist=150 bar=75 rtt=1480 dest=13860 ln=2 why=publish',
  'c=101805 main=0 dir=0 dist=-1 bar=-1 rtt=-1 dest=-1 ln=0 why=clear:state0', ''].join('\n');
const RGI_TRACE_OK = ['R t=0 k=0 n=0 c=4500000',
  't=0 m=E s=0 i=-1 ty=-1 an=1000 d=-1 st=0 r=-1 D=-1 ln=0 tl=0,0 a=0 e=5 v=1',
  't=1200 m=E s=0 i=-1 ty=-1 an=1000 d=-1 st=0 r=-1 D=-1 ln=0 tl=0,0 a=0 e=6 v=0',
  't=5000 m=5201 s=1 i=0 ty=1 an=-90 d=840 st=840 r=1020 D=14000 ln=0 tl=11,4 a=1',
  't=99000 m=E s=1 i=0 ty=1 an=-90 d=840 st=840 r=1020 D=14000 ln=0 tl=11,4 a=0 e=1 v=0', ''].join('\n');
const DATE_OK = 'Wed Jan 01 10:20:00 UTC 2031';   // a plausible radio clock; the fixtures of the older tests use the 2015 default of a radio without a time source

/** one run with the arrow counters of the new stand; null for a part writes no file for it (the old stand) */
function arrows({ rgi, hmi, rgisend, hmiTrace = HMI_TRACE_OK, rgiTrace = RGI_TRACE_OK, featArrows = null, date = DATE_OK, events = EVENTS_OK, cycle = 100, options = {} } = {}) {
  const pick = (base, over) => (over === null ? null : { ...base, ...(over || {}) });
  const root = tmp();
  const dir = makeRun(root, 'sd_lauf1_ARROW001', { rgi: pick(RGI_NEW, rgi), hmi: pick(HMI_NEW, hmi), events, cycle, date });
  const sender = pick(SND_OK, rgisend);
  if (sender) write(dir, 'hook_mst2-eu-stage-rgisend.txt', stage('rgisend', sender));
  if (hmiTrace !== null) write(dir, 'hook_mst2-eu-hmi.trace', hmiTrace);
  if (rgiTrace !== null) write(dir, 'hook_mst2-eu-rgi.trace', rgiTrace);
  if (featArrows !== null) write(dir, 'hook_mst2-eu-feat-arrows', featArrows);
  const a = d.analyse(d.findRuns([root])[0], false, options);
  const step = (id) => a.arrows.find((s) => s.id === id);
  const text = (id, lang = 'de') => { const s = step(id); return `${s.evidence[lang]}${s.hint ? ' ' + s.hint[lang] : ''}`; };
  return { root, dir, a, step, state: (id) => step(id).state, text };
}
const states = (r) => r.a.arrows.map((s) => `${s.id}:${s.state}`).join(' ');

test('arrows: the state sequence of the relay is decoded (a leading 1, one digit per change, at most 8)', () => {
  assert.deepEqual(d.decodeStateSeq(103603161).states, [0, 3, 6, 0, 3, 1, 6, 1]);   // the example of the relay's documentation
  assert.deepEqual(d.decodeStateSeq(166666666).states, [6, 6, 6, 6, 6, 6, 6, 6]);
  assert.deepEqual(d.decodeStateSeq(10).states, [0]);
  assert.deepEqual(d.decodeStateSeq(1031).states, [0, 3, 1]);
  assert.deepEqual(d.decodeStateSeq(0).states, []);                                  // no change yet
  for (const bad of [1, 17, 266, 1666666667, 166666667, 199999999, 1.5, -1031, undefined, NaN]) assert.equal(d.decodeStateSeq(bad), null, String(bad));
});

test('arrows: the helpers - HHMM, the year of the radio clock, the trace readers (numbers only)', () => {
  assert.equal(d.parseHHMM('1435'), 14 * 60 + 35); assert.equal(d.parseHHMM('14:35'), 875); assert.equal(d.parseHHMM('0000'), 0); assert.equal(d.parseHHMM('2359'), 1439);
  for (const bad of ['2400', '1260', '935', '14h35', '', null, undefined, '1435x']) assert.equal(d.parseHHMM(bad), null, String(bad));
  assert.equal(d.radioYear('Zyklus=3 von 800\nSun Feb 01 07:05:52 UTC 2015\n'), 2015);
  assert.equal(d.radioYear('Zyklus=3 von 800\nWed Jan 01 10:20:00 UTC 2031\n'), 2031);
  assert.equal(d.radioYear('Zyklus=3 von 800\n'), null); assert.equal(d.radioYear(null), null);
  const h = d.parseHmiTrace(`${HMI_TRACE_OK}R\nS z=60\nc=101900 main=2 dir=0 dist=-1 bar=-1 rtt=-1 dest=-1 ln=0 why=publish\nTeststrasse 12 nicht lesbar\nc=256100 main=1 dir=0 dist=1 bar=1 rtt=1 dest=1 ln=0 why=publish\nc=1019`);
  assert.equal(h.lines.length, 5); assert.equal(h.resets, 1); assert.equal(h.starts, 2); assert.equal(h.zone, 60); assert.equal(h.unreadable, 3);   // a foreign line, a clock of 25:61:00, a cut-off line
  assert.deepEqual([h.lines[1].main, h.lines[1].dist, h.lines[1].rtt, h.lines[1].why], [13, 190, 1490, 'publish']);
  assert.ok(h.lines.every((l) => !/Teststrasse/.test(l.text)));
  assert.equal(d.parseHmiTrace(null), null);
  const r = d.parseRgiTrace(`${RGI_TRACE_OK}R t=20000 k=1 n=1 c=4600000\nt=5 m=5204 s=1 i=0 ty=1 an=-90 d=840 st=840 r=1020 D=14000 ln=2 tl=1,1 a=1\nsome words of a text\nt=6 m=E e=1x\n`);
  assert.equal(r.lines.length, 5); assert.equal(r.starts, 1); assert.equal(r.clears, 1); assert.equal(r.unreadable, 2);
  assert.deepEqual(r.events, { 1: 1, 5: 1, 6: 1 }); assert.equal(r.messages['5201'], 1); assert.equal(r.messages['5204'], 1);
  assert.equal(d.parseRgiTrace(undefined), null);
});

test('arrows: a clean run - f1..f10 PASS, f11 and f12 stay a question for a person, no step is FAIL', () => {
  const r = arrows();
  assert.deepEqual(r.a.arrows.map((s) => s.id), ['f1', 'f2', 'f3', 'f4', 'f5', 'f6', 'f7', 'f8', 'f9', 'f10', 'f11', 'f12']);
  assert.equal(states(r), 'f1:PASS f2:PASS f3:PASS f4:PASS f5:PASS f6:PASS f7:PASS f8:PASS f9:PASS f10:PASS f11:UNKNOWN f12:UNKNOWN');
  assert.equal(r.a.firstFailArrows, null);
  assert.ok(r.a.arrows.every((s) => s.group === 'F'));
  assert.match(r.text('f2'), /gesendet insgesamt 3, in dieser Sitzung 3/);
  assert.match(r.text('f2', 'en'), /sent in total 3, in this session 3/);
  assert.match(r.text('f3'), /0x5201 120, 0x5202 14, 0x5204 6 \(Spuren\)/);
  assert.match(r.text('f3'), /erste Antwort 2400 ms nach der Ortsmeldung/);
  assert.match(r.text('f4'), /angewendet 140, nicht angewendet 0/);
  assert.match(r.text('f5'), /Zustandsfolge \(1031\) 0 keine Route -> 3 laedt -> 1 Route gesetzt/);
  assert.match(r.text('f5', 'en'), /state sequence \(1031\) 0 no route -> 3 loading -> 1 route set/);
  assert.match(r.text('f5'), /laengste Pause zwischen zwei 0x5201 9200 ms \(Haltezeit 45000 ms\)/);
  assert.match(r.text('f5'), /Spur des Relais: 4 Zeilen, Ereignisse versteckt \(Stille\) 1x, neue Sitzung 1x, erste Ortsmeldung der Sitzung 1x/);
  assert.match(r.text('f9'), /Pfeil-Zustaende zum Zeichnen 90, veroeffentlicht ok 60, Fehler 0/);
  assert.match(r.text('f10'), /insgesamt 1: Zustand 0 \(Route zu Ende\) 1, Stille \/ Haltezeit abgelaufen 0/);
  assert.equal(r.a.arrowsFacts.relay.state_seq.states.join(','), '0,3,1');
  assert.equal(r.a.arrowsFacts.sender.total, 3);
});

test('arrows: old runs without the new counters - UNKNOWN, never FAIL, never an exception', () => {
  // the stand of beta.24: only the eight old counters of the rgi part, no rgisend part, no arrow counters of the HMI, no traces
  const root = tmp();
  makeRun(root, 'sd_lauf1_OLD00001');
  const a = d.analyse(d.findRuns([root])[0], false);
  const byId = Object.fromEntries(a.arrows.map((s) => [s.id, s.state]));
  assert.equal(a.firstFailArrows, null);
  assert.ok(a.arrows.every((s) => s.state !== d.FAIL && s.state !== d.SKIP), JSON.stringify(byId));
  for (const id of ['f2', 'f3', 'f4', 'f5', 'f6', 'f8', 'f9', 'f10', 'f11', 'f12']) assert.equal(byId[id], d.UNKNOWN, id);
  assert.match(a.arrows.find((s) => s.id === 'f3').evidence.de, /keine Zaehler rx_5201/);
  assert.match(a.arrows.find((s) => s.id === 'f9').evidence.en, /no counters arrows_sent/);
  assert.equal(a.arrowsFacts.relay, null); assert.equal(a.arrowsFacts.sender, null); assert.equal(a.arrowsFacts.hmi, null);
  // the old HMI counter state_reads_failed alone is no reason for red
  const root2 = tmp();
  makeRun(root2, 'sd_lauf1_OLD00002', { hmi: { ...HMI_OK, state_reads_ok: 0, state_reads_failed: 50 } });
  assert.equal(d.analyse(d.findRuns([root2])[0], false).arrows.find((s) => s.id === 'f7').state, d.UNKNOWN);
  // a run that has an HMI stage file but nothing else of the arrows
  const root3 = tmp();
  makeRun(root3, 'sd_lauf1_OLD00003', { air: null, gate: null, rgi: null, events: null });
  assert.doesNotThrow(() => d.analyse(d.findRuns([root3])[0], false, { fotoZeit: '1015', fotoEta: '1040' }));
  // a folder with nothing of the radio at all
  const root4 = tmp();
  fs.mkdirSync(path.join(root4, 'sd_lauf1_NONE0001')); fs.writeFileSync(path.join(root4, 'sd_lauf1_NONE0001', 'herzschlag.txt'), 'xx');
  const none = d.analyse(d.findRuns([root4])[0], false, { fotoZeit: '1015', fotoEta: '1040' });
  assert.equal(none.firstFailArrows, null); assert.ok(none.arrows.every((s) => s.state === d.UNKNOWN));
  // the old text report and the JSON still work and name the section
  const out = execFileSync(process.execPath, [TOOL, root, '--lang', 'de']).toString();
  assert.match(out, /--- Pfeile \(native Pfeile im Kombi/);
});

test('arrows f1: the component was omitted - FAIL, and the later data steps are not reached', () => {
  const r = arrows({ events: EVENTS_OK.replace('route guidance component offered to the phone', 'route guidance component omitted: kill switch') });
  assert.equal(r.state('f1'), d.FAIL); assert.match(r.text('f1'), /omitted: kill switch/);
  assert.deepEqual(['f2', 'f3', 'f4'].map(r.state), [d.SKIP, d.SKIP, d.SKIP]);
  assert.equal(r.a.firstFailArrows.id, 'f1');
  assert.equal(arrows({ events: 't=1 ipod something else\n' }).state('f1'), d.UNKNOWN);
});

test('arrows f2: 0x5200 never sent - FAIL with the reason, or UNKNOWN for a run that was too short', () => {
  const none = { tx_5200_total: 0, tx_5200_in_session: 0 };
  let r = arrows({ rgisend: { ...none, switch_off_active: 1 }, rgi: { rx_5201: 0, rx_5202: 0, rx_5204: 0, route_messages_applied: 0 } });
  assert.equal(r.state('f2'), d.FAIL); assert.match(r.text('f2'), /Schalter der Pfeile steht auf AUS/);
  assert.deepEqual(['f3', 'f4'].map(r.state), [d.SKIP, d.SKIP]); assert.equal(r.a.firstFailArrows.id, 'f2');
  r = arrows({ rgisend: { ...none, wait_loc_active: 1 } });
  assert.equal(r.state('f2'), d.FAIL); assert.match(r.text('f2'), /wartet noch auf die Ortsmeldung/);
  r = arrows({ rgisend: { ...none, tx_5200_failed: 4 } });
  assert.equal(r.state('f2'), d.FAIL); assert.match(r.text('f2'), /Das Senden scheiterte/); assert.match(r.text('f2', 'en'), /Sending failed/);
  r = arrows({ rgisend: none });
  assert.equal(r.state('f2'), d.FAIL); assert.match(r.text('f2'), /nicht freigegeben.*mst2-eu-rgi-ready = offered.*mst2-eu-rgi-send = 1/);
  // the switch file of the card copy says OFF although the counter was not written yet
  r = arrows({ rgisend: none, featArrows: '0\n' });
  assert.match(r.text('f2'), /Schalterdatei der Karte beginnt mit 0/); assert.match(r.text('f2'), /Schalter der Pfeile steht auf AUS/);
  // a run shorter than a minute: the sender may still be waiting for the location
  r = arrows({ rgisend: none, cycle: 5 });
  assert.equal(r.state('f2'), d.UNKNOWN); assert.match(r.text('f2'), /kuerzer als 60 s/);
  // the old stand: no counters of the sender, but the event "sent" exists - still UNKNOWN, the event is named
  r = arrows({ rgisend: null });
  assert.equal(r.state('f2'), d.UNKNOWN); assert.match(r.text('f2'), /das Ereignis "gesendet" gibt es \(Versuch 1\)/);
});

test('arrows f3: sent, but the iPhone answers nothing - FAIL with the statement about the iPhone side', () => {
  const silent = { rx_5201: 0, rx_5202: 0, rx_5204: 0, route_messages_applied: 0, route_messages_not_applied: 0, max_gap_5201_ms: 0, state_seq: 0, first_rx_after_loc_ms: 0, route_active: 0 };
  const r = arrows({ rgi: silent });
  assert.equal(r.state('f3'), d.FAIL);
  assert.match(r.step('f3').hint.de, /iPhone-Seite \/ keine Route in dieser Sitzung\?/);
  assert.match(r.step('f3').hint.de, /BEGONNEN wurde \(nicht nur angesehen\)/);
  assert.match(r.step('f3').hint.de, /nur Apple Karten und Google Maps.*nicht gemessen/);
  assert.match(r.step('f3').hint.de, /UNBELEGT/);
  assert.match(r.step('f3').hint.en, /iPhone side \/ no route in this session\?/);
  assert.match(r.step('f3').hint.en, /UNPROVEN/);
  assert.match(r.text('f3'), /erste Antwort keine/);
  assert.equal(r.state('f4'), d.SKIP); assert.equal(r.a.firstFailArrows.id, 'f3');
  // nothing received and nothing proven about the sending: no statement about the iPhone
  const r2 = arrows({ rgi: silent, rgisend: null });
  assert.equal(r2.state('f3'), d.UNKNOWN); assert.equal(r2.a.firstFailArrows, null);
});

test('arrows f4: everything refused - FAIL; skipped fields are named; a counter mismatch is shown', () => {
  let r = arrows({ rgi: { route_messages_applied: 0, route_messages_not_applied: 140 } });
  assert.equal(r.state('f4'), d.FAIL); assert.match(r.text('f4'), /angewendet 0, nicht angewendet 140/); assert.match(r.step('f4').hint.de, /keine wurde angewendet/);
  r = arrows({ rgi: { fields_ignored: 4 } });
  assert.equal(r.state('f4'), d.PASS); assert.match(r.text('f4'), /Felder uebersprungen 4.*nur das Feld, nicht die Nachricht/);
  r = arrows({ rgi: { route_messages_applied: 139 } });
  assert.equal(r.state('f4'), d.PASS); assert.match(r.text('f4'), /ACHTUNG: rx_5201 \+ rx_5202 \+ rx_5204 \(140\) ist nicht gleich angewendet \+ nicht angewendet \(139\)/);
  assert.match(r.text('f4', 'en'), /WARNING: .* does not equal applied \+ not applied \(139\)/);
});

test('arrows f5: the relay holds the arrow - the pause against the hold time of 45 s (the limit is inclusive), the state sequence in words', () => {
  assert.equal(arrows({ rgi: { max_gap_5201_ms: 45000 } }).state('f5'), d.PASS);
  let r = arrows({ rgi: { max_gap_5201_ms: 45001 } });
  assert.equal(r.state('f5'), d.FAIL); assert.match(r.step('f5').hint.de, /laenger als die Haltezeit von 45000 ms/); assert.match(r.step('f5').hint.de, /40 s ohne Bewegung/);
  assert.equal(r.a.firstFailArrows.id, 'f5');
  assert.equal(r.state('f9'), d.PASS);   // the later steps are NOT skipped: only f1..f4 are chained
  // silence only at the end of the session (the connection was cut): hidden once, no pause in the middle
  r = arrows({ rgi: { hidden_by_silence: 1, state_seq: 10316 } });
  assert.equal(r.state('f5'), d.PASS); assert.match(r.text('f5'), /versteckt wegen Stille 1x/); assert.match(r.text('f5'), /nur am Ende/);
  assert.match(r.text('f5'), /\(10316\) 0 keine Route -> 3 laedt -> 1 Route gesetzt -> 6 zur Route fahren/);
  r = arrows({ rgi: { state_seq: 103603161 } });
  assert.match(r.text('f5'), /0 keine Route -> 3 laedt -> 6 zur Route fahren -> 0 keine Route -> 3 laedt -> 1 Route gesetzt -> 6 zur Route fahren -> 1 Route gesetzt/);
  assert.match(r.text('f5', 'en'), /0 no route -> 3 loading -> 6 proceed to route -> 0 no route/);
  // an unreadable sequence does not turn the step red, and a sequence of zero changes is said so
  assert.equal(arrows({ rgi: { state_seq: 17 } }).state('f5'), d.PASS); assert.match(arrows({ rgi: { state_seq: 17 } }).text('f5'), /nicht lesbar/);
  assert.match(arrows({ rgi: { state_seq: 0 } }).text('f5'), /noch kein Wechsel/);
  // nothing received: nothing to hold
  r = arrows({ rgi: { rx_5201: 0, rx_5202: 0, rx_5204: 0, route_messages_applied: 0 } });
  assert.equal(r.state('f5'), d.UNKNOWN); assert.match(r.text('f5'), /keine 0x5201 empfangen/);
  // the relay trace says it emptied itself: older lines are missing
  r = arrows({ rgiTrace: `${RGI_TRACE_OK}R t=20000 k=1 n=2 c=4600000\n` });
  assert.match(r.text('f5'), /1x geleert \(aeltere Zeilen fehlen\)/);
});

test('arrows f6: lanes are PASS when they came, UNKNOWN when not, and never FAIL', () => {
  assert.equal(arrows().state('f6'), d.PASS);
  const r = arrows({ rgi: { rx_5204: 0, route_messages_applied: 134 } });
  assert.equal(r.state('f6'), d.UNKNOWN); assert.match(r.text('f6'), /kein Fehler/);
  assert.notEqual(r.state('f6'), d.FAIL);
});

test('arrows f7: the HMI reads - the signature of a bundle that never reads is FAIL', () => {
  assert.equal(arrows().state('f7'), d.PASS);
  let r = arrows({ hmi: { state_reads_ok: 0, state_reads_failed: 0 } });
  assert.equal(r.state('f7'), d.FAIL); assert.match(r.step('f7').hint.de, /nie gelesen/);   // the relay received 140 messages
  r = arrows({ hmi: { state_reads_ok: 0, state_reads_failed: 7 }, rgi: { rx_5201: 0, rx_5202: 0, rx_5204: 0, route_messages_applied: 0 } });
  assert.equal(r.state('f7'), d.FAIL);
  r = arrows({ hmi: { state_reads_ok: 0, state_reads_failed: 0 }, rgi: { rx_5201: 0, rx_5202: 0, rx_5204: 0, route_messages_applied: 0 } });
  assert.equal(r.state('f7'), d.UNKNOWN);
});

test('arrows f8: mode, switch, self switch-off and a CarPlay that is thought not connected - FAIL with the reason; "unknown" counts as connected', () => {
  assert.equal(arrows().state('f8'), d.PASS);
  let r = arrows({ hmi: { instructions_carplay_now: 1 } });
  assert.equal(r.state('f8'), d.FAIL); assert.match(r.step('f8').hint.de, /cards\.mode = c/); assert.match(r.step('f8').hint.en, /cards\.mode = c/);
  r = arrows({ hmi: { switch_off_active: 1 } });
  assert.equal(r.state('f8'), d.FAIL); assert.match(r.step('f8').hint.de, /Schalter der Pfeile steht auf AUS/);
  r = arrows({ featArrows: '0' });
  assert.equal(r.state('f8'), d.FAIL);
  r = arrows({ featArrows: '1\n' });
  assert.equal(r.state('f8'), d.PASS);
  r = arrows({ hmi: { guidance_selfoff: 1, guidance_errors: 5 } });
  assert.equal(r.state('f8'), d.FAIL); assert.match(r.step('f8').hint.de, /5 Fehlern in 60 s selbst abgeschaltet/);
  r = arrows({ hmi: { cp_connected_state: 1 } });
  assert.equal(r.state('f8'), d.FAIL); assert.match(r.step('f8').hint.de, /NICHT verbunden \(cp_connected_state = 1\)/);
  r = arrows({ hmi: { cp_connected_state: 0 } });
  assert.equal(r.state('f8'), d.PASS); assert.match(r.text('f8'), /unbekannt \(zaehlt als verbunden\)/);
  r = arrows({ hmi: { turnto_mode: 1 } });
  assert.match(r.text('f8'), /aktuelle Strasse zuerst/); assert.match(r.text('f8', 'en'), /current street first/);
});

test('arrows f9: published - errors, a yielding to the factory navigation and "relay showed, HMI drew nothing" are FAIL; nothing to draw is UNKNOWN', () => {
  assert.equal(arrows().state('f9'), d.PASS);
  assert.equal(arrows({ hmi: { publish_errors: 2 } }).state('f9'), d.FAIL);
  let r = arrows({ hmi: { arrows_sent: 0, publish_ok: 0, publish_yielded_factory: 9 } });
  assert.equal(r.state('f9'), d.FAIL); assert.match(r.step('f9').hint.de, /Werksnavigation gerade fuehrte/);
  r = arrows({ hmi: { arrows_sent: 12, publish_ok: 0 } });
  assert.equal(r.state('f9'), d.FAIL); assert.match(r.step('f9').hint.de, /nichts wurde veroeffentlicht/);
  r = arrows({ hmi: { arrows_sent: 0, publish_ok: 0 } });   // the relay shows a route (route_active = 1): the HMI must have been given something
  assert.equal(r.state('f9'), d.FAIL); assert.match(r.step('f9').hint.de, /nie einen Pfeil zum Zeichnen bekommen/);
  // the relay never showed anything: nothing to draw, not a failure
  r = arrows({ hmi: { arrows_sent: 0, publish_ok: 0 }, rgi: { rx_5201: 0, rx_5202: 0, rx_5204: 0, route_messages_applied: 0, route_active: 0, state_seq: 0, max_gap_5201_ms: 0 } });
  assert.equal(r.state('f9'), d.UNKNOWN);
  // unmapped maneuvers are named, the step stays PASS
  r = arrows({ hmi: { maneuver_unmapped: 3 } });
  assert.equal(r.state('f9'), d.PASS); assert.match(r.text('f9'), /ohne Abbildung 3/); assert.match(r.text('f9'), /maneuver_unmapped/);
});

test('arrows f10: the withdrawals are listed with their reasons; missing counters are UNKNOWN', () => {
  const r = arrows({ hmi: { clears_state0: 2, clears_silence: 1, clears_switch: 3, clears_instructions: 4, clears_disconnect: 5, clears_other: 6 } });
  assert.equal(r.state('f10'), d.PASS);
  assert.match(r.text('f10'), /insgesamt 21: Zustand 0 \(Route zu Ende\) 2, Stille \/ Haltezeit abgelaufen 1, Schalter 3, Modus CarPlay 4, CarPlay getrennt 5, Zustand 3\/4\/6 6/);
  assert.match(r.text('f10', 'en'), /21 in all: state 0 \(route over\) 2, silence \/ hold time ran out 1, switch 3, mode CarPlay 4, CarPlay disconnected 5, state 3\/4\/6 6/);
  assert.match(r.text('f10'), /deckt auch das Ende der Haltezeiten/);
  assert.equal(r.a.arrowsFacts.withdrawals.disconnect, 5);
  assert.equal(arrows({ hmi: null }).state('f10'), d.UNKNOWN);
});

test('arrows f10: a clears_silence can belong to the arrow switch - the hint appears only when the switch was in play', () => {
  // switch turned off: the relay (1 s) reports active=0 before the HMI (2 s), which counts it as silence (clears_silence 1, clears_switch 0)
  const r = arrows({ hmi: { clears_silence: 1, clears_switch: 0, switch_off_active: 1 }, rgi: { switch_off_active: 1, switch_changes: 1 }, rgisend: { switch_off_active: 1, switch_changes: 1 } });
  assert.equal(r.state('f10'), d.PASS);
  assert.match(r.text('f10'), /Der Pfeilschalter war im Lauf im Spiel \(Relais: AUS 1, Wechsel 1; Sender: Wechsel 1; HMI: AUS 1\)/);
  assert.match(r.text('f10'), /Ein Teil von clears_silence \(1\) kann also vom Schalter stammen und fehlt dann bei clears_switch \(0\)/);
  assert.match(r.text('f10'), /zuerst why=clear:silence/);
  assert.match(r.text('f10', 'en'), /The arrow switch was in play during the run \(relay: OFF 1, changes 1; sender: changes 1; HMI: OFF 1\)/);
  assert.match(r.text('f10', 'en'), /part of clears_silence \(1\) can belong to the switch and is then missing from clears_switch \(0\)/);
  assert.equal(r.a.arrowsFacts.withdrawals.silence_may_be_switch, true);
  assert.equal(r.a.arrowsFacts.relay.switch_changes, 1); assert.equal(r.a.arrowsFacts.sender.switch_changes, 1); assert.equal(r.a.arrowsFacts.hmi.switch_off_active, 1);
  // the card copy of the switch file alone is enough
  assert.match(arrows({ hmi: { clears_silence: 2 }, featArrows: '0' }).text('f10'), /Datei der Karte beginnt mit 0/);
  // no hint without silence, and none without the switch
  assert.doesNotMatch(arrows({ hmi: { clears_silence: 0 }, rgi: { switch_changes: 3 } }).text('f10'), /Pfeilschalter war im Lauf im Spiel/);
  const quiet = arrows({ hmi: { clears_silence: 4 } });
  assert.doesNotMatch(quiet.text('f10'), /Pfeilschalter war im Lauf im Spiel/); assert.equal(quiet.a.arrowsFacts.withdrawals.silence_may_be_switch, false);
  assert.equal(quiet.state('f10'), d.PASS);
});

test('arrows: marker_write_failed, trace_clears, hmi_trace_resets, hmi_trace_errors and the switch counters of the relay are shown and explained', () => {
  const r = arrows({ rgi: { marker_write_failed: 2, trace_clears: 3, switch_off_active: 1, switch_changes: 4 }, hmi: { hmi_trace_lines: 123, hmi_trace_resets: 5, hmi_trace_errors: 6 } });
  // f5 (the relay): shown in German and English, explained, and never turned red by them
  assert.equal(r.state('f5'), d.PASS);
  assert.match(r.text('f5'), /Schalter AUS 1, Wechsel 4; Marken nicht geschrieben \(marker_write_failed\) 2x; Spur des Relais bei 16 KiB geleert \(trace_clears\) 3x/);
  assert.match(r.text('f5', 'en'), /switch OFF 1, changes 4; markers not written \(marker_write_failed\) 2x; relay trace emptied at 16 KiB \(trace_clears\) 3x/);
  assert.match(r.text('f5'), /Mindestens eine Marke \(gesehen, Ortsmeldung, Sitzung\) liess sich nicht schreiben/);
  assert.match(r.text('f5', 'en'), /At least one marker \(seen, location, session\) could not be written/);
  assert.match(r.text('f5'), /Die Spur des Relais wurde geleert \(trace_clears\)/);
  assert.match(r.text('f5', 'en'), /The relay trace was emptied \(trace_clears\)/);
  // f11 (the traces): the counters of the HMI
  assert.equal(r.state('f11'), d.UNKNOWN);
  assert.match(r.text('f11'), /Zaehler des HMI: Zeilen geschrieben 123, Spur geleert \(hmi_trace_resets\) 5x, Schreibfehler \(hmi_trace_errors\) 6x/);
  assert.match(r.text('f11'), /ACHTUNG: Schreibfehler der Spur, sie ist unvollstaendig/);
  assert.match(r.text('f11'), /Die Spur wurde geleert: der Anfang einer langen Fahrt fehlt in der Kopie/);
  assert.match(r.text('f11', 'en'), /counters of the HMI: lines written 123, trace emptied \(hmi_trace_resets\) 5x, failed writes \(hmi_trace_errors\) 6x/);
  assert.match(r.text('f11', 'en'), /WARNING: failed writes of the trace, it is incomplete/);
  assert.equal(r.a.arrowsFacts.relay.marker_write_failed, 2); assert.equal(r.a.arrowsFacts.relay.trace_clears, 3); assert.equal(r.a.arrowsFacts.relay.switch_off_active, 1);
  assert.equal(r.a.arrowsFacts.hmi.hmi_trace_lines, 123); assert.equal(r.a.arrowsFacts.hmi.hmi_trace_resets, 5); assert.equal(r.a.arrowsFacts.hmi.hmi_trace_errors, 6);
  // all zero: shown, but no explanation and no warning
  const clean = arrows();
  assert.match(clean.text('f5'), /marker_write_failed\) 0x; Spur des Relais bei 16 KiB geleert \(trace_clears\) 0x/);
  assert.doesNotMatch(clean.text('f5'), /liess sich nicht schreiben|wurde geleert/);
  assert.match(clean.text('f11'), /Zeilen geschrieben 40, Spur geleert \(hmi_trace_resets\) 0x, Schreibfehler \(hmi_trace_errors\) 0x/);
  assert.doesNotMatch(clean.text('f11'), /ACHTUNG: Schreibfehler|Spur wurde geleert/);
  // a run of an older stand without the counters: shown as "-", never as 0, and no hint
  const rgiOld = { ...RGI_NEW }; for (const k of ['switch_off_active', 'switch_changes', 'marker_write_failed', 'trace_clears']) delete rgiOld[k];
  const hmiOld = { ...HMI_NEW }; for (const k of ['hmi_trace_lines', 'hmi_trace_resets', 'hmi_trace_errors']) delete hmiOld[k];
  const old = (() => {
    const root = tmp();
    const dir = makeRun(root, 'sd_lauf1_ARROW002', { rgi: rgiOld, hmi: hmiOld, events: EVENTS_OK, cycle: 100, date: DATE_OK });
    write(dir, 'hook_mst2-eu-stage-rgisend.txt', stage('rgisend', SND_OK));
    write(dir, 'hook_mst2-eu-hmi.trace', HMI_TRACE_OK); write(dir, 'hook_mst2-eu-rgi.trace', RGI_TRACE_OK);
    return d.analyse(d.findRuns([root])[0], false, {});
  })();
  const oldText = (id) => old.arrows.find((x) => x.id === id).evidence.de;
  assert.match(oldText('f5'), /Schalter AUS -, Wechsel -; Marken nicht geschrieben \(marker_write_failed\) -x; Spur des Relais bei 16 KiB geleert \(trace_clears\) -x/);
  assert.doesNotMatch(oldText('f11'), /Zaehler des HMI/);
  assert.equal(old.arrows.find((x) => x.id === 'f5').state, d.PASS);
  assert.equal(old.arrowsFacts.relay.marker_write_failed, null); assert.equal(old.arrowsFacts.hmi.hmi_trace_errors, null);
  // without any 0x5201 the relay says nothing to hold, but a failing marker is still named
  const quiet = arrows({ rgi: { rx_5201: 0, rx_5202: 0, rx_5204: 0, route_messages_applied: 0, marker_write_failed: 7 } });
  assert.equal(quiet.state('f5'), d.UNKNOWN);
  assert.match(quiet.text('f5'), /keine 0x5201 empfangen: es gibt nichts zu halten; Schalter AUS 0, Wechsel 0; Marken nicht geschrieben \(marker_write_failed\) 7x/);
  assert.match(quiet.text('f5'), /liess sich nicht schreiben/);
  // the FAIL of f5 keeps its own hint and gets the notes next to it
  const gap = arrows({ rgi: { max_gap_5201_ms: 60000, marker_write_failed: 1 } });
  assert.equal(gap.state('f5'), d.FAIL); assert.match(gap.step('f5').hint.de, /laenger als die Haltezeit von 45000 ms/); assert.match(gap.step('f5').hint.de, /liess sich nicht schreiben/);
});

test('arrows f11: always UNKNOWN (a person looks); --foto-zeit prints the trace lines around the photo time', () => {
  let r = arrows();
  assert.equal(r.state('f11'), d.UNKNOWN); assert.match(r.text('f11'), /Das sieht nur ein Mensch/); assert.match(r.text('f11'), /Spur des HMI: 4 Zeilen/); assert.match(r.text('f11'), /--foto-zeit HHMM/);
  r = arrows({ options: { fotoZeit: '1015' } });
  assert.equal(r.state('f11'), d.UNKNOWN);
  const t = r.text('f11');
  for (const c of ['c=101500', 'c=101510', 'c=101520']) assert.ok(t.includes(`[${c} `), c);
  assert.ok(!t.includes('c=101805'));          // 155 s away from the middle of the minute: outside of the window
  assert.ok(t.indexOf('[c=101500') < t.indexOf('[c=101520'));   // file order
  assert.equal(r.a.arrowsFacts.photo.lines.length, 3);
  // the same with the other notation, and no line in the window
  assert.equal(arrows({ options: { fotoZeit: '10:15' } }).a.arrowsFacts.photo.lines.length, 3);
  r = arrows({ options: { fotoZeit: '1100' } });
  assert.match(r.text('f11'), /keine Zeile der Spur innerhalb von 90 s \(die Spur reicht von c=101500 bis c=101805\)/);
  // a photo time that cannot be read is said so
  assert.match(arrows({ options: { fotoZeit: 'abc' } }).text('f11'), /--foto-zeit nicht lesbar/);
  // no trace at all
  r = arrows({ hmiTrace: null, options: { fotoZeit: '1015' } });
  assert.equal(r.state('f11'), d.UNKNOWN); assert.match(r.text('f11'), /keine Spur des HMI/); assert.match(r.text('f11'), /ohne Spur nicht zuzuordnen/);
  // the radio clock is obviously wrong: the lines are shown, but with the warning to match by order and distance
  r = arrows({ date: 'Sun Feb 01 07:05:52 UTC 2015', options: { fotoZeit: '1015' } });
  assert.match(r.text('f11'), /ACHTUNG: die Uhr des Radios geht offensichtlich falsch \(Jahr 2015\)/); assert.match(r.text('f11'), /nach Reihenfolge und Entfernung/);
  // at most 12 lines
  const many = ['S z=0'].concat(Array.from({ length: 40 }, (_, i) => `c=1015${String(i).padStart(2, '0')} main=13 dir=64 dist=${400 - i} bar=-1 rtt=-1 dest=-1 ln=0 why=publish`)).join('\n') + '\n';
  assert.equal(arrows({ hmiTrace: many, options: { fotoZeit: '1015' } }).a.arrowsFacts.photo.lines.length, 12);
  // a window across midnight
  const night = 'S z=0\nc=235930 main=13 dir=64 dist=50 bar=20 rtt=60 dest=60 ln=0 why=publish\nc=000020 main=13 dir=64 dist=20 bar=5 rtt=30 dest=30 ln=0 why=publish\n';
  assert.equal(arrows({ hmiTrace: night, options: { fotoZeit: '0000' } }).a.arrowsFacts.photo.lines.length, 2);
});

test('arrows f12: the arrival time of the photo against radio clock + remaining time - PASS within a minute, FAIL beyond it, UNKNOWN when the clock is wrong', () => {
  // the last line with a remaining time: 10:15:20 + 1480 s = 10:40:00
  let r = arrows();
  assert.equal(r.state('f12'), d.UNKNOWN); assert.match(r.text('f12'), /Uhr des Radios 10:15:20 \+ Restzeit 1480 s = Ankunft 10:40/); assert.match(r.text('f12'), /--foto-eta HHMM/);
  assert.equal(r.a.arrowsFacts.eta.arrival_minute, 10 * 60 + 40);
  assert.equal(arrows({ options: { fotoEta: '1040' } }).state('f12'), d.PASS);
  assert.equal(arrows({ options: { fotoEta: '10:41' } }).state('f12'), d.PASS);    // a minute of tolerance
  assert.equal(arrows({ options: { fotoEta: '1039' } }).state('f12'), d.PASS);
  r = arrows({ options: { fotoEta: '1042' } });
  assert.equal(r.state('f12'), d.FAIL); assert.match(r.text('f12'), /Unterschied 2 min \(erlaubt 1\)/); assert.match(r.step('f12').hint.de, /entweder ist die veroeffentlichte Restzeit falsch/);
  assert.equal(r.a.firstFailArrows.id, 'f12');
  // a difference of whole hours: probably the time zone of the JVM - UNKNOWN, with the guess named as a guess
  r = arrows({ options: { fotoEta: '1140' } });
  assert.equal(r.state('f12'), d.UNKNOWN); assert.match(r.text('f12'), /ganze Stunden.*\[Vermutung\]/);
  assert.equal(arrows({ options: { fotoEta: '2240' } }).state('f12'), d.UNKNOWN);
  // the radio clock of a radio without a time source (2015): no comparison, even if the numbers happen to agree
  r = arrows({ date: 'Sun Feb 01 07:05:52 UTC 2015', options: { fotoEta: '1040' } });
  assert.equal(r.state('f12'), d.UNKNOWN); assert.match(r.text('f12'), /offensichtlich falsch \(Jahr 2015\): kein Vergleich moeglich/);
  // no date file: the clock is not checked - agreement is PASS (and says so), a mismatch stays UNKNOWN
  const noDate = (fotoEta) => { const x = arrows({ options: { fotoEta } }); fs.unlinkSync(path.join(x.dir, 'herzschlag.txt')); return d.analyse(d.findRuns([x.root])[0], false, { fotoEta }).arrows.find((s) => s.id === 'f12'); };
  assert.equal(noDate('1040').state, d.PASS); assert.match(noDate('1040').evidence.de, /Uhr des Radios nicht geprueft/);
  assert.equal(noDate('1052').state, d.UNKNOWN);
  // the line is chosen by the photo time
  const two = ['S z=0', 'c=090000 main=13 dir=64 dist=500 bar=-1 rtt=3600 dest=9000 ln=0 why=publish', 'c=101500 main=13 dir=64 dist=480 bar=-1 rtt=1500 dest=14000 ln=0 why=publish', ''].join('\n');
  r = arrows({ hmiTrace: two, options: { fotoZeit: '0900', fotoEta: '1000' } });
  assert.equal(r.state('f12'), d.PASS); assert.match(r.text('f12'), /Uhr des Radios 09:00:00 \+ Restzeit 3600 s = Ankunft 10:00/);
  r = arrows({ hmiTrace: two, options: { fotoZeit: '1230', fotoEta: '1000' } });
  assert.equal(r.state('f12'), d.UNKNOWN); assert.match(r.text('f12'), /keine Zeile mit bekannter Restzeit innerhalb von 120 s um das Foto \(12:30\)/);
  // across midnight: 23:55:00 + 900 s = 00:10
  const night = 'S z=0\nc=235500 main=13 dir=64 dist=100 bar=50 rtt=900 dest=900 ln=0 why=publish\n';
  assert.equal(arrows({ hmiTrace: night, options: { fotoEta: '0011' } }).state('f12'), d.PASS);
  assert.equal(arrows({ hmiTrace: night, options: { fotoEta: '0025' } }).state('f12'), d.FAIL);
  // an unreadable photo arrival time, no line with a remaining time, no trace
  assert.match(arrows({ options: { fotoEta: 'xx' } }).text('f12'), /--foto-eta nicht lesbar/);
  const unknownRtt = 'S z=0\nc=101500 main=13 dir=64 dist=480 bar=-1 rtt=-1 dest=-1 ln=0 why=publish\n';
  r = arrows({ hmiTrace: unknownRtt, options: { fotoEta: '1040' } });
  assert.equal(r.state('f12'), d.UNKNOWN); assert.match(r.text('f12'), /keine Zeile mit bekannter Restzeit/);
  assert.equal(arrows({ hmiTrace: null, options: { fotoEta: '1040' } }).state('f12'), d.UNKNOWN);
  assert.match(arrows({ options: { fotoEta: '1040' } }).text('f12', 'en'), /Unterschied|difference 0 min \(allowed 1\)/);
  // the time zone line of the trace is shown as what it is
  assert.match(arrows({ options: { fotoEta: '1040' } }).text('f12'), /Uhr der JVM liegt 0 min gegen UTC.*UNBELEGT/);
  assert.match(arrows({ hmiTrace: HMI_TRACE_OK.replace('S z=0\n', ''), options: { fotoEta: '1040' } }).text('f12'), /Zeitzone der JVM des Radios: UNBELEGT/);
});

test('arrows: nothing of a trace except numbers is ever printed, also when the file holds foreign text', () => {
  const dirty = `${HMI_TRACE_OK}Teststrasse 12 Zielort\nc=101900 main=2 dir=0 dist=-1 bar=-1 rtt=-1 dest=-1 ln=0 why=publish Zielort\n`;
  const dirtyRgi = `${RGI_TRACE_OK}t=7 m=E street=Teststrasse\n`;
  const r = arrows({ hmiTrace: dirty, rgiTrace: dirtyRgi, options: { fotoZeit: '1015', fotoEta: '1040' } });
  const all = JSON.stringify([r.a.arrows, r.a.arrowsFacts]);
  assert.ok(!/Teststrasse|Zielort/.test(all));
  assert.match(r.text('f11'), /2 nicht lesbar/);
  const out = execFileSync(process.execPath, [TOOL, r.root, '--foto-zeit', '1015', '--foto-eta', '1040', '--lang', 'both']).toString();
  assert.ok(!/Teststrasse|Zielort/.test(out));
});

test('arrows: the report (German and English), the JSON and the options of the command line', () => {
  const r = arrows({ rgi: { max_gap_5201_ms: 60000 }, options: {} });
  const out = execFileSync(process.execPath, [TOOL, r.root, '--lang', 'both', '--foto-zeit', '1015', '--foto-eta', '1040']).toString();
  assert.match(out, /--- Pfeile \(native Pfeile im Kombi: Startanfrage, Antwort des iPhones, Relais, HMI, Veroeffentlichung; das Kombi selbst sieht nur ein Mensch\)/);
  assert.match(out, /--- Arrows \(native arrows in the cluster: start request, answer of the iPhone, relay, HMI, publishing; only a person sees the cluster itself\)/);
  assert.match(out, /\[ OK \]\s+1\. Das Radio bietet dem Telefon die Zielfuehrung an/);
  assert.match(out, /\[FAIL\]\s+5\. Das Relais haelt den Pfeil/);
  assert.match(out, /\[ \?  \]\s+11\. Das Kombi zeigt Pfeil, Entfernung und Strassenzeile/);
  assert.match(out, /\[ OK \]\s+12\. Ankunftszeit im Kombi passt zur Restzeit der Spur/);
  assert.match(out, /ERSTER FEHLSCHRITT: 5\. Das Relais haelt den Pfeil/);
  assert.match(out, /FIRST FAILING STEP: 5\. The relay holds the arrow/);
  assert.match(out, /Zeilen der Spur um 10:15: \[c=101500 /);
  const json = JSON.parse(execFileSync(process.execPath, [TOOL, r.root, '--json', '--foto-zeit', '1015', '--foto-eta', '1040']).toString());
  assert.equal(json[0].steps.filter((s) => /^f\d+$/.test(s.id)).length, 12);
  assert.equal(json[0].firstFailArrows, 'f5');
  assert.equal(json[0].arrows.relay.max_gap_5201_ms, 60000);
  assert.deepEqual(json[0].arrows.relay.state_seq.states, [0, 3, 1]);
  assert.equal(json[0].arrows.sender.total, 3);
  assert.equal(json[0].arrows.eta.difference_minutes, 0);
  assert.equal(json[0].arrows.photo.lines.length, 3);
  assert.deepEqual(json[0].arrows.clock, { year: 2031, wrong: false, zone_minutes: 0 });
  assert.equal(json[0].arrows.traces.rgi.events['5'], 1);
  // the options in the help text, and a wrong value ends with a message and exit code 2
  const help = execFileSync(process.execPath, [TOOL, '--help']).toString();
  assert.match(help, /--foto-zeit HHMM/); assert.match(help, /--foto-eta HHMM/);
  const bad = spawnSync(process.execPath, [TOOL, r.root, '--foto-zeit', '25'], { encoding: 'utf8' });
  assert.equal(bad.status, 2); assert.match(bad.stderr, /--foto-zeit: HHMM erwartet/);
  const bad2 = spawnSync(process.execPath, [TOOL, r.root, '--foto-eta', '1260'], { encoding: 'utf8' });
  assert.equal(bad2.status, 2);
});

test('arrows: the counter and trace names the tool reads exist in the sources that write them (a renamed counter would turn into a silent UNKNOWN)', () => {
  const root = path.join(__dirname, '..');
  const read = (rel) => fs.readFileSync(path.join(root, rel), 'utf8');
  const relay = read('native/delphi-qnx/src/relay.c'), sender = read('native/delphi-qnx/src/rgi_start.c'), stageJava = read('hmi/src/mst2/eu/cluster/Stage.java');
  const names = stageJava.slice(stageJava.indexOf('NAMES={'), stageJava.indexOf('};', stageJava.indexOf('NAMES={')));
  const tool = fs.readFileSync(TOOL, 'utf8');
  const body = tool.slice(tool.indexOf('function evaluateArrows'), tool.indexOf('// ---------------------------------------------------------------- the protection'));
  const keys = (re) => [...new Set([...body.matchAll(re)].map((m) => m[1]))];
  const relayKeys = keys(/\brgi\('([a-z0-9_]+)'\)/g).concat(keys(/has\('rgi', '([a-z0-9_]+)'\)/g));
  const senderKeys = keys(/\bsnd\('([a-z0-9_]+)'\)/g).concat(keys(/has\('rgisend', '([a-z0-9_]+)'\)/g));
  const hmiKeys = keys(/\bhmi\('([a-z0-9_]+)'\)/g).concat(keys(/has\('hmi', '([a-z0-9_]+)'\)/g));
  assert.ok(new Set(relayKeys).size >= 20 && new Set(senderKeys).size >= 8 && new Set(hmiKeys).size >= 25, `${new Set(relayKeys).size} ${new Set(senderKeys).size} ${new Set(hmiKeys).size}`);   // the extraction itself still finds the names
  for (const k of new Set(relayKeys)) assert.ok(relay.includes(`"${k}"`), `relay.c lacks the counter ${k}`);
  for (const k of new Set(senderKeys)) assert.ok(sender.includes(`"${k}"`), `rgi_start.c lacks the counter ${k}`);
  for (const k of new Set(hmiKeys)) assert.ok(names.includes(`"${k}"`), `Stage.java lacks the counter ${k}`);
  // the two traces: the fields the tool reads are the fields the writers print
  const hmiTraceJava = read('hmi/src/mst2/eu/cluster/HmiTrace.java'), traceHeader = read('native/rgi/include/dcc_trace.h');
  for (const f of ['c=', ' main=', ' dir=', ' dist=', ' bar=', ' rtt=', ' dest=', ' ln=', ' why=']) assert.ok(hmiTraceJava.includes(`"${f}"`) || hmiTraceJava.includes(`"c="+clock`) || hmiTraceJava.includes(`+"${f}"`), `HmiTrace.java lacks ${f}`);
  assert.ok(hmiTraceJava.includes('"S z="') && hmiTraceJava.includes('"R\\n"'));
  for (const f of ['t=', ' m=', ' s=', ' i=', ' ty=', ' an=', ' d=', ' st=', ' r=', ' D=', ' ln=', ' tl=', ' a=', ' e=', ' v=', 'R t=', ' k=', ' n=', ' c=']) assert.ok(traceHeader.includes(`"${f}"`), `dcc_trace.h lacks ${f}`);
  // the limit of the hold time is the constant of the relay
  assert.match(read('native/rgi/include/dcc_hold.h'), /#define DCC_HIDE_MS 45000u/);
  // the state names of the tool match the RouteGuidanceState words of the model
  assert.match(read('native/rgi/include/dcc_route.h'), /0 no route, 1 route set, 2 arrived, 3 loading, 4 locating, 5 rerouting, 6 proceed to route/);
});

// ---- beta.44: logs saved from the menu, and the measurement over time ----

test('a folder saved from the menu is read: the files carry the names of the radio, not those of the card logger', () => {
  const root = tmp();
  const dir = path.join(root, 'logs-from-menu', 'run-1');
  write(root, 'mst2-eu-debug', '');                                   // the marker in the top folder of the card is not a run
  write(dir, 'mst2-eu-stage-gate.txt', stage('gate', GATE_OK));
  write(dir, 'mst2-eu-stage-hmi.txt', stage('hmi', HMI_OK));
  write(dir, 'mst2-eu-stage-events.log', EVENTS_OK);
  write(dir, 'mst2-eu-boot.dat', 'J1 O 00 - 5483\n');
  write(dir, 'mst2-eu-boot-state', '1');
  const runs = d.findRuns([root]);
  assert.equal(runs.length, 1, 'the run below the card folder is found, the top folder with the marker is not taken for one');
  const run = runs[0];
  assert.equal(run.name, 'run-1');
  assert.equal(run.fromMenu, true);
  assert.ok(run.stage.gate && run.stage.hmi, 'counter files without "hook_" in front are read');
  assert.equal(run.stage.gate.values.access_units, 580);
  assert.ok(run.events.length >= 5, 'the event log is read');
  assert.ok(run.journal, 'the journal of the boot protection is read under its own name');
  assert.equal(run.bootState, '1');
  const text = execFileSync(process.execPath, [TOOL, root, '--lang', 'en'], { encoding: 'utf8' });
  assert.match(text, /=== Run run-1 ===/);
  assert.doesNotMatch(text, /cannot be evaluated \(no counters/);
  // the names of the card logger still win when both are there
  write(dir, 'hook_mst2-eu-stage-gate.txt', stage('gate', { ...GATE_OK, access_units: 7 }));
  assert.equal(d.findRuns([root])[0].fromMenu, false);
});

const MEASURE_OK = [
  't=121000 cpu ms=120000 nav=36000 dec=24000 idle=120000',
  't=161000 pictures ms=120000 in=1800 dec=1790 put=2400 out=2400 gaps=1200 gap_sum=119000 gap_max=310 gaps200=4 work_sum=44750 lost=0',
  't=201000 delay ms=120000 n=1200 sum=96000 max=240',
  't=241000 cpu ms=120000 nav=48000 dec=- idle=60000',
  'garbage that is not a line',
  't=281000 pictures ms=120000 in=12 dec=12 put=2400 out=2400 gaps=0 gap_sum=0 gap_max=0 gaps200=0 work_sum=300 lost=0',
  't=321000 delay ms=120000 n=0 sum=0 max=0',
  't=1 cpu ms=0 nav=1 dec=1 idle=1',
].join('\n') + '\n';

test('measurement over time: lines are parsed, "-" is not a number, other text is ignored', () => {
  const lines = d.parseMeasure(MEASURE_OK);
  assert.equal(lines.length, 7);
  assert.deepEqual(lines[0], { t: 121000, kind: 'cpu', ms: 120000, v: { nav: 36000, dec: 24000, idle: 120000 } });
  assert.equal(lines[3].v.dec, null);
  assert.deepEqual(d.parseMeasure(null), []);
});

test('measurement over time: load, pictures per second and delay are derived from each two minutes', () => {
  const m = d.evaluateMeasure({ measure: d.parseMeasure(MEASURE_OK) });
  assert.deepEqual(m.steps.map((s) => s.state), ['PASS', 'PASS', 'PASS']);
  // 120 s: both cores idle for 120 s of 240 s = 50 % load; the NavigationServer 36 s = 30 % of one core; the decoder program 24 s = 20 %
  assert.deepEqual(m.rows.cpu[0], { min: 2, radio: 50, nav: 30, dec: 20 });
  assert.deepEqual(m.rows.cpu[1], { min: 4, radio: 75, nav: 40, dec: null });
  assert.equal(m.rows.cpu.length, 2, 'a line that covers no time is left out');
  assert.equal(m.facts.cpu_radio_max, 75);
  assert.equal(m.facts.cpu_dec_avg, 20);
  // 1800 units in 120 s = 15/s from the phone, 1200 new pictures = 10/s at the encoder, 44750 ms for 1790 pictures = 25 ms each
  assert.deepEqual(m.rows.pictures[0], { min: 2.7, in: 15, dec: 14.9, fresh: 10, out: 20, work: 25, gap_max: 310, gaps200: 4, lost: 0 });
  assert.equal(m.facts.pictures_moving_lines, 1, 'two minutes with a standing map (0.1 pictures/s) are not counted as a low rate');
  assert.equal(m.facts.fresh_min, 10);
  assert.equal(m.facts.gap_max, 310);
  // 96000 ms over 1200 pictures = 80 ms; two minutes without a picture carry no average
  assert.deepEqual(m.rows.delay[0], { min: 3.4, n: 1200, avg: 80, max: 240 });
  assert.deepEqual(m.rows.delay[1], { min: 5.4, n: 0, avg: null, max: null });
  assert.equal(m.facts.delay_avg, 80);
  assert.equal(m.facts.delay_max, 240);
});

test('measurement over time: without the file the three steps are UNKNOWN and the report has no such section; with it the tables are printed and a cut is named', () => {
  const none = d.evaluateMeasure({ measure: [] });
  assert.deepEqual(none.steps.map((s) => s.state), ['UNKNOWN', 'UNKNOWN', 'UNKNOWN']);
  const root = tmp();
  makeRun(root, 'sd_lauf1_AAAA');
  let text = execFileSync(process.execPath, [TOOL, root, '--lang', 'en'], { encoding: 'utf8' });
  assert.doesNotMatch(text, /Measurement over time/);
  const many = Array.from({ length: 40 }, (_, i) => `t=${121000 + i * 120000} cpu ms=120000 nav=36000 dec=24000 idle=120000`).join('\n') + '\n';
  write(path.join(root, 'sd_lauf1_AAAA'), 'hook_mst2-eu-measure.log', MEASURE_OK + many);
  text = execFileSync(process.execPath, [TOOL, root, '--lang', 'en'], { encoding: 'utf8' });
  assert.match(text, /--- Measurement over time/);
  assert.match(text, /whole radio .* % \(both cores together = 100\)/);
  assert.match(text, /\(the last 30 of 42 lines\)/);
  assert.match(text, /on average 15 pictures\/s from the iPhone, 10 new pictures\/s at the encoder/);
  assert.match(text, /1200 pictures: on average 80 ms, largest 240 ms/);
  const json = JSON.parse(execFileSync(process.execPath, [TOOL, root, '--json'], { encoding: 'utf8' }));
  assert.equal(json[0].measure.delay_avg, 80);
  assert.equal(json[0].measure.cpu_lines, 42);
});

// ---- crashes in the radio's system log ("run fault" lines): step p3 of the protection block

const FAULT_NAV = 'Feb 01 07:00:09    5    10     0 some harmless line\nFeb 01 07:00:10    5    21     0 run fault pid 1234 tid 1 signal 11 code 2 ip 0x8 extbin/apps/bin/NavigationServer\n';
const FAULT_OTHER = 'Feb 01 07:00:12    5    21     0 run fault pid 4321 tid 3 signal 11 code 1 ip 0x10 extbin/apps/bin/SpeechManager\n';
const ALL_FINE = /All provable steps are fine|Alle belegbaren Schritte sind in Ordnung/;

test('system log: a crash of the NavigationServer is a FAIL in both languages, and nothing is called "all fine"', () => {
  const p = protection({ apJournal: AP_OK }, { 'dziennik-systemu.txt': FAULT_NAV });
  const p3 = p.a.protection.find((s) => s.id === 'p3');
  assert.equal(p3.state, d.FAIL);
  assert.equal(p.a.firstFailProtection.id, 'p3');
  assert.match(p.en(p3), /system log shows a crash: NavigationServer \(signal 11, 1 time, first Feb 01 07:00:10\)\. Our video part lives in that program: without it there is no map picture in the cluster\./);
  assert.match(p.de(p3), /Systemprotokoll des Radios zeigt einen Absturz: NavigationServer \(Signal 11, 1-mal, zuerst Feb 01 07:00:10\)\. Unser Videoteil lebt in diesem Programm: ohne es gibt es kein Kartenbild im Kombi\./);
  assert.doesNotMatch(p.en(p3) + p.de(p3), /1234/, 'the pid is not printed');
  assert.deepEqual(p.a.protectionFacts.crashes, [{ program: 'NavigationServer', signals: [11], count: 1, first: 'Feb 01 07:00:10', ours: true }]);
  const without = execFileSync(process.execPath, [TOOL, protection({ apJournal: AP_OK }).root], { encoding: 'utf8' });
  assert.match(without, /All provable steps are fine/, 'the same run without the crash does say it (so the check below proves something)');
  assert.match(without, /Alle belegbaren Schritte sind in Ordnung/);
  const text = execFileSync(process.execPath, [TOOL, p.root], { encoding: 'utf8' });
  assert.match(text, /\[FAIL\]  3\. CRASH in the system log: NavigationServer/);
  assert.match(text, /\[FAIL\]  3\. ABSTURZ im Systemprotokoll: NavigationServer/);
  assert.match(text, /but the system log shows a crash/); assert.match(text, /aber das Systemprotokoll zeigt einen Absturz/);
  assert.doesNotMatch(text, ALL_FINE);
  // also when the breaker tripped at the same time (then p1 is the first failing step of the block)
  const both = protection({ journal: J_TRIP, apJournal: AP_OK }, { 'dziennik-systemu.txt': FAULT_NAV });
  assert.equal(both.a.firstFailProtection.id, 'p1');
  assert.doesNotMatch(execFileSync(process.execPath, [TOOL, both.root], { encoding: 'utf8' }), ALL_FINE);
  // three crashes with another signal are counted, the first time stamp is kept; each of the four programs is one of ours
  const three = [50, 63, 76].map((sec, i) => `Feb 01 07:${String(Math.floor(sec / 60)).padStart(2, '0')}:${String(sec % 60).padStart(2, '0')}    5    21     0 run fault pid ${700 + i} tid 64 signal 6 code 0 ip 0x103856c extbin/apps/bin/NavigationServer\n`).join('');
  const q = protection({ apJournal: AP_OK }, { 'dziennik-systemu.txt': three });
  assert.match(q.en(q.a.protection[2]), /NavigationServer \(signal 6, 3 times, first Feb 01 07:00:50\)/);
  for (const program of ['MediaHandler', 'CarPlay', 'mm-ipod']) {
    const r = protection({ apJournal: AP_OK }, { 'dziennik-systemu.txt': FAULT_OTHER.replace('SpeechManager', program) });
    assert.equal(r.a.protection[2].state, d.FAIL, program);
  }
});

test('system log: a crash of another program is a note, not a FAIL', () => {
  const p = protection({ apJournal: AP_OK }, { 'dziennik-systemu.txt': FAULT_OTHER });
  const p3 = p.a.protection.find((s) => s.id === 'p3');
  assert.equal(p3.state, d.PASS);
  assert.equal(p.a.firstFailProtection, null);
  assert.match(p3.evidence.en, /crashes of other programs \(none of our parts lives there\): SpeechManager \(signal 11, 1 time, first Feb 01 07:00:12\)/);
  assert.match(p3.evidence.de, /Abstuerze anderer Programme \(keiner unserer Teile lebt dort\): SpeechManager \(Signal 11, 1-mal, zuerst Feb 01 07:00:12\)/);
  const text = execFileSync(process.execPath, [TOOL, p.root], { encoding: 'utf8' });
  assert.doesNotMatch(text, /\[FAIL\]  3\./); assert.match(text, /SpeechManager/); assert.match(text, ALL_FINE);
  // a system log without any such line: PASS and says so; a strange program name cannot take a place among ours
  const clean = protection({ apJournal: AP_OK }, { 'dziennik-systemu.txt': 'Feb 01 07:00:09    5    10     0 some harmless line\n' });
  assert.equal(clean.a.protection[2].state, d.PASS); assert.match(clean.a.protection[2].evidence.en, /no line "run fault"/); assert.deepEqual(clean.a.protectionFacts.crashes, []);
  const odd = protection({ apJournal: AP_OK }, { 'dziennik-systemu.txt': FAULT_OTHER.replace('SpeechManager', '__proto__') + FAULT_OTHER.replace('SpeechManager', 'x\u001b[31m') });
  assert.equal(odd.a.protection[2].state, d.PASS); assert.doesNotMatch(odd.a.protection[2].evidence.en, /\u001b/); assert.match(odd.a.protection[2].evidence.en, /__proto__ \(signal 11, 1 time.*x\?\?31m \(signal 11/);
});

test('system log: without the file nothing fails and no crash is claimed', () => {
  const p = protection({ apJournal: AP_OK });
  const p3 = p.a.protection.find((s) => s.id === 'p3');
  assert.equal(p3.state, d.UNKNOWN);
  assert.match(p3.evidence.en, /no system log in this folder/); assert.match(p3.evidence.de, /kein Systemprotokoll in diesem Ordner/);
  assert.equal(p.a.firstFailProtection, null); assert.equal(p.a.protectionFacts.crashes, null);
  const text = execFileSync(process.execPath, [TOOL, p.root], { encoding: 'utf8' });
  assert.doesNotMatch(text, /CRASH|ABSTURZ|shows a crash|zeigt einen Absturz/);
  assert.match(text, /\[ \?  \]  3\. System log of the radio/); assert.match(text, ALL_FINE);
});

test('system log: the name from the menu and the names of the card logger are both read, the same line counts once', () => {
  for (const name of ['dziennik-systemu.txt', 'sloginfo_aktuell.txt', 'sloginfo_ende.txt']) {
    const p = protection({ apJournal: AP_OK }, { [name]: FAULT_NAV });
    assert.equal(p.a.protection[2].state, d.FAIL, name);
  }
  const twice = protection({ apJournal: AP_OK }, { 'sloginfo_aktuell.txt': FAULT_NAV, 'sloginfo_ende.txt': FAULT_NAV + FAULT_OTHER });
  assert.deepEqual(twice.a.protectionFacts.crashes.map((f) => [f.program, f.count]), [['NavigationServer', 1], ['SpeechManager', 1]]);
  assert.match(twice.a.protection[2].evidence.en, /Also crashes of other programs .*SpeechManager/);
  // a folder saved from the menu (no hook_ names at all), found through its parent
  const root = tmp(), dir = path.join(root, 'logs-from-menu', 'run-1');
  write(dir, 'mst2-eu-boot.dat', 'J1 O 00 - 5483\n'); write(dir, 'mst2-eu-stage-hmi.txt', stage('hmi', HMI_OK)); write(dir, 'dziennik-systemu.txt', FAULT_NAV);
  const a = d.analyse(d.findRuns([root])[0], false);
  assert.equal(a.run.fromMenu, true); assert.equal(a.protection[2].state, d.FAIL);
  // another file name is not a system log
  assert.equal(protection({ apJournal: AP_OK }, { 'notes.txt': FAULT_NAV }).a.protection[2].state, d.UNKNOWN);
});
