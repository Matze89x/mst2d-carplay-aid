'use strict';
// beta.42: the update in place (installer/install.sh, do_update) and the universal uninstaller, run for real with /bin/sh on a stand-in radio
// made of small synthetic files. Needs root (install.sh refuses otherwise); the project's build container runs as root.
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const crypto = require('node:crypto');
const { spawnSync } = require('node:child_process');
const { updateFrom, versionOf, stageName, WORK_STATES } = require('../tools/build-stage.cjs');
const { makeDelta } = require('../tools/delta.cjs');

const root = path.resolve(__dirname, '..');
const isRoot = typeof process.getuid === 'function' && process.getuid() === 0;
const skip = isRoot ? false : 'needs root (run in the build container)';
const JAR_REF = '/extbin/apps/mst2-eu-carplay-maps/mst2-eu-rgi-hmi.jar';
const TRAIN = 'MST2_EU_VW_TEST';
const PAYLOAD = ['libmst2_eu_ipod.so', 'libmst2_eu_launch.so', 'libmst2_eu_video_gate.so', 'libmst2_eu_airplay.so', 'mst2-eu-rgi-hmi.jar', 'mst2-eu-decoder'];
const KEYS = { 'libmst2_eu_ipod.so': 'IPOD', 'libmst2_eu_launch.so': 'LAUNCH', 'libmst2_eu_video_gate.so': 'GATE', 'libmst2_eu_airplay.so': 'AIRPLAY', 'mst2-eu-rgi-hmi.jar': 'JAR', 'mst2-eu-decoder': 'DECODER' };

// 0.5.0: the program of the package, built once for this computer (on the radio it is the QNX build of the same source)
let toolBytes = null;
function tool() {
  if (toolBytes) return toolBytes;
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'pkgtool-'));
  const out = path.join(dir, 'mst2-eu-pkgtool');
  const r = spawnSync('cc', ['-O1', '-o', out, path.join(root, 'native/delphi-qnx/tool/pkg_tool.c')], { encoding: 'utf8' });
  assert.equal(r.status, 0, r.stderr);
  toolBytes = fs.readFileSync(out); fs.rmSync(dir, { recursive: true, force: true });
  return toolBytes;
}
const pairOf = (buf) => `${buf.length} ${crypto.createHash('sha256').update(buf).digest('hex')}`;

const pair = (text) => `${Buffer.byteLength(text)} ${crypto.createHash('sha256').update(text).digest('hex')}`;
const put = (file, text, mode = 0o644) => { fs.mkdirSync(path.dirname(file), { recursive: true }); fs.writeFileSync(file, text); fs.chmodSync(file, mode); };
const get = (file) => fs.readFileSync(file, 'utf8');

// the stand-in stock files and their prepared counterparts (same length, as the CRC contract demands)
const STOCK = {
  iap2: 'iap2 stock ............\n',
  bundles: 'bundles stock ...............................................\n',
  procman: 'CarPlay -c15\nNavigationServer NavServer.cfg\n#' + '.'.repeat(60) + '\n',
  hmi: '#!/bin/sh\nVERSION=H29.319.115\n#' + '.'.repeat(80) + '\n',
};
const PATCHED = {
  iap2: 'iap2 patched ..........\n',
  bundles: 'bundles patched .............................................\n',
  procman: 'CarPlay -c15\nNavigationServer NavServer.cfg\n#LD_PRELOAD=/x/mst2-eu-carplay-maps' + '.'.repeat(26) + '\n',
  hmi: '#!/bin/sh\nVERSION=H29.319.115\n#' + JAR_REF + '.'.repeat(80 - JAR_REF.length) + '\n',
};
for (const k of Object.keys(STOCK)) assert.equal(STOCK[k].length, PATCHED[k].length, k);

function makeStage(dir, version, updateFrom, patched = PATCHED) {
  for (const f of ['install.sh', 'uninstall.sh', 'tools.sh']) fs.copyFileSync(path.join(root, 'installer', f), path.join(dir, f));
  const rows = [
    `TARGET_ID='test'`, `TARGET_TRAIN='${TRAIN}'`, `TARGET_MU='0000'`, `STAGE_VERSION='${version}'`,
    ...(updateFrom ? [`UPDATE_FROM='${updateFrom}'`] : []),
    `HMI_VARIANTS='STOCK'`, `EXPECT_HMI_VERSION='H29.319.115'`,
    `EXPECT_IAP2='${pair(STOCK.iap2)}'`, `EXPECT_BUNDLES='${pair(STOCK.bundles)}'`, `EXPECT_PROCMAN='${pair(STOCK.procman)}'`, `EXPECT_HMI_STOCK='${pair(STOCK.hmi)}'`,
    `EXPECT_PATCHED_HMI_STOCK='${pair(patched.hmi)}'`, `EXPECT_PATCHED_PROCMAN='${pair(patched.procman)}'`,
    `EXPECT_PATCHED_IAP2='${pair(patched.iap2)}'`, `EXPECT_PATCHED_BUNDLES='${pair(patched.bundles)}'`,
  ];
  for (const f of PAYLOAD) {
    const text = `${f} of ${version}\n`;
    put(path.join(dir, 'payload', f), text, 0o755);
    rows.push(`EXPECT_PAYLOAD_${KEYS[f]}='${pair(text)}'`);
  }
  // 0.5.0: no file of the radio in the package: recipes and the program instead
  for (const [name, key] of [['iap2', 'iap2'], ['bundles', 'bundles'], ['procman', 'procman'], ['hmi.stock', 'hmi']]) {
    fs.mkdirSync(path.join(dir, 'delta'), { recursive: true });
    fs.writeFileSync(path.join(dir, 'delta', `${name}.fwd`), makeDelta(Buffer.from(STOCK[key]), Buffer.from(patched[key])));
    fs.writeFileSync(path.join(dir, 'delta', `${name}.rev`), makeDelta(Buffer.from(patched[key]), Buffer.from(STOCK[key])));
  }
  fs.writeFileSync(path.join(dir, 'mst2-eu-pkgtool'), tool()); fs.chmodSync(path.join(dir, 'mst2-eu-pkgtool'), 0o755);
  rows.push(`EXPECT_TOOL='${pairOf(tool())}'`);
  fs.writeFileSync(path.join(dir, 'stage.conf'), rows.join('\n') + '\n');
  return dir;
}

