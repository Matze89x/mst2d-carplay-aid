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
  assert.match(hook, /#define CLUSTER_MAX_FPS 25/, 'the display ceiling is 25 frames per second');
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
  assert.match(hook, /"showUI"/);
  assert.match(hook, /"forceKeyFrame"/);
  assert.match(hook, /cf_retain\(\(CFTypeRef\)session\)/);
  assert.match(hook, /stop_control\(\);\s*stop_receiver\(\);/);
  // suggestUI is answered with success only while the receiver of stream 111 runs
  assert.match(hook, /same_text\(name, "suggestUI"\)/);
  assert.match(hook, /e != 0 && receiver_started/);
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
  // a fresh install starts at level 0 (the hooks only watch); an unusable journal keeps the hooks out
  assert.match(ap, /#define DCC_AP_START_LEVEL '0'/);
  assert.match(ap, /if \(!r->ok\) \{ \+\+r->store_fail; return 0; \}/);
  // the host test of the decisions is part of the suite
  assert.match(src('host_test.sh'), /test\/ap_host\.c/);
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
