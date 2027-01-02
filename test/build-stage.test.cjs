'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const { stageConf, patchHmi } = require('../tools/build-stage.cjs');
const eu = require('../targets/MST2_EU_VW_P0879D.json');

const BASE = 'BOOTCLASSPATH="/ifs1/delphi.jxe:/ifs1/MIBHMI.jxe:/x/GEM.jar"';
const JAR = '/extbin/apps/mst2-eu-carplay-maps/mst2-eu-rgi-hmi.jar';

test('patchHmi keeps community patches that only extend the variable (NavIgnore style)', () => {
  const text = `a\n${BASE}\nBOOTCLASSPATH="$BOOTCLASSPATH -Xbootclasspath/p:$MIBJAR/NavActiveIgnore.jar"\nPARAMETERS="$PARAMETERS -Xbootclasspath:$BOOTCLASSPATH"\n`;
  const result = patchHmi(text);
  assert.match(result, new RegExp(`BOOTCLASSPATH="/ifs1/delphi\\.jxe:/ifs1/MIBHMI\\.jxe:/x/GEM\\.jar:${JAR.replace(/[.\/]/g, '\\$&')}"`));
  assert.match(result, /NavActiveIgnore\.jar"/);
  assert.equal(result.split('\n').length, text.split('\n').length);
  assert.throws(() => patchHmi(result), /already patched/);
});

test('patchHmi rejects unrelated BOOTCLASSPATH assignments', () => {
  assert.throws(() => patchHmi(`${BASE}\nBOOTCLASSPATH="other"\n`), /unrecognized/);
  assert.throws(() => patchHmi('nothing here\n'), /unrecognized/);
});

test('stageConf lists the expectations of the target and only safe characters', () => {
  const euConf = stageConf(eu);
  assert.match(euConf, /^TARGET_TRAIN='MST2_EU_VW_P0879D'$/m);
  assert.match(euConf, /^EXPECT_HMI_NAVIGNORE='12222 [0-9a-f]{64}'$/m);
  assert.match(euConf, /^HMI_VARIANTS='STOCK NAVIGNORE'$/m);
  assert.doesNotMatch(euConf, /[$`"\\;&|<>]/);
});

test('EU target is a complete description of MST2_EU_VW_P0879D', () => {
  assert.equal(eu.platform, 'MST2');
  assert.equal(eu.vendor, 'DELPHI');
  assert.equal(eu.region, 'EU');
  assert.equal(eu.release, 'MST2_EU_VW_P0879D');
  assert.equal(eu.requiredEntries.length, 14);
  for (const entry of eu.requiredEntries) assert.match(entry.sha256, /^[0-9a-f]{64}$/);
  assert.match(eu.extbinAppsSHA256, /^[0-9a-f]{64}$/);
  assert.match(eu.staticBindings.navigationServer.transportStreamPackagesReadyVirtualAddress, /^0x[0-9a-f]+$/);
});

test('installer checks the SD card first and backs up twice; uninstaller removes everything from the unit', () => {
  const fs = require('node:fs');
  const path = require('node:path');
  const install = fs.readFileSync(path.join(__dirname, '..', 'installer', 'install.sh'), 'utf8');
  const uninstall = fs.readFileSync(path.join(__dirname, '..', 'installer', 'uninstall.sh'), 'utf8');
  assert.match(install, /sd_writable "\$SD_BACKUP_DIR" \|\| fail/);
  assert.ok(install.indexOf('sd_writable "$SD_BACKUP_DIR" || fail') < install.indexOf('expect_pair "$APP_ROOT/cfg/iap2.cfg"'), 'SD check comes before any inspection');
  assert.match(install, /sd_copy "\$ETC_DIR\/procman_core\.cfg" procman_core\.cfg/);
  assert.match(uninstall, /t_rmdir "\$MMI_BACKUP_DIR"/);
  assert.match(uninstall, /nichts von diesem Projekt zurueckgeblieben/);
  assert.doesNotMatch(install, /rm\s+-rf/);
  assert.doesNotMatch(uninstall, /rm\s+-rf/);
});

test('installer scripts call only the programs the radio is known to have; the rest goes through tools.sh', () => {
  const fs = require('node:fs');
  const path = require('node:path');
  // Erster Test im Radio: dirname, cksum, id, tail, uptime, expr fehlen beim Start / first test in a radio: these are missing at boot
  const banned = /(^|[\s(|;`$])(dirname|basename|cksum|tail|head|cut|awk|expr|id|uptime|wc|tr|cmp|diff|touch|sed|sha256sum|rmdir)(\s|$)/;
  for (const name of ['install.sh', 'uninstall.sh']) {
    const lines = fs.readFileSync(path.join(__dirname, '..', 'installer', name), 'utf8').split('\n');
    lines.forEach((line, index) => {
      const code = line.trim();
      if (code.startsWith('#') || /^\s*(echo|fail)\b/.test(code) || /"[^"]*\b(cmp|diff|sha256sum|cksum)\b[^"]*"/.test(code)) return;
      assert.doesNotMatch(code, banned, `${name}:${index + 1} calls a program the radio may not have: ${code}`);
    });
    assert.match(lines.join('\n'), /\. "\$SELF_DIR\/tools\.sh"/);
  }
});

test('native hooks use the QNX 6.5 dlsym handles and never call an unresolved function', () => {
  const fs = require('node:fs');
  const path = require('node:path');
  const src = (name) => fs.readFileSync(path.join(__dirname, '..', 'native', 'delphi-qnx', name), 'utf8');
  // Das echte QNX-6.5-<dlfcn.h>: RTLD_DEFAULT -2, RTLD_NEXT -3. Die frueheren Werte 0/-1 liessen dlsym NULL liefern und
  // stuerzten den NavigationServer beim Start ab (signal 11, ip 0). / the real QNX 6.5 <dlfcn.h> values
  const header = src('include/dcc_qnx.h');
  assert.match(header, /#define RTLD_DEFAULT \(\(void \*\)-2\)/);
  assert.match(header, /#define RTLD_NEXT \(\(void \*\)-3\)/);
  const gate = src('src/video_gate.c');
  for (const call of ['open', 'close', 'write', 'writev']) {
    assert.match(gate, new RegExp(`if \\(!next\\) return -1;`), `${call} wrapper checks the real function`);
    assert.doesNotMatch(gate, new RegExp(`dlsym\\(RTLD_NEXT, "${call}"\\)`), `${call}: no unchecked dlsym`);
  }
  assert.equal((gate.match(/if \(!next\) return -1;/g) || []).length, 4);
  assert.match(src('src/launch_hook.c'), /if\(!next\)return -1;/);
  assert.match(src('src/airplay_hook.c'), /dcc_library_symbol\("libAirPlaySupport\.so"/);
});

test('the iPhone hook leaves its component out once the stock driver counted a rejection', () => {
  const fs = require('node:fs');
  const path = require('node:path');
  const hook = fs.readFileSync(path.join(__dirname, '..', 'native', 'delphi-qnx', 'src', 'ipod_hook.c'), 'utf8');
  // Treiber ipod-drvr-iap2.so (P0879D), link_handle_payload 0x169b0: dev[0xb0]++, ab dem 7. Ablehnung exit(-1).
  assert.match(hook, /#define REJECT_COUNT_OFFSET 0xb0u/);
  assert.match(hook, /rejected!=0u/);
  assert.match(hook, /rejections so far/);
  // Das Log wird fortgeschrieben, nicht bei jedem Eintrag ueberschrieben. / the log is appended to
  assert.match(hook, /lseek\(fd,0,SEEK_END\)/);
});

test('the CarPlay hook sends iAP2 0x5200 only after the ipod hook offered its component and stops when the relay saw 0x52xx', () => {
  const fs = require('node:fs');
  const path = require('node:path');
  const src = (name) => fs.readFileSync(path.join(__dirname, '..', 'native', 'delphi-qnx', name), 'utf8');
  const sender = src('src/rgi_start.c');
  // Rahmen laut Referenzprojekt: 40 40 00 0c 52 00 00 06 00 00 00 10 / frame as in the reference project
  assert.match(sender, /\{0x40, 0x40, 0x00, 0x0c, 0x52, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x10\}/);
  assert.match(sender, /rgi_file_starts\(RGI_READY, "offered"\)/);
  assert.match(sender, /rgi_file_starts\(RGI_SEEN, "1"\)/);
  assert.match(sender, /libiap2client\.so\.1/);
  assert.match(src('src/airplay_hook.c'), /dcc_rgi_start_init\(\);/);
  assert.match(src('src/relay.c'), /mark_seen\(1\)/);
  assert.match(src('src/ipod_hook.c'), /"pending\\n"/);
  assert.match(src('build.sh'), /rgi_start\.o/);
});

test('the AirPlay hook describes the cluster display in schema A, B or C: the RAM file wins, else schema A (no rotation since beta.18)', () => {
  const fs = require('node:fs');
  const path = require('node:path');
  const src = (name) => fs.readFileSync(path.join(__dirname, '..', 'native', 'delphi-qnx', name), 'utf8');
  const schema = src('src/info_schema.c');
  const bStart = schema.indexOf('int dcc_info_schema_b(');
  const cStart = schema.indexOf('CFMutableDictionaryRef dcc_info_schema_c(');
  assert.ok(bStart >= 0 && cStart > bStart, 'both schema functions exist, B before C');
  const schemaB = schema.slice(bStart, cStart);
  const schemaC = schema.slice(cStart);
  for (const key of ['displayPanels', 'extendedFeatures', 'initialVideoStreams', 'drawUIOutsideSafeArea', 'properties']) {
    assert.match(schemaB, new RegExp(`"${key}"`), `schema B sets ${key}`);
  }
  assert.doesNotMatch(schemaB, /"type"/, 'the cluster display of schema B has no type key');
  assert.match(schemaB, /array_count\(stock\) != 1/);
  // schema C = the /info of the reference project that works with iOS 27.2: its own list of suggested UI URLs, real boolean false flags, root features replaced
  for (const key of ['altScreenSuggestUIURLs', 'drawUIOutsideSafeArea', 'viewAreaTransitionControl', 'enabledFeatures', 'initialViewArea', 'primaryInputDevice', 'platformLayer']) {
    assert.match(schemaC, new RegExp(`"${key}"`), `schema C sets or removes ${key}`);
  }
  assert.match(schemaC, /"type", DCC_INFO_ALT_TYPE/);
  assert.match(src('include/dcc_info_schema.h'), /#define DCC_INFO_ALT_TYPE 111/);
  const hook = src('src/airplay_hook.c');
  assert.match(hook, /SCHEMA_FILE "\/dev\/shmem\/mst2-eu-rgi-infoschema"/);
  assert.match(hook, /return file \? file : 1u;/, 'without the RAM file the schema is A');
  assert.doesNotMatch(hook, /schema_order|schema_cursor|schema_sticky/, 'no schema rotation any more');
  assert.match(hook, /if \(schema == 3u\) \{[\s\S]*dcc_info_schema_c[\s\S]*\} else if \(schema == 2u\) \{[\s\S]*dcc_info_schema_b[\s\S]*\} else \{[\s\S]*add_features[\s\S]*add_display/);
  assert.match(hook, /schema != 2u \|\| dict_get\(response, "eventPort"\)/);
  // the offer is limited like the working Delphi system does it: a starting value of 1..19 stays, anything else is 20; info_schema.c only reads the number it is given
  // beta.26: the display numbers (and with them the starting rate) come from dcc_display.h / mst2-eu-display.conf; the standard rate is still 20 and the ceiling is still derived
  assert.match(src('include/dcc_display.h'), /d->fps = 20u;/);
  assert.match(hook, /#define CLUSTER_MAX_FPS dcc_alt111_offer_fps\(\(int\)disp\.fps\)/, 'the display ceiling is derived (20 frames per second as standard)');
  assert.match(src('include/dcc_alt111_ingress.h'), /return \(start >= 1 && start <= 19\) \? start : DCC_ALT111_FPS_DEFAULT;/);
  assert.match(src('include/dcc_alt111_ingress.h'), /#define DCC_ALT111_FPS_DEFAULT 20/);
  assert.match(src('src/alt111_ingress.c'), /if \(fps < 1 \|\| fps > 121\) fps = DCC_ALT111_FPS_DEFAULT;/, 'the same number goes to the ingress: outside 1..121 it is 20');
  assert.match(hook, /dcc_alt111_ingress_set_fps\(CLUSTER_MAX_FPS\)/);
  assert.doesNotMatch(src('src/alt111_ingress.c'), /\b3000u\b/, 'the picture timeline no longer assumes 30 frames/s');
  assert.equal((schema.match(/max_fps/g) || []).length, 2, 'info_schema.c reads the rate from its caller in schema B and C and nothing else');
  assert.doesNotMatch(hook, /"maxFPS", 30|CLUSTER_C_HEIGHT_MM, 30/, 'no 30 left');
  assert.match(src('build.sh'), /info_schema\.o/);
  assert.match(src('build.sh'), /altctl\.o/);
});

test('the second display is closed down the way the stock TearDown can take it, and the phone is asked to draw on it', () => {
  const fs = require('node:fs');
  const path = require('node:path');
  const hook = fs.readFileSync(path.join(__dirname, '..', 'native', 'delphi-qnx', 'src/airplay_hook.c'), 'utf8');
  // stock TearDown does not know stream 111: alone it is not passed on (not done), among others it is stripped
  assert.match(hook, /if \(!others\) \{[\s\S]*\*out_done = 0;[\s\S]*return;/);
  assert.match(hook, /clone_without_alt\(request\)/);
  // the controller sends showUI and forceKeyFrame through SendCommand, holds a reference of the session, and is stopped before the stock TearDown
  assert.match(hook, /"requestUI"/);   // beta.21: the stock library's own request (no uuid); "showUI" is not a string of the stock library
  assert.match(hook, /"forceKeyFrame"/);
  assert.match(hook, /cf_retain\(\(CFTypeRef\)session\)/);
  assert.match(hook, /stop_control\(\);\s*stop_receiver\(\);/);
  // suggestUI is only counted since beta.21: the stock answer is passed on as it is (no forced success any more)
  assert.match(hook, /same_text\(name, "suggestUI"\)/);
  assert.doesNotMatch(hook, /e != 0 && receiver_started/);
});

test('the CarPlay hook acts only at levels 1 to 3 of the attempt journal: attempt begins before an answer changes, verdict after the stock TearDown (beta.18)', () => {
  const fs = require('node:fs');
  const path = require('node:path');
  const src = (name) => fs.readFileSync(path.join(__dirname, '..', 'native', 'delphi-qnx', name), 'utf8');
  const hook = src('src/airplay_hook.c');
  const body = (text, signature) => {
    const start = text.indexOf(signature);
    assert.ok(start >= 0, `${signature} exists`);
    let depth = 0, i = text.indexOf('{', start);
    const begin = i;
    for (; i < text.length; i += 1) {
      if (text[i] === '{') depth += 1;
      if (text[i] === '}') { depth -= 1; if (depth === 0) break; }
    }
    return text.slice(begin, i + 1);
  };
  // /info and SETUP: the connection begins first; level 0 / off sends the stock answer untouched
  const info = body(hook, 'static CFDictionaryRef hooked_server_info_impl(');
  assert.match(info, /ap_connection_begin\(\);\s*if \(!ap_acts\(\)\) \{[\s\S]*?return result;\s*\}/);
  assert.ok(info.indexOf('ap_connection_begin()') < info.indexOf('dcc_info_schema_c'), 'the attempt begins before any answer is built');
  assert.ok(info.indexOf('ap_connection_begin()') < info.indexOf('add_display('), 'the attempt begins before any answer is built (schema A)');
  const setup = body(hook, 'static OSStatus hooked_setup_impl(');
  assert.match(setup, /ap_connection_begin\(\);\s*if \(!ap_acts\(\)\) \{[\s\S]*?goto done;\s*\}/);
  assert.ok(setup.indexOf('ap_connection_begin()') < setup.indexOf('add_features'), 'SETUP: the attempt begins before the answer is changed');
  // the 0x5200 sender starts from level 2 on only; the permit file follows the level of every connection
  for (const text of [info, setup]) assert.match(text, /if \(ap_sender_ok\(\)\) start_sender_once\(\);/);
  assert.doesNotMatch(hook.replace(/if \(ap_sender_ok\(\)\) start_sender_once\(\);/g, ''), /\n\s+start_sender_once\(\);/, 'no other caller starts the sender');
  assert.match(hook, /RGI_PERMIT "\/dev\/shmem\/mst2-eu-rgi-send"/);
  assert.match(hook, /dcc_guard_put\(RGI_PERMIT, ap_sender_ok\(\) \? "1" : "0"\)/);
  assert.match(src('src/rgi_start.c'), /rgi_file_starts\(RGI_PERMIT, "1"\)/);
  // TearDown of the whole session: the stock function first, the verdict (with its fsync) after it
  const down = body(hook, 'static void hooked_teardown_impl(');
  assert.match(down, /stock_teardown\(session, request, reason, out_done\);\s*ap_connection_end\(\);/);
  // the journal decides before the hooks are installed; off = no hook at all
  const bind = body(hook, 'static int bind_and_install(void)');
  assert.ok(bind.indexOf('ap_start()') > 0 && bind.indexOf('ap_start()') < bind.indexOf('install_hooks()'), 'the journal is read before the hooks go in');
  assert.match(bind, /if \(!ap_start\(\)\) \{ st_res_code = run\.ok \? 8 : 9; return 4; \}/);
  // no usable journal = no hooks at all: without the ladder nothing limits the damage of a bad level
  assert.match(body(hook, 'static int ap_start(void)'), /if \(!run\.ok\) return 0;/);
  // the watch thread starts with a connection (never in DT_INIT)
  assert.match(body(hook, 'static void ap_connection_begin(void)'), /watch_start_once\(\);/);
  // the journal and the log live on the persistence partition and are named like our other files
  const ap = src('include/dcc_ap.h');
  assert.match(ap, /#define DCC_AP_JOURNAL "\/persistence\/mst2-eu-ap\.dat"/);
  assert.match(ap, /#define DCC_AP_LOG "\/persistence\/mst2-eu-ap\.log"/);
  assert.match(ap, /#define DCC_AP_STABLE_MS 15000u/);
  assert.match(ap, /#define DCC_AP_STRIKES_MAX 2u/);
  // beta.22: a fresh install starts at the top level at once (the host test of the rung mechanics runs with '0'); an unusable journal keeps the hooks out
  assert.match(ap, /#define DCC_AP_START_LEVEL '3'/);
  assert.match(ap, /if \(!r->ok\) \{ \+\+r->store_fail; return 0; \}/);
  // the host test of the decisions is part of the suite
  assert.match(src('host_test.sh'), /test\/ap_host\.c/);
});

test('night mode, option files, rate limiter and key frame pace of the working Delphi system are in the CarPlay hook (native logic is tested in the host tests)', () => {
  const fs = require('node:fs');
  const path = require('node:path');
  const src = (name) => fs.readFileSync(path.join(__dirname, '..', 'native', 'delphi-qnx', name), 'utf8');
  const hook = src('src/airplay_hook.c');
  const hostTest = src('host_test.sh');
  const body = (text, signature) => {
    const start = text.indexOf(signature);
    assert.ok(start >= 0, `${signature} exists`);
    let depth = 0, i = text.indexOf('{', start);
    const begin = i;
    for (; i < text.length; i += 1) {
      if (text[i] === '{') depth += 1;
      if (text[i] === '}') { depth -= 1; if (depth === 0) break; }
    }
    return text.slice(begin, i + 1);
  };
  // the decisions are in headers with a host test each, and the host tests are part of the suite
  for (const t of ['night_host.c', 'ratelimit_host.c', 'mapurl_host.c', 'altctl_host.c', 'setup_id_host.c', 'health_host.c']) assert.match(hostTest, new RegExp(`test/${t.replace('.', '\\.')}`), `${t} runs in host_test.sh`);
  for (const h of ['dcc_night.h', 'dcc_ratelimit.h', 'dcc_mapurl.h']) assert.match(hook, new RegExp(`#include "${h.replace('.', '\\.')}"`));

  // night mode: switch file, the command with both uuids, written back as the boolean constant, begun with the session, sent by the controller thread
  const night = src('include/dcc_night.h');
  assert.match(night, /#define DCC_NIGHT_FILE "\/dev\/shmem\/mst2-eu-feat-night"/);
  assert.match(night, /return !exists \|\| first != '0';/, 'no file = on, a file = on unless its first character is 0');
  assert.match(hook, /"setNightMode"/);
  assert.match(body(hook, 'static CFMutableDictionaryRef control_request('), /"uuid", CLUSTER_UUID\);\s*dict_set_string\(params, "displayUUID", CLUSTER_UUID\);\s*\}\s*dict_set\(params, "nightMode", \*flag\);/);
  const nightInfo = body(hook, 'static void night_info(');
  assert.match(nightInfo, /dict_get\(info, "nightMode"\)/);
  assert.match(nightInfo, /value == \*cf_true/);
  assert.match(nightInfo, /dict_set\(info, "nightMode", night_now \? \*cf_true : \*cf_false\)/, 'the value is written back as the plain constant');
  const infoImpl = body(hook, 'static CFDictionaryRef hooked_server_info_impl(');
  assert.ok(infoImpl.indexOf('ap_acts()') < infoImpl.indexOf('night_info('), 'the stock answer of level 0 stays untouched');
  assert.ok(infoImpl.indexOf('add_display(') < infoImpl.indexOf('night_info('), 'the night value is read from the answer that goes out');
  assert.match(body(hook, 'static void start_control('), /dcc_night_begin\(&night\);/);
  assert.match(body(hook, 'static void control_extra('), /dcc_night_step\(&night, now, ready\)/, 'beta.26: setNightMode from the first step of the controller, not after showUI');
  assert.match(body(hook, 'static void *control_thread('), /control_extra\(now, night_on, recv_connected && progress\.key_frames\);/);

  // option files and the URL: names, the persistent copy, the default (the map), level 3 only, a changed file is noticed while a session runs
  const url = src('include/dcc_mapurl.h');
  assert.match(url, /#define DCC_MAPURL_BASE "maps:\/car\/instrumentcluster"/);
  assert.match(url, /#define DCC_MAPURL_DIR "\/extbin\/apps\/mst2-eu-carplay-maps\/"/);
  assert.match(url, /#define DCC_MAPURL_RAM "\/dev\/shmem\/mst2-eu-"/);
  assert.match(url, /m->cards = 'c';\s*m->eta = 1;/, 'the default is the reference behaviour: instruction cards with the arrival time');
  assert.ok(!hook.includes('read_option("speedlimit.mode"'), '0.5.2.9: the speed limit switch is not read any more');
  for (const name of ['cards.mode', 'eta.mode', 'carplay.cluster']) assert.ok(hook.includes(`read_option("${name}"`), `${name} is read`);
  assert.ok(!hook.includes('read_option("layout.mode"'), '0.5.3.22: the file of the removed row "Instruction position" is not read any more');
  assert.match(body(hook, 'static int read_option('), /got = read_text\(path, buf, cap\);\s*if \(got >= 0\) return got;/, 'the RAM file first, the persistent copy second');
  assert.match(infoImpl, /if \(run\.level == '3' && !url_overridden\(\)\)/);
  assert.match(infoImpl, /if \(cluster_off\(\)\) \{[\s\S]*return result;/, 'carplay.cluster off: the stock /info');
  assert.match(body(hook, 'static OSStatus hooked_setup_impl('), /if \(cluster_off\(\)\) \{[^}]*goto done;/);
  assert.match(body(hook, 'static void url_poll('), /dcc_urlwatch_change\(&urlwatch, word, ctl\.show_sent > 0u\)/);
  assert.match(body(hook, 'static void control_extra('), /dcc_urlwatch_step\(&urlwatch, now, ready && ctl\.show_sent > 0u\)/);
  assert.match(body(hook, 'static CFMutableDictionaryRef control_request('), /is_request_ui\(action\) \? "requestUI"/);

  // rate limiter: 800..12000, default 6000 in the AID2 build (a budget file with a number changes it, 0 switches it off), budget file, state file, the receiver waits in steps and counts what it reads
  const rate = src('include/dcc_ratelimit.h');
  assert.match(rate, /#define DCC_RATE_MIN_KBPS 800u/);
  assert.match(rate, /#define DCC_RATE_MAX_KBPS 12000u/);
  assert.match(rate, /#define DCC_RATE_DEFAULT_KBPS 6000u/, 'AID2 build: the limiter is on by default (6000 kbit/s)');
  assert.match(rate, /#define DCC_RATE_WINDOW_MS 250u/);
  assert.match(rate, /#define DCC_RATE_BUDGET_FILE "\/dev\/shmem\/mst2-eu-rate\.budget"/);
  assert.match(rate, /#define DCC_RATE_STATE_FILE "\/dev\/shmem\/mst2-eu-rate\.state"/);
  const receiver = body(hook, 'static void *receiver_thread(');
  assert.ok(receiver.indexOf('dcc_rate_gate(&rate, ms)') > 0 && receiver.indexOf('dcc_rate_gate(&rate, ms)') < receiver.indexOf('read(fd, input, sizeof(input))'), 'the gate comes before every read');
  assert.match(receiver, /if \(pause\) \{ delay\(pause\); continue; \}/);
  assert.match(receiver, /dcc_rate_took\(&rate, \(uint32_t\)count\);/);
  assert.match(body(hook, 'static void rate_state_write('), /"budget_kbps"[\s\S]*"waits"[\s\S]*"waited_ms"[\s\S]*"read_kb"[\s\S]*dcc_stage_write_to\(DCC_RATE_STATE_FILE, "rate"/);

  // key frame pace: 0, 5, 10, 20, 40, 80, 160 units of 50 ms
  const altctl = src('include/dcc_altctl.h');
  assert.match(altctl, /#define DCC_ALTCTL_REC_UNIT_MS 50u/);
  assert.match(altctl, /units\[DCC_ALTCTL_REC_STEPS\] = \{ 5, 10, 20, 40, 80, 160 \}/);
  assert.match(src('src/altctl.c'), /dcc_altctl_rec_wait_ms\(c->rec_tries\)/);

  // key frame pace beta.25: the series goes on every 8 s without a limit (the number of tries is only a safety bound), the controller sleeps 20 / 50 / 100 ms
  assert.match(altctl, /#define DCC_ALTCTL_REC_MAX_TRIES 1000u/);
  assert.match(altctl, /#define DCC_ALTCTL_TICK_SHOW_MS 20u/);
  assert.match(altctl, /#define DCC_ALTCTL_TICK_BUSY_MS 50u/);
  assert.match(altctl, /#define DCC_ALTCTL_TICK_IDLE_MS 100u/);
  assert.match(body(hook, 'static void *control_thread('), /delay\(pause_ms\)/);

  // the stream ID of the second display (beta.25): only 0 or an unreadable value is unusable; a separate counter and event; the stock answer then
  assert.match(hook, /#include "dcc_setup_id\.h"/);
  assert.match(body(hook, 'static OSStatus hooked_setup_impl('), /dcc_setup_id_judge\(/);
  assert.match(hook, /ITEM\("setup_alt_bad_id"/);
  // the instructions file for the HMI (beta.25): "native" for the map form, "carplay" for the rest, written on a change
  assert.match(src('include/dcc_mapurl.h'), /#define DCC_MAPURL_INSTRUCTIONS_FILE "\/dev\/shmem\/mst2-eu-instructions"/);
  assert.match(hook, /dcc_mapurl_instructions_word\(/);
  // the persistent kill file (beta.25): the same guard function every part uses
  assert.match(src('include/dcc_guard.h'), /\/persistence\/mst2-eu-off/);

  // every counter the diagnosis reads from the airplay stage file is written by the hook (and the other way round for the new groups)
  const diag = fs.readFileSync(path.join(__dirname, '..', 'tools', 'diagnose.cjs'), 'utf8');
  const extras = diag.slice(diag.indexOf('function evaluateExtras('), diag.indexOf('function confState('));
  const read = new Set([...extras.matchAll(/(?:air|pick)\('([a-z0-9_]+)'/g)].map((m) => m[1]).concat([...extras.matchAll(/old\('([a-z0-9_]+)'\)/g)].map((m) => m[1]), [...extras.matchAll(/has\('airplay', '([a-z0-9_]+)'\)/g)].map((m) => m[1])));
  assert.ok(read.size >= 35, 'the diagnosis reads the new counters');
  for (const key of read) assert.ok(hook.includes(`ITEM("${key}"`), `${key} is written by the hook`);
  const written = [...hook.matchAll(/ITEM\("((?:night|mode|rate)_[a-z0-9_]+)"/g)].map((m) => m[1]);
  for (const key of written) assert.ok(read.has(key) || /^(mode_url_watch_valid|mode_polls|night_info_written_back|night_last_status|mode_url_last_status|night_radio_value|night_car_value|night_decided_by|night_kicks|night_in_display|mode_url_keys)$/.test(key), `${key} is read by the diagnosis (or is a plain counter)`);
});

test('the public repository does not mention the private reference package', () => {
  const fs = require('node:fs');
  const path = require('node:path');
  const root = path.join(__dirname, '..');
  const skip = new Set(['node_modules', '.git', 'build']);
  const word = new RegExp('abw' + 'erk', 'i');
  const hits = [];
  const walk = (dir) => {
    for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
      if (skip.has(entry.name)) continue;
      const full = path.join(dir, entry.name);
      if (entry.isDirectory()) { walk(full); continue; }
      if (!/\.(md|c|h|cjs|js|json|sh|txt|properties|java|cfg|conf|yml|yaml|mf|ps1|vorlage)$/.test(entry.name)) continue;
      if (word.test(fs.readFileSync(full, 'utf8')) || word.test(entry.name)) hits.push(path.relative(root, full));
    }
  };
  walk(root);
  assert.deepEqual(hits, [], 'the owner decided: nothing about that package in the public repository, only "further possibilities were found"');
});

test('no hook starts a thread in its DT_INIT function, and every part has the self-protection guard', () => {
  const fs = require('node:fs');
  const path = require('node:path');
  const src = (name) => fs.readFileSync(path.join(__dirname, '..', 'native', 'delphi-qnx', name), 'utf8');
  // The reference project's unit reset right after boot when a thread started before the process was fully up.
  const body = (text, signature) => {
    const start = text.indexOf(signature);
    assert.ok(start >= 0, `${signature} exists`);
    let depth = 0, i = text.indexOf('{', start);
    const begin = i;
    for (; i < text.length; i += 1) {
      if (text[i] === '{') depth += 1;
      if (text[i] === '}') { depth -= 1; if (depth === 0) break; }
    }
    return text.slice(begin, i + 1);
  };
  assert.doesNotMatch(body(src('src/video_gate.c'), 'void dcc_video_gate_init(void)'), /pthread_create|start_worker_once/);
  assert.doesNotMatch(body(src('src/airplay_hook.c'), 'void dcc_airplay_hook_init(void)'), /dcc_rgi_start_init|start_sender_once|pthread_create/);
  assert.doesNotMatch(body(src('src/ipod_hook.c'), 'void dcc_delphi_init(void)'), /dcc_relay_start/);
  assert.match(src('src/video_gate.c'), /remember\(fd\); start_worker_once\(\)/);
  assert.match(src('src/airplay_hook.c'), /start_sender_once\(\);/);
  assert.match(src('src/ipod_hook.c'), /if\(!relay_started\)/);
  for (const [file, part] of [['src/video_gate.c', 'gate'], ['src/launch_hook.c', 'launch'], ['src/ipod_hook.c', 'ipod'], ['src/airplay_hook.c', 'airplay']]) {
    assert.match(src(file), new RegExp(`dcc_guard_start\\("${part}"\\)`), `${file} starts the guard`);
    assert.match(src(file), new RegExp(`dcc_guard_end\\("${part}"\\)`), `${file} ends the guard`);
  }
  assert.match(src('include/dcc_guard.h'), /mst2-eu-disable/);
  for (const fini of ['dcc_video_gate_fini', 'dcc_launch_fini', 'dcc_ipod_fini', 'dcc_airplay_fini']) assert.match(src('build.sh'), new RegExp(`-fini ${fini}`));
});

test('beta.25: the files between the HMI and the video part have the same names and formats on both sides, and every counter the diagnosis reads exists', () => {
  const fs = require('node:fs');
  const path = require('node:path');
  const root = path.join(__dirname, '..');
  const text = (...parts) => fs.readFileSync(path.join(root, ...parts), 'utf8');
  const native = (name) => text('native', 'delphi-qnx', name);
  const gate = native('src/video_gate.c'), hook = native('src/airplay_hook.c'), build = native('build.sh'), hostTest = native('host_test.sh');
  const video = (name) => text('native', 'video', name);
  // the two RAM files of the HMI: the names are the HMI's own constants
  const gates = text('hmi', 'src', 'mst2', 'eu', 'cluster', 'ClusterGates.java'), recovery = text('hmi', 'src', 'mst2', 'eu', 'cluster', 'KombiStreamRecovery.java');
  assert.match(native('include/dcc_health.h'), /#define DCC_HEALTH_FILE "\/dev\/shmem\/mst2-eu-output\.health"/);
  assert.ok(gates.includes('/dev/shmem/mst2-eu-output.health'), 'the HMI reads the health file the video part writes');
  assert.match(native('include/dcc_syncreq.h'), /#define DCC_SYNC_FILE "\/dev\/shmem\/mst2-eu-sync\.req"/);
  assert.ok(recovery.includes('/dev/shmem/mst2-eu-sync.req'), 'the HMI writes the sync request file the video part reads');
  assert.match(gates, /starting with "sat"/, 'the HMI looks for a first word starting with sat');
  assert.match(native('include/dcc_health.h'), /"sat <backlog>" or "ok"/, 'the verdict text starts with sat or is ok');
  // the video part does both, from the worker's own service routine, with the real (not the hooked) open
  assert.match(gate, /static void car_service\(uint32_t now\)[\s\S]*sync_service\(now\);[\s\S]*health_service\(now\);/);
  assert.match(gate, /real_open\(DCC_SYNC_FILE, O_RDONLY\)/);
  assert.match(gate, /real_open\(DCC_HEALTH_FILE, O_WRONLY \| O_CREAT, 0666\)/);
  assert.match(gate, /dcc_video_slot_need\(slot_w, DCC_VIDEO_NEED_SYNC\)/);
  assert.match(video('include/dcc_video_slot.h'), /#define DCC_VIDEO_NEED_SYNC 16u/);
  // the picture history: written by the receiver, read by the gate; the gate is built with the module, the unit test is registered
  assert.match(video('src/dcc_screen_session.c'), /tap\(session->tap_opaque, DCC_SCREEN_TAP_UNIT/);
  assert.match(native('src/alt111_ingress.c'), /session\.tap = gop_tap;/);
  assert.match(gate, /gop_replay\(0, prev_sequence \+ 2u, sequence - 2u, now\)/);
  assert.match(gate, /gop_replay\(1, 0, sequence - 2u, now\)/);
  assert.equal((build.match(/dcc_video_gop\.o/g) || []).length >= 4, true, 'the module is compiled once and linked into the gate, the runtime and the CarPlay part');
  assert.match(hostTest, /dcc_video_gop\.c/);
  assert.match(video('CMakeLists.txt'), /gop_test/);
  assert.match(video('CMakeLists.txt'), /gop_stress/);
  // every counter name the diagnosis reads in the cluster section is written by the part it names
  const diag = text('tools', 'diagnose.cjs');
  const section = diag.slice(diag.indexOf('const MAP_SWITCH_GATES'), diag.indexOf('function confState('));
  const names = (re, src) => [...src.matchAll(re)].map((m) => m[1]);
  const arrays = [...section.matchAll(/for \(const k of \[([^\]]+)\]\)/g)].flatMap((m) => [...m[1].matchAll(/'([a-z0-9_]+)'/g)].map((x) => x[1]));
  const carKeys = new Set([...names(/\bcar\('([a-z0-9_]+)'\)/g, section), ...names(/has\('carrier', '([a-z0-9_]+)'\)/g, section), ...arrays.filter((k) => !/^(hook_|gop_appended|gop_restarts|gop_resets|gop_broken|gop_skipped|gop_errors|gop_entries_max|gop_bytes_max)/.test(k) || /^gop_(mapped|map_fail|off)$/.test(k))]);
  for (const kind of ['empty', 'dropped', 'sequence', 'backlog', 'carrier', 'torn', 'unavailable']) { carKeys.add(`gop_fill_fail_${kind}`); carKeys.add(`gop_rearm_fail_${kind}`); }
  for (const key of names(/\b(leave_[a-z]+): L\(/g, section)) carKeys.add(key);
  assert.ok(carKeys.size >= 40, 'the section reads the carrier counters');
  const leaveNames = [...gate.matchAll(/"(leave_[a-z]+)"/g)].map((m) => m[1]);
  for (const key of carKeys) assert.ok(gate.includes(`CI("${key}"`) || leaveNames.includes(key), `${key} is written by the video part (carrier.state)`);
  const airKeys = new Set([...names(/\bair\('([a-z0-9_]+)'\)/g, section), ...names(/has\('airplay', '([a-z0-9_]+)'\)/g, section), ...arrays.filter((k) => /^(gop_appended|gop_restarts|gop_resets|gop_broken|gop_skipped|gop_errors|gop_entries_max|gop_bytes_max)$/.test(k))]);
  assert.ok(airKeys.size >= 15, 'the section reads the CarPlay counters');
  for (const key of airKeys) assert.ok(hook.includes(`ITEM("${key}"`), `${key} is written by the CarPlay part`);
  const hmiNames = text('hmi', 'src', 'mst2', 'eu', 'cluster', 'Stage.java');
  for (const key of names(/\bhmi\('([a-z0-9_]+)'\)/g, section).concat(names(/has\('hmi', '([a-z0-9_]+)'\)/g, section))) assert.ok(hmiNames.includes(`"${key}"`), `${key} is written by the HMI`);
  // the diagnosis finds the carrier file where the logger copies it
  assert.match(diag, /\(rate\|carrier\)\\\.state/);
  assert.match(gate, /#define CAR_STATE_FILE "\/dev\/shmem\/mst2-eu-carrier\.state"/);

  // step c7 (the HMI shell) reads the counters of the HMI one by one, by their exact names: every core value of the task is read, and the file has the name the HMI writes
  const c7 = diag.slice(diag.indexOf("// c7: the HMI shell"), diag.indexOf('function confState('));
  const hmiNamesList = [...hmiNames.matchAll(/"([a-z0-9_]+)"/g)].map((m) => m[1]);
  for (const key of ['map_owner_mode', 'map_owner_hidden_now', 'map_owner_masked', 'map_owner_passed', 'map_owner_acks', 'map_owner_errors', 'map_owner_fallbacks', 'map_owner_restores',
    'nav_proxy_state', 'nav_proxy_installs', 'nav_proxy_errors', 'nav_proxy_notifies', 'nav_proxy_repairs', 'cp_proxy_state', 'cp_proxy_installs', 'cp_proxy_errors', 'cp_proxy_notifies', 'cp_proxy_suppressed', 'cp_proxy_repairs', 'cp_connected_state',
    'recovery_state', 'recovery_errors', 'recovery_rate_seen', 'recovery_cycles', 'recovery_takeovers', 'recovery_reenables', 'recovery_sync_requests', 'recovery_unavailable', 'recovery_gfx_state', 'recovery_data_rate', 'recovery_sync_stuck_cycles',
    'recovery_stop_restores', 'recovery_carrier_episodes', 'recovery_sync_immediate', 'recovery_immediate_ticks', 'video_active_now', 'video_stale_resets', 'video_lease_extended', 'video_released_disconnected', 'video_keepalive_bits', 'carrier_mode_now', 'carrier_alive_now']) {
    assert.ok(c7.includes(`hmi('${key}')`), `c7 reads ${key}`);
    assert.ok(hmiNamesList.includes(key), `${key} is a counter of Stage.java`);
  }
  assert.ok(text('hmi', 'src', 'mst2', 'eu', 'cluster', 'Stage.java').includes('"/dev/shmem/mst2-eu-stage-hmi.txt"') && c7.includes('/dev/shmem/mst2-eu-stage-hmi.txt'), 'c7 names the counter file of the HMI');
  assert.ok(c7.includes("air('keepalive_seen')") && c7.includes("air('keepalive_flag_writes')") && c7.includes("car('keepalive_bits_seen')") && c7.includes("car('alive_notes')"), 'c7 shows the chain of the keepalive counters');
  assert.ok(section.includes("car('patch_profile_idc')") && section.includes("car('patch_level')") && section.includes("car('sps_width')") && section.includes("car('sps_height')"), 'c3 shows profile, level and the picture size');

  // the keepalive sign of life (beta.25, native): the flag word of the slot has two halves, and no exact comparison looks at the raw word
  const slotSrc = video('src/dcc_video_slot.c');
  assert.match(video('include/dcc_video_slot.h'), /#define DCC_VIDEO_FLAG_MASK 0x0000ffffu/);
  assert.match(slotSrc, /\(flags & DCC_VIDEO_FLAG_MASK\) != DCC_VIDEO_FLAG_STOP/, 'the writer takes a stop marker by the frame flags');
  assert.match(slotSrc, /frame_flags = slot->flags & DCC_VIDEO_FLAG_MASK/, 'the reader returns the frame flags without the counter');
  assert.match(slotSrc, /frame_flags != DCC_VIDEO_FLAG_STOP/, 'and checks the empty frame with them');
  const sources = [];
  const walkSrc = (dir) => { for (const e of fs.readdirSync(dir, { withFileTypes: true })) { const full = path.join(dir, e.name); if (e.isDirectory()) { if (!['tests', 'test', 'build'].includes(e.name)) walkSrc(full); } else if (/\.(c|h)$/.test(e.name)) sources.push(full); } };
  walkSrc(path.join(root, 'native'));
  assert.ok(sources.length > 30, 'the native sources were found');
  for (const file of sources) {
    const lines = fs.readFileSync(file, 'utf8').split('\n');
    lines.forEach((line, i) => assert.doesNotMatch(line.replace(/\/\*.*?\*\//g, '').replace(/\/\/.*$/, ''), /(->|\.)flags\s*[!=]=\s*DCC_VIDEO_FLAG_/, `${path.relative(root, file)}:${i + 1} compares the raw flag word with a frame flag`));
  }
  assert.match(video('src/dcc_screen_session.c'), /dcc_video_slot_set_keepalive\(session->slot, session->keepalive_count\)/);
  assert.match(video('src/dcc_screen_session.c'), /case DCC_SCREEN_KEEPALIVE:\s*case DCC_SCREEN_KEEPALIVE_BODY:/, 'both keepalive opcodes are counted');
  assert.match(video('src/dcc_screen_session.c'), /flags \| counter_bits\(session\)/, 'a frame publish keeps the counter');
  assert.match(video('src/dcc_screen_session.c'), /DCC_VIDEO_FLAG_STOP \|\s*counter_bits\(session\)/, 'a stop publish keeps the counter');
  assert.match(gate, /dcc_car_note_alive\(&car, now\)/, 'the worker tells the carrier about every change of the counter');
  assert.match(video('src/dcc_carrier.c'), /!\(c->alive_seen && age\(ms, c->alive_ms\) < \(int32_t\)DCC_CAR_IDLE_MS\)/, 'a sign of life holds off the IDLE exit');
  assert.match(video('src/dcc_carrier.c'), /behind <= DCC_CAR_PTS_BUMP_WINDOW/);
  assert.match(video('include/dcc_carrier.h'), /#define DCC_CAR_PTS_BUMP_WINDOW 44999u/);
  assert.match(native('src/alt111_ingress.c'), /keepalive_flag_writes/);
  // the own SPS reader is compiled into the video part (diagnosis figures) and tested on the host
  assert.match(build, /dcc_sps\.c" -o "\$OUT\/dcc_sps\.o"/);
  assert.match(build, /libmst2_eu_video_gate\.so[^\n]*\n?[^\n]*dcc_sps\.o/);
  assert.match(hostTest, /dcc_sps\.c/);
  assert.match(video('CMakeLists.txt'), /add_test\(NAME sps_test/);
  assert.match(video('CMakeLists.txt'), /src\/dcc_sps\.c/);
  assert.ok(fs.existsSync(path.join(root, 'native', 'video', 'tests', 'sps_test.c')), 'the SPS test exists');
});

test('beta.26: display numbers from a file, the phone stream in the log, one requestUI from the receiver thread, no fsync in the hooks (native logic is tested in the host tests)', () => {
  const fs = require('node:fs');
  const path = require('node:path');
  const src = (name) => fs.readFileSync(path.join(__dirname, '..', 'native', 'delphi-qnx', name), 'utf8');
  const hook = src('src/airplay_hook.c');
  const body = (text, signature) => {
    const start = text.indexOf(signature);
    assert.ok(start >= 0, `${signature} exists`);
    let depth = 0, i = text.indexOf('{', start);
    const begin = i;
    for (; i < text.length; i += 1) {
      if (text[i] === '{') depth += 1;
      if (text[i] === '}') { depth -= 1; if (depth === 0) break; }
    }
    return text.slice(begin, i + 1);
  };
  const hostTest = src('host_test.sh');
  for (const t of ['display_host.c', 'phone_sps_host.c']) assert.match(hostTest, new RegExp(`test/${t.replace('.', '\\.')}`), `${t} runs in host_test.sh`);
  // the display numbers: not in the code any more, standard = the reference values, the file in four places, the whole file refused on any error
  const display = src('include/dcc_display.h');
  assert.match(display, /d->width = 1010u; d->height = 376u;/);
  assert.match(display, /d->mm_w = 244u; d->mm_h = 91u;/);
  assert.match(display, /d->safe_x = 365u; d->safe_y = 46u; d->safe_w = 280u; d->safe_h = 280u;/);
  assert.match(display, /#define DCC_DISPLAY_FILE_SD1 "\/sdc1\/mst2d-carplay-aid\/mst2-eu-display\.conf"/);
  assert.match(display, /#define DCC_DISPLAY_FILE_RAM "\/dev\/shmem\/mst2-eu-display\.conf"/);
  assert.doesNotMatch(hook.replace(/^static struct dcc_display disp = .*$/m, ''), /\b1010\b|\b376\b|CLUSTER_WIDTH|CLUSTER_HEIGHT|CLUSTER_C_/, 'no display number is left in the hook');
  assert.match(body(hook, 'static CFDictionaryRef hooked_server_info_impl('), /display_load\(\)/);
  const add = body(hook, 'static void add_display(');
  for (const field of ['disp.width', 'disp.height', 'disp.mm_w', 'disp.mm_h', 'disp.safe_x', 'disp.safe_y', 'disp.safe_w', 'disp.safe_h']) assert.ok(add.includes(field), `schema A uses ${field}`);
  // the phone stream: read once per session from the first picture, numbers only
  assert.match(body(hook, 'static void *receiver_thread('), /phone_stream_note\(&g\)/);
  assert.match(body(hook, 'static void phone_stream_note(const struct dcc_alt111_stats *g)\n{'), /dcc_phone_sps_from_avcc\(/);
  // requestUI: once, from the receiver thread, right after accept; the controller repeats only after an error
  const receiver = body(hook, 'static void *receiver_thread(');
  assert.ok(receiver.indexOf('"phone connected to the stream port"') < receiver.indexOf('show_by_receiver();') && receiver.indexOf('show_by_receiver();') < receiver.indexOf('recv_connected = 1;'), 'requestUI right after accept(), before the controller sees the connection');
  assert.match(src('include/dcc_altctl.h'), /#define DCC_ALTCTL_SHOW_MAX 3u/);
  assert.match(src('src/altctl.c'), /!p->frames && c->show_last_failed && c->show_sent < DCC_ALTCTL_SHOW_MAX/);
  // the hooks do not wait for the flash: the journal and the log are flushed by a thread of their own once the hooks run
  assert.match(hook, /run\.defer = 1;/);
  for (const fn of ['static CFDictionaryRef hooked_server_info_impl(', 'static OSStatus hooked_setup_impl(', 'static void hooked_teardown_impl(']) assert.doesNotMatch(body(hook, fn), /fsync/, `${fn} does not call fsync`);
  assert.match(body(hook, 'static void ap_connection_begin('), /dcc_ap_run_begin\(&run, now, &judged\)\)[\s\S]*flush_kick\(\);/);
  assert.match(body(hook, 'static void flush_kick('), /pthread_create\(&thread, NULL, flush_thread, NULL\)/);
  assert.match(body(hook, 'static void air_event_ex('), /run\.defer/);
  assert.match(src('include/dcc_ap.h'), /dcc_ap_store_ex\(&r->st, r->defer \? 0 : 1\)/);
  assert.match(body(hook, 'void dcc_airplay_fini(void)'), /run\.defer = 0;/, 'the process end flushes in its own thread');
});