function world() {
  const top = fs.mkdtempSync(path.join(os.tmpdir(), 'mst2 update-'));      // a space in the path on purpose
  const w = { top, app: path.join(top, 'apps'), etc: path.join(top, 'etc'), persist: path.join(top, 'persistence'), n: 0 };
  put(path.join(w.app, 'cfg/iap2.cfg'), STOCK.iap2);
  put(path.join(w.app, 'hmi/HMI/config/bundles.properties'), STOCK.bundles);
  put(path.join(w.app, 'hmi/HMI/runHMI.sh'), STOCK.hmi, 0o755);
  put(path.join(w.etc, 'procman_core.cfg'), STOCK.procman);
  fs.mkdirSync(w.persist);
  w.ram = path.join(top, 'ram'); fs.mkdirSync(w.ram);       // stands for /dev/shmem
  w.own = path.join(w.app, 'mst2-eu-carplay-maps');
  w.backup = path.join(w.app, 'mst2-eu-carplay-maps-backup');
  w.stage = (version, from, patched) => makeStage(fs.mkdtempSync(path.join(top, 'stage-')), version, from, patched);
  w.run = (stage, script, ...args) => {
    w.n += 1;
    return spawnSync('/bin/sh', [path.join(stage, script), ...args], {
      encoding: 'utf8',
      env: { PATH: process.env.PATH, APP_ROOT: w.app, ETC_DIR: w.etc, PERSIST_DIR: w.persist, SD_BACKUP_DIR: path.join(top, `sd-${w.n}`), MST2_WORK: w.ram },
    });
  };
  w.live = () => ({
    iap2: get(path.join(w.app, 'cfg/iap2.cfg')), bundles: get(path.join(w.app, 'hmi/HMI/config/bundles.properties')),
    hmi: get(path.join(w.app, 'hmi/HMI/runHMI.sh')), procman: get(path.join(w.etc, 'procman_core.cfg')),
  });
  w.payloadOf = (version) => PAYLOAD.every((f) => get(path.join(w.own, f)) === `${f} of ${version}\n`);
  w.snapshot = () => {
    const out = {};
    const walk = (d) => { for (const e of fs.readdirSync(d, { withFileTypes: true })) { const p = path.join(d, e.name); if (e.isDirectory()) walk(p); else out[p] = get(p); } };
    walk(w.app); walk(w.etc); walk(w.persist);
    return out;
  };
  w.done = () => fs.rmSync(top, { recursive: true, force: true });
  return w;
}

const V40 = '0.1.0-beta.40', V41 = '0.1.0-beta.41', V42 = '0.1.0-beta.42', V39 = '0.1.0-beta.39';
const FROM = V41;      // what a beta.42 package lists: updates start at beta.41

function installed(w, version = V41) {
  const r = w.run(w.stage(version, ''), 'install.sh');
  assert.equal(r.status, 0, r.stdout + r.stderr);
  assert.equal(get(path.join(w.own, '.installed')).trim(), `${TRAIN} ${version}`);
}

test('stageConf lists the versions an update is possible from: beta.41 up to the one before', () => {
  assert.equal(updateFrom(V42), V41);
  assert.equal(updateFrom('0.1.0-beta.44'), '0.1.0-beta.41 0.1.0-beta.42 0.1.0-beta.43');
  assert.equal(updateFrom('0.1.0-beta.45'), '0.1.0-beta.41 0.1.0-beta.42 0.1.0-beta.43 0.1.0-beta.44');
  assert.equal(updateFrom('0.1.0-beta.46'), '0.1.0-beta.41 0.1.0-beta.42 0.1.0-beta.43 0.1.0-beta.44 0.1.0-beta.45');
  assert.equal(updateFrom('0.1.0-beta.47'), '0.1.0-beta.41 0.1.0-beta.42 0.1.0-beta.43 0.1.0-beta.44 0.1.0-beta.45 0.1.0-beta.46');
  assert.equal(updateFrom('0.1.0-beta.48'), '0.1.0-beta.41 0.1.0-beta.42 0.1.0-beta.43 0.1.0-beta.44 0.1.0-beta.45 0.1.0-beta.46 0.1.0-beta.47');
  assert.equal(updateFrom('0.1.0-beta.49'), '0.1.0-beta.41 0.1.0-beta.42 0.1.0-beta.43 0.1.0-beta.44 0.1.0-beta.45 0.1.0-beta.46 0.1.0-beta.47 0.1.0-beta.48');
  assert.equal(updateFrom('0.1.0-beta.50'), '0.1.0-beta.41 0.1.0-beta.42 0.1.0-beta.43 0.1.0-beta.44 0.1.0-beta.45 0.1.0-beta.46 0.1.0-beta.47 0.1.0-beta.48 0.1.0-beta.49');
  assert.equal(updateFrom('0.1.0-beta.51'), '0.1.0-beta.41 0.1.0-beta.42 0.1.0-beta.43 0.1.0-beta.44 0.1.0-beta.45 0.1.0-beta.46 0.1.0-beta.47 0.1.0-beta.48 0.1.0-beta.49 0.1.0-beta.50');
  assert.equal(updateFrom(V41), '');
  assert.equal(updateFrom(V40), '');
  assert.equal(updateFrom('1.0.0'), '');
  assert.match(fs.readFileSync(path.join(root, 'tools/build-stage.cjs'), 'utf8'), /line\('UPDATE_FROM', updateFrom\(version\)\)/);
});

