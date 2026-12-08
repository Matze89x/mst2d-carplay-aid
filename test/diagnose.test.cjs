'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { execFileSync } = require('node:child_process');
const d = require('../tools/diagnose.cjs');

const TOOL = path.join(__dirname, '..', 'tools', 'diagnose.cjs');

function tmp() { return fs.mkdtempSync(path.join(os.tmpdir(), 'diag-')); }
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

function makeRun(root, name, { air = AIR_OK, gate = GATE_OK, rgi = RGI_OK, hmi = HMI_OK, events = EVENTS_OK, cycle = 100, journal = 'J1 O 00 - 5483\n', guard = 'guard gate: isoTX opened: worker running\n', apJournal = null, apLog = null, apLogOld = null } = {}) {
  const dir = path.join(root, name);
  write(dir, 'herzschlag.txt', `Zyklus=${cycle} von 800\nSun Feb 01 07:05:52 UTC 2015\n`);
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
  // the real chunk of the tester radio (capture of beta.15): PES header chunk first, then start code + SPS + PPS + the beginning of the key frame
  const raw = 'B t=50 what=RAW pid=0 n=19 hex=000001e07d0280c00a310a8b82db110a8b82d9\nB t=50 what=RAW pid=0 n=64 hex=000000012742801f8b9501907b200000000128de01ae2000000001258880010080d3ffff045140004073c7000638326e4e4e4e4e4e4e4e4e4e4e4ffd57\n';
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