test('update in place: new payload, settings and backup untouched, trial run again, nothing left over', { skip }, () => {
  const w = world();
  try {
    installed(w);
    fs.writeFileSync(path.join(w.own, 'cards.mode'), 'x\n');                       // the owner's choice
    fs.writeFileSync(path.join(w.persist, 'mst2-eu-menu.conf'), 'fps=15\n');       // the menu's settings
    fs.writeFileSync(path.join(w.persist, 'mst2-eu-boot.dat'), 'J1 T 04 B 50CF\n'); // a tripped protection
    fs.writeFileSync(path.join(w.persist, 'mst2-eu-ap.dat'), 'A1 0 0 2 0 01 0000\n');
    const backupBefore = fs.readdirSync(w.backup).sort().map((f) => f + '=' + get(path.join(w.backup, f)));
    const sdBefore = fs.readdirSync(w.top).filter((f) => f.startsWith('sd-'));
    const stage = w.stage(V42, FROM);
    const check = w.run(stage, 'install.sh', '--check');
    assert.equal(check.status, 0, check.stdout + check.stderr);
    assert.match(check.stdout, /update from 0\.1\.0-beta\.41 to 0\.1\.0-beta\.42 is possible/);
    assert.ok(w.payloadOf(V41), '--check changes nothing');
    const r = w.run(stage, 'install.sh');
    assert.equal(r.status, 0, r.stdout + r.stderr);
    assert.ok(w.payloadOf(V42), 'the payload is the new one');
    assert.equal(get(path.join(w.own, '.installed')).trim(), `${TRAIN} ${V42}`);
    assert.deepEqual(fs.readdirSync(w.backup).sort().map((f) => f + '=' + get(path.join(w.backup, f))), backupBefore, 'the backup on the radio is untouched');
    assert.equal(get(path.join(w.backup, 'runHMI.sh')), STOCK.hmi);
    assert.equal(get(path.join(w.own, 'cards.mode')), 'x\n');
    assert.equal(get(path.join(w.persist, 'mst2-eu-menu.conf')), 'fps=15\n');
    assert.ok(!fs.existsSync(path.join(w.persist, 'mst2-eu-boot.dat')), 'boot journal fresh: trial run');
    assert.ok(!fs.existsSync(path.join(w.persist, 'mst2-eu-ap.dat')));
    assert.ok(!fs.existsSync(path.join(w.persist, 'mst2-eu-off')), 'the off switch is gone again');
    assert.deepEqual(fs.readdirSync(w.own).filter((f) => f === '.updating' || f.endsWith('.new')), []);
    assert.deepEqual(w.live(), PATCHED, 'the four system files are the prepared ones');
    const sdNew = fs.readdirSync(w.top).filter((f) => f.startsWith('sd-') && !sdBefore.includes(f));
    assert.equal(sdNew.length, 1, 'the update puts one copy of the stock files on this card (--check puts none)');
    for (const [f, text] of [['iap2.cfg', STOCK.iap2], ['bundles.properties', STOCK.bundles], ['procman_core.cfg', STOCK.procman], ['runHMI.sh', STOCK.hmi]]) {
      assert.equal(get(path.join(w.top, sdNew[0], f)), text, 'copy on the card: ' + f);
    }
    // the same card again: nothing to do, nothing changed
    const before = w.snapshot();
    const again = w.run(stage, 'install.sh');
    assert.equal(again.status, 0, again.stdout + again.stderr);      // 0.5.0: skipped, not an error
    assert.match(again.stdout, /Version 0\.1\.0-beta\.42 is already installed and complete \(every file checked\)/);
    assert.deepEqual(w.snapshot(), before);
    assert.deepEqual(fs.readdirSync(w.ram), [], 'nothing left in RAM');
    // ... but only when it really is this package: one changed byte in a file of ours, or in a system file, and the card stops without a change
    for (const file of [path.join(w.own, 'libmst2_eu_airplay.so'), path.join(w.app, 'cfg/iap2.cfg')]) {
      const good = get(file); fs.writeFileSync(file, good.replace(/.$/m, '#'));
      const mid = w.snapshot();
      const foreign = w.run(stage, 'install.sh');
      assert.notEqual(foreign.status, 0, file);
      assert.match(foreign.stdout, /are not the ones of this package/);
      assert.deepEqual(w.snapshot(), mid, 'nothing changed');
      fs.writeFileSync(file, good);
    }
  } finally { w.done(); }
});

test('update is refused, with nothing changed, for a version not in the list, another train, a missing or foreign backup, an unclear system file', { skip }, () => {
  const cases = [
    ['beta.40: below the first version that can be updated', (w) => fs.writeFileSync(path.join(w.own, '.installed'), `${TRAIN} ${V40}\n`), /no update from version 0\.1\.0-beta\.40/],
    ['beta.39', (w) => fs.writeFileSync(path.join(w.own, '.installed'), `${TRAIN} ${V39}\n`), /no update from version 0\.1\.0-beta\.39/],
    ['newer than the card', (w) => fs.writeFileSync(path.join(w.own, '.installed'), `${TRAIN} 0.1.0-beta.43\n`), /no update from version 0\.1\.0-beta\.43/],
    ['marker without a version', (w) => fs.writeFileSync(path.join(w.own, '.installed'), `${TRAIN}\n`), /no update from version unknown/],
    ['another train', (w) => fs.writeFileSync(path.join(w.own, '.installed'), `MST2_EU_VW_OTHER ${V41}\n`), /another software train/],
    ['backup folder missing', (w) => fs.rmSync(w.backup, { recursive: true }), /backup of the stock files is missing/],
    ['backup file of another size', (w) => fs.writeFileSync(path.join(w.backup, 'iap2.cfg'), 'short\n'), /unexpected size/],
    ['backup of another interface version', (w) => fs.writeFileSync(path.join(w.backup, 'runHMI.sh'), STOCK.hmi.replace('.115', '.120')), /SHA-256|another software version/],
    ['system file of another length', (w) => fs.appendFileSync(path.join(w.etc, 'procman_core.cfg'), 'more\n'), /state is unclear/],
    ['runHMI.sh without our jar', (w) => fs.writeFileSync(path.join(w.app, 'hmi/HMI/runHMI.sh'), STOCK.hmi), /does not carry our jar/],
  ];
  for (const [name, breakIt, message] of cases) {
    const w = world();
    try {
      installed(w);
      breakIt(w);
      const before = w.snapshot();
      const r = w.run(w.stage(V42, FROM), 'install.sh');
      assert.notEqual(r.status, 0, name);
      assert.match(r.stdout, message, name + '\n' + r.stdout);
      assert.deepEqual(w.snapshot(), before, name + ': nothing changed');
    } finally { w.done(); }
  }
});

test('update replaces a system file of an older package when it has the same length', { skip }, () => {
  const w = world();
  try {
    installed(w);
    const newer = { ...PATCHED, iap2: 'iap2 patched NEWER ....\n' };
    assert.equal(newer.iap2.length, PATCHED.iap2.length);
    const r = w.run(w.stage(V42, FROM, newer), 'install.sh');
    assert.equal(r.status, 0, r.stdout + r.stderr);
    assert.deepEqual(w.live(), newer);
    assert.equal(get(path.join(w.backup, 'iap2.cfg')), STOCK.iap2);
  } finally { w.done(); }
});

test('an update that was cut off is completed by the same card; meanwhile the off switch keeps all parts off', { skip }, () => {
  const w = world();
  try {
    installed(w);
    // the state a power cut leaves in the middle of the swap: mark, off switch, half of the payload new, a leftover .new, old marker
    fs.writeFileSync(path.join(w.own, '.updating'), `${V41} -> ${V42} off=ours\n`);
    fs.writeFileSync(path.join(w.persist, 'mst2-eu-off'), 'update\n');
    fs.writeFileSync(path.join(w.own, 'libmst2_eu_ipod.so'), `libmst2_eu_ipod.so of ${V42}\n`);
    fs.writeFileSync(path.join(w.own, 'libmst2_eu_launch.so.new'), 'half');
    const stage = w.stage(V42, FROM);
    const r = w.run(stage, 'install.sh');
    assert.equal(r.status, 0, r.stdout + r.stderr);
    assert.match(r.stdout, /earlier update was interrupted/);
    assert.equal(get(path.join(w.backup, 'runHMI.sh')), STOCK.hmi, 'backup untouched by a completed cut-off update');
    assert.equal(get(path.join(w.backup, 'procman_core.cfg')), STOCK.procman);
    assert.ok(w.payloadOf(V42));
    assert.ok(!fs.existsSync(path.join(w.persist, 'mst2-eu-off')));
    assert.deepEqual(fs.readdirSync(w.own).filter((f) => f === '.updating' || f.endsWith('.new')), []);
    // cut off after the marker was written: the version is already the new one, the mark is still there
    fs.writeFileSync(path.join(w.own, '.updating'), `${V41} -> ${V42} off=ours\n`);
    fs.writeFileSync(path.join(w.persist, 'mst2-eu-off'), 'update\n');
    const r2 = w.run(stage, 'install.sh');
    assert.equal(r2.status, 0, r2.stdout + r2.stderr);
    assert.ok(!fs.existsSync(path.join(w.persist, 'mst2-eu-off')) && !fs.existsSync(path.join(w.own, '.updating')));
  } finally { w.done(); }
});

test('an off switch the owner set before the update stays', { skip }, () => {
  const w = world();
  try {
    installed(w);
    fs.writeFileSync(path.join(w.persist, 'mst2-eu-off'), '');
    const r = w.run(w.stage(V42, FROM), 'install.sh');
    assert.equal(r.status, 0, r.stdout + r.stderr);
    assert.ok(fs.existsSync(path.join(w.persist, 'mst2-eu-off')));
    assert.match(r.stdout, /was there before the update; it stays/);
  } finally { w.done(); }
});

test('uninstall is universal: an older or a newer card removes an updated or a half-updated installation, nothing remains', { skip }, () => {
  for (const [name, prepare, cardVersion] of [
    ['older card after an update', (w) => assert.equal(w.run(w.stage(V42, FROM), 'install.sh').status, 0), V40],
    ['newer card on an older installation', () => {}, V42],
    ['cut-off update', (w) => { fs.writeFileSync(path.join(w.own, '.updating'), 'x'); fs.writeFileSync(path.join(w.persist, 'mst2-eu-off'), 'update\n'); fs.writeFileSync(path.join(w.own, 'mst2-eu-decoder.new'), 'half'); }, V42],
  ]) {
    const w = world();
    try {
      installed(w);
      prepare(w);
      fs.writeFileSync(path.join(w.persist, 'mst2-eu-boot.dat'), 'J1 O 00 - 5483\n');
      fs.writeFileSync(path.join(w.persist, 'mst2-eu-something-new.dat'), 'a file only a later version knows\n');
      fs.writeFileSync(path.join(w.persist, 'other-owner.dat'), 'not ours\n');
      fs.writeFileSync(path.join(w.own, 'file-of-a-later-version.bin'), 'x');
      const r = w.run(w.stage(cardVersion, ''), 'uninstall.sh');
      assert.equal(r.status, 0, name + '\n' + r.stdout + r.stderr);
      assert.deepEqual(w.live(), STOCK, name + ': the four files are the originals again');
      assert.ok(!fs.existsSync(w.own) && !fs.existsSync(w.backup), name);
      assert.deepEqual(fs.readdirSync(w.persist), ['other-owner.dat'], name + ': only foreign files stay in the persistence folder');
      assert.deepEqual(fs.readdirSync(w.app).filter((f) => f.startsWith('mst2-eu')), [], name);
    } finally { w.done(); }
  }
});

// ---- 0.5.0: a package without files of the radio ----------------------------------------------------------------------------------------------
test('0.5.0: the package holds no file of the radio, and the installed files are exact to the byte', { skip }, () => {
  const w = world();
  try {
    const stage = w.stage(V41, '');
    const names = []; const walk = (d) => { for (const e of fs.readdirSync(d, { withFileTypes: true })) { const p = path.join(d, e.name); if (e.isDirectory()) walk(p); else names.push(path.relative(stage, p)); } }; walk(stage);
    assert.deepEqual(names.filter((f) => f.startsWith('patched') || f.startsWith('stock')), []);
    // (the recipes for the way back, *.rev, hold the lines we changed in their stock wording; these stand-in files have one line each)
    for (const f of names.filter((x) => !x.endsWith('.rev'))) { const data = fs.readFileSync(path.join(stage, f)); for (const k of Object.keys(STOCK)) assert.ok(!data.includes(Buffer.from(STOCK[k])), `${f} holds the stock ${k}`); }
    const r = w.run(stage, 'install.sh');
    assert.equal(r.status, 0, r.stdout + r.stderr);
    assert.match(r.stdout, /Changed files made from the files of the radio and verified \(SHA-256\)/);
    assert.deepEqual(w.live(), PATCHED);
    assert.deepEqual(fs.readdirSync(w.ram), [], 'nothing left in RAM');
  } finally { w.done(); }
});

test('0.5.0: a radio whose file is not the stock file, a damaged recipe or a program that does not run: stop, nothing changed', { skip }, () => {
  const cases = [
    ['one byte differs in a file of the radio (same size)', (w) => { const f = path.join(w.app, 'cfg/iap2.cfg'); fs.writeFileSync(f, STOCK.iap2.replace('stock', 'stocK')); }, () => {}, /iap2\.cfg/],
    ['damaged recipe', () => {}, (stage) => { const f = path.join(stage, 'delta/procman.fwd'); const b = fs.readFileSync(f); b[b.length - 40] ^= 1; fs.writeFileSync(f, b); }, /recipe for procman_core\.cfg is damaged/],
    ['missing recipe', () => {}, (stage) => fs.rmSync(path.join(stage, 'delta/bundles.fwd')), /recipe .* is missing/],
    ['the program is damaged', () => {}, (stage) => { const f = path.join(stage, 'mst2-eu-pkgtool'); const b = fs.readFileSync(f); b[b.length - 1] ^= 1; fs.writeFileSync(f, b); }, /does not run on this radio or is damaged/],
    ['the program is no program', () => {}, (stage) => fs.writeFileSync(path.join(stage, 'mst2-eu-pkgtool'), 'not a program\n'), /does not run on this radio or is damaged/],
    ['the program is missing', () => {}, (stage) => fs.rmSync(path.join(stage, 'mst2-eu-pkgtool')), /does not run on this radio or is damaged/],
  ];
  for (const [name, radio, card, message] of cases) {
    const w = world();
    try {
      radio(w); const stage = w.stage(V41, ''); card(stage);
      const before = w.snapshot();
      const r = w.run(stage, 'install.sh');
      assert.notEqual(r.status, 0, name);
      assert.match(r.stdout, message, name);
      assert.deepEqual(w.snapshot(), before, name + ': nothing changed');
      assert.deepEqual(fs.readdirSync(w.ram), [], name + ': nothing left in RAM');
    } finally { w.done(); }
  }
});

test('0.5.0: the program runs from RAM when the card does not let it run', { skip }, () => {
  const w = world();
  try {
    const stage = w.stage(V41, '');
    fs.chmodSync(path.join(stage, 'mst2-eu-pkgtool'), 0o644);        // as on a card that gives no right to run
    const r = spawnSync('/bin/sh', [path.join(stage, 'install.sh')], { encoding: 'utf8', uid: 0, env: { PATH: process.env.PATH, APP_ROOT: w.app, ETC_DIR: w.etc, PERSIST_DIR: w.persist, SD_BACKUP_DIR: path.join(w.top, 'sd-x'), MST2_WORK: w.ram } });
    assert.equal(r.status, 0, r.stdout + r.stderr);
    assert.deepEqual(w.live(), PATCHED);
    assert.deepEqual(fs.readdirSync(w.ram), [], 'the copy in RAM is removed');
  } finally { w.done(); }
});

test('0.5.0: uninstall without any backup makes the stock files back from the changed files, checked by SHA-256', { skip }, () => {
  const w = world();
  try {
    installed(w);
    fs.rmSync(w.backup, { recursive: true });
    const stage = w.stage(V41, '');
    const r = w.run(stage, 'uninstall.sh');
    assert.equal(r.status, 0, r.stdout + r.stderr);
    assert.match(r.stdout, /made back from the changed file of the radio and verified/);
    assert.deepEqual(w.live(), STOCK);
    assert.ok(!fs.existsSync(w.own));
    assert.deepEqual(fs.readdirSync(w.ram), [], 'nothing left in RAM');
  } finally { w.done(); }
  // ... and when a changed file on the radio is not ours either: no source, stop before any change
  const v = world();
  try {
    installed(v);
    fs.rmSync(v.backup, { recursive: true });
    fs.writeFileSync(path.join(v.etc, 'procman_core.cfg'), PATCHED.procman.replace('CarPlay', 'CarPlaY'));
    const before = v.snapshot();
    const r = v.run(v.stage(V41, ''), 'uninstall.sh');
    assert.notEqual(r.status, 0);
    assert.match(r.stdout, /no valid source for procman_core\.cfg/);
    assert.deepEqual(v.snapshot(), before, 'nothing changed');
  } finally { v.done(); }
});

test('0.5.0: a backup on the radio that is not the stock file is not used (checked by SHA-256, not only by size)', { skip }, () => {
  const w = world();
  try {
    installed(w);
    fs.writeFileSync(path.join(w.backup, 'iap2.cfg'), STOCK.iap2.replace('stock', 'stocK'));      // same size, other content
    const r = w.run(w.stage(V41, ''), 'uninstall.sh');
    assert.equal(r.status, 0, r.stdout + r.stderr);
    assert.deepEqual(w.live(), STOCK, 'the stock file came from the way back, not from the wrong backup');
  } finally { w.done(); }
});

test('0.5.0: the new line starts fresh: nothing of 0.1.0 can be updated in place, inside 0.5.0 every earlier beta can', () => {
  assert.equal(updateFrom('0.5.0'), '');
  assert.equal(updateFrom('0.5.3'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11 0.5.3.12 0.5.3.13 0.5.3.14 0.5.3.15 0.5.3.16 0.5.3.17 0.5.3.18 0.5.3.19 0.5.3.20 0.5.3.21 0.5.3.22 0.5.3.23 0.5.3.24 0.5.3.25');
  assert.equal(updateFrom('0.4.9'), '');
  assert.equal(updateFrom('0.5.0-beta.1'), '');
});

test('0.5.1: work states (0.5.1.1 ...) update from the releases before them and from earlier work states, and the release takes them all', () => {
  assert.deepEqual(WORK_STATES, { '0.5.1': 13, '0.5.2': 22, '0.5.3': 25 }, 'a new work state is entered here AND in tools/build-stage.cjs, with its rehearsal');
  assert.equal(updateFrom('0.5.1.1'), '0.5.0');
  assert.equal(updateFrom('0.5.1.2'), '0.5.0 0.5.1.1');
  assert.equal(updateFrom('0.5.1.3'), '0.5.0 0.5.1.1 0.5.1.2');
  assert.equal(updateFrom('0.5.1.4'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3');
  assert.equal(updateFrom('0.5.1.5'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4');
  assert.equal(updateFrom('0.5.1.6'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5');
  assert.equal(updateFrom('0.5.1.7'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6');
  assert.equal(updateFrom('0.5.1.8'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7');
  assert.equal(updateFrom('0.5.1.9'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8');
  assert.equal(updateFrom('0.5.1.10'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9');
  assert.equal(updateFrom('0.5.1.11'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10');
  assert.equal(updateFrom('0.5.1.12'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11');
  assert.equal(updateFrom('0.5.1.13'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12');
  assert.equal(updateFrom('0.5.1'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13', 'the release names its own work states');
  assert.equal(updateFrom('0.5.1.14'), '', 'a work state nobody entered names nothing');
  assert.equal(updateFrom('0.5.2.1'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1', '0.5.2.1: the first work state after the release 0.5.1 updates from 0.5.0, every work state of 0.5.1 and 0.5.1 itself');
  assert.equal(updateFrom('0.5.2'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22');
  assert.equal(updateFrom('0.5.2.22'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21');
  assert.equal(updateFrom('0.5.2.21'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20');
  assert.equal(updateFrom('0.5.2.20'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19');
  assert.equal(updateFrom('0.5.2.19'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18');
  assert.equal(updateFrom('0.5.2.18'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17');
  assert.equal(updateFrom('0.5.2.17'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16');
  assert.equal(updateFrom('0.5.2.16'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15');
  assert.equal(updateFrom('0.5.2.15'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14');
  assert.equal(updateFrom('0.5.2.14'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13');
  assert.equal(updateFrom('0.5.2.13'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12');
  assert.equal(updateFrom('0.5.2.12'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11');
  assert.equal(updateFrom('0.5.2.11'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10');
  assert.equal(updateFrom('0.5.2.10'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9');
  assert.equal(updateFrom('0.5.2.9'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8');
  assert.equal(updateFrom('0.5.2.8'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7');
  assert.equal(updateFrom('0.5.2.7'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6');
  assert.equal(updateFrom('0.5.2.6'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5');
  assert.equal(updateFrom('0.5.2.5'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4');
  assert.equal(updateFrom('0.5.2.4'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3');
  assert.equal(updateFrom('0.5.2.3'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2');
  assert.equal(updateFrom('0.5.2.2'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1');
  assert.equal(updateFrom('0.5.2.23'), '', 'not entered yet');
  assert.equal(updateFrom('0.5.3.1'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2');
  assert.equal(updateFrom('0.5.3.2'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1');
  assert.equal(updateFrom('0.5.3.3'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2');
  assert.equal(updateFrom('0.5.3.4'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3');
  assert.equal(updateFrom('0.5.3.5'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4');
  assert.equal(updateFrom('0.5.3.6'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5');
  assert.equal(updateFrom('0.5.3.7'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6');
  assert.equal(updateFrom('0.5.3.8'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7');
  assert.equal(updateFrom('0.5.3.9'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8');
  assert.equal(updateFrom('0.5.3.10'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9');
  assert.equal(updateFrom('0.5.3.11'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10');
  assert.equal(updateFrom('0.5.3.12'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11');
  assert.equal(updateFrom('0.5.3.13'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11 0.5.3.12');
  assert.equal(updateFrom('0.5.3.14'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11 0.5.3.12 0.5.3.13');
  assert.equal(updateFrom('0.5.3.15'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11 0.5.3.12 0.5.3.13 0.5.3.14');
  assert.equal(updateFrom('0.5.3.16'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11 0.5.3.12 0.5.3.13 0.5.3.14 0.5.3.15');
  assert.equal(updateFrom('0.5.3.17'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11 0.5.3.12 0.5.3.13 0.5.3.14 0.5.3.15 0.5.3.16');
  assert.equal(updateFrom('0.5.3.18'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11 0.5.3.12 0.5.3.13 0.5.3.14 0.5.3.15 0.5.3.16 0.5.3.17');
  assert.equal(updateFrom('0.5.3.19'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11 0.5.3.12 0.5.3.13 0.5.3.14 0.5.3.15 0.5.3.16 0.5.3.17 0.5.3.18');
  assert.equal(updateFrom('0.5.3.20'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11 0.5.3.12 0.5.3.13 0.5.3.14 0.5.3.15 0.5.3.16 0.5.3.17 0.5.3.18 0.5.3.19');
  assert.equal(updateFrom('0.5.3.21'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11 0.5.3.12 0.5.3.13 0.5.3.14 0.5.3.15 0.5.3.16 0.5.3.17 0.5.3.18 0.5.3.19 0.5.3.20');
  assert.equal(updateFrom('0.5.3.22'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11 0.5.3.12 0.5.3.13 0.5.3.14 0.5.3.15 0.5.3.16 0.5.3.17 0.5.3.18 0.5.3.19 0.5.3.20 0.5.3.21');
  assert.equal(updateFrom('0.5.3.23'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11 0.5.3.12 0.5.3.13 0.5.3.14 0.5.3.15 0.5.3.16 0.5.3.17 0.5.3.18 0.5.3.19 0.5.3.20 0.5.3.21 0.5.3.22');
  assert.equal(updateFrom('0.5.3.24'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11 0.5.3.12 0.5.3.13 0.5.3.14 0.5.3.15 0.5.3.16 0.5.3.17 0.5.3.18 0.5.3.19 0.5.3.20 0.5.3.21 0.5.3.22 0.5.3.23');
  assert.equal(updateFrom('0.5.3.25'), '0.5.0 0.5.1.1 0.5.1.2 0.5.1.3 0.5.1.4 0.5.1.5 0.5.1.6 0.5.1.7 0.5.1.8 0.5.1.9 0.5.1.10 0.5.1.11 0.5.1.12 0.5.1.13 0.5.1 0.5.2.1 0.5.2.2 0.5.2.3 0.5.2.4 0.5.2.5 0.5.2.6 0.5.2.7 0.5.2.8 0.5.2.9 0.5.2.10 0.5.2.11 0.5.2.12 0.5.2.13 0.5.2.14 0.5.2.15 0.5.2.16 0.5.2.17 0.5.2.18 0.5.2.19 0.5.2.20 0.5.2.21 0.5.2.22 0.5.2 0.5.3.1 0.5.3.2 0.5.3.3 0.5.3.4 0.5.3.5 0.5.3.6 0.5.3.7 0.5.3.8 0.5.3.9 0.5.3.10 0.5.3.11 0.5.3.12 0.5.3.13 0.5.3.14 0.5.3.15 0.5.3.16 0.5.3.17 0.5.3.18 0.5.3.19 0.5.3.20 0.5.3.21 0.5.3.22 0.5.3.23 0.5.3.24');
  assert.equal(updateFrom('0.5.3.26'), '', 'not entered yet');
  assert.equal(versionOf('0.5.2', 1), '0.5.2.1');
  assert.equal(stageName('0.5.2.1'), 'MST2 CarPlay AID 0.5.2.1 work state');
  assert.equal(updateFrom('0.5.1.0'), '');
  assert.equal(updateFrom('0.5.0.1'), '', '0.5.0 had no work state');
  assert.equal(versionOf('0.5.1', 1), '0.5.1.1');
  assert.equal(versionOf('0.5.1', undefined), '0.5.1');
  assert.equal(versionOf('0.5.1', 0), '0.5.1');
  assert.equal(versionOf('0.5.1', 2), '0.5.1.2');
  assert.equal(versionOf('0.5.1', 3), '0.5.1.3');
  assert.equal(versionOf('0.5.1', 4), '0.5.1.4');
  assert.equal(versionOf('0.5.1', 5), '0.5.1.5');
  assert.equal(versionOf('0.5.1', 6), '0.5.1.6');
  assert.equal(versionOf('0.5.1', 7), '0.5.1.7');
  assert.equal(versionOf('0.5.1', 8), '0.5.1.8');
  assert.equal(versionOf('0.5.1', 9), '0.5.1.9');
  assert.equal(versionOf('0.5.1', 10), '0.5.1.10');
  assert.equal(versionOf('0.5.1', 11), '0.5.1.11');
  assert.equal(versionOf('0.5.1', 12), '0.5.1.12');
  assert.equal(versionOf('0.5.1', 13), '0.5.1.13');
  assert.throws(() => versionOf('0.5.1', 14), /WORK_STATES/);
  assert.throws(() => versionOf('0.5.1', 1.5), /workState/);
  assert.throws(() => versionOf('0.5.1', '1'), /workState/);
  assert.throws(() => versionOf('0.1.0-beta.51', 1), /workState/);
  assert.equal(stageName('0.5.1.1'), 'MST2 CarPlay AID 0.5.1.1 work state');
  assert.equal(stageName('0.5.1'), 'MST2 CarPlay AID 0.5.1 Public Beta');
  assert.equal(stageName('0.1.0-beta.51'), 'MST2 CarPlay AID 0.1.0-beta.51');
  const pkg = JSON.parse(fs.readFileSync(path.join(root, 'package.json'), 'utf8'));
  assert.doesNotThrow(() => versionOf(pkg.version, pkg.workState), 'package.json names a version this tool knows');
});

test('the backup of the stock files is never written by an update: not on success, not on a refusal, not when the card cannot take a copy', { skip }, () => {
  const install = fs.readFileSync(path.join(root, 'installer/install.sh'), 'utf8');
  const body = install.slice(install.indexOf('\ndo_update() {'), install.indexOf('\n}\n', install.indexOf('\ndo_update() {')));
  assert.ok(body.length > 2000);
  // nothing in the update writes into the backup folder: it is only read (cp FROM it, compare, read)
  for (const line of body.split('\n')) {
    if (!line.includes('$BACKUP_DIR')) continue;
    assert.doesNotMatch(line, /(>\s*"\$BACKUP_DIR|rm\s[^|]*\$BACKUP_DIR|mv\s[^|]*\$BACKUP_DIR|chmod\s[^|]*\$BACKUP_DIR|cp\s+"[^"]*"\s+"\$BACKUP_DIR)/, line.trim());
  }
  assert.match(body, /\[ "\$\(upd_backup_state\)" = "\$BK_BEFORE" \] \|\| update_stop/);
  assert.ok(body.indexOf('upd_backup_state)" = "$BK_BEFORE"') < body.indexOf('rm -f "${OFF_SWITCH:?}"'), 'the backup is compared before the parts are switched on again');
  // a fresh installation never writes over an existing backup either
  assert.match(install, /\[ ! -e "\$BACKUP_DIR" \] \|\| fail "Sicherungsordner existiert schon/);
  const w = world();
  try {
    installed(w);
    const times = () => fs.readdirSync(w.backup).sort().map((f) => { const st = fs.statSync(path.join(w.backup, f)); return `${f} ${st.size} ${st.mtimeMs} ${st.ino}`; });
    const before = times();
    // the card cannot take the copy (target exists already): the update goes on, the backup on the radio stays
    fs.mkdirSync(path.join(w.top, `sd-${w.n + 1}`));
    const r = w.run(w.stage(V42, FROM), 'install.sh');
    assert.equal(r.status, 0, r.stdout + r.stderr);
    assert.match(r.stdout, /could not be copied to the card as well/);
    assert.deepEqual(times(), before, 'same files, same size, same time, same inode: not rewritten');
    // marker without the backup: no update and no fresh installation over it
    fs.rmSync(path.join(w.own, '.installed'));
    const again = w.run(w.stage(V42, FROM), 'install.sh');
    assert.notEqual(again.status, 0);
    assert.match(again.stdout, /backup directory already exists/);
    assert.deepEqual(times(), before);
  } finally { w.done(); }
});
