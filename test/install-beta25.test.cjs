'use strict';
// beta.25, Bereich Installation: Paketpruefung vor jeder Aenderung, Kopieren ueber <Ziel>.new, Optionsdateien bei der Deinstallation,
// Jar-gegen-Quellen-Pruefung beim Stage-Bau.
// beta.25, install area: package check before any change, copying via <target>.new, option files at uninstall, jar-against-sources check of the stage build.
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const { spawnSync } = require('node:child_process');
const { stageConf, jarEntryNames, checkJarAgainstSources, checkShellScript } = require('../tools/build-stage.cjs');
const eu = require('../targets/MST2_EU_VW_P0879D.json');
const { version: PKG_VERSION } = require('../package.json');   // the version number lives in package.json only

const root = path.join(__dirname, '..');
const read = (...parts) => fs.readFileSync(path.join(root, ...parts), 'utf8');

// Ein Zip ohne Kompression, nur so viel wie das Zentralverzeichnis braucht / a stored zip, just as much as the central directory needs
function makeZip(names) {
  const locals = [], central = [];
  let offset = 0;
  for (const name of names) {
    const nameBytes = Buffer.from(name, 'utf8');
    const local = Buffer.alloc(30 + nameBytes.length);
    local.writeUInt32LE(0x04034b50, 0); local.writeUInt16LE(20, 4); local.writeUInt16LE(nameBytes.length, 26);
    nameBytes.copy(local, 30);
    const entry = Buffer.alloc(46 + nameBytes.length);
    entry.writeUInt32LE(0x02014b50, 0); entry.writeUInt16LE(20, 4); entry.writeUInt16LE(20, 6); entry.writeUInt16LE(nameBytes.length, 28);
    entry.writeUInt32LE(offset, 42); nameBytes.copy(entry, 46);
    locals.push(local); central.push(entry); offset += local.length;
  }
  const directory = Buffer.concat(central);
  const end = Buffer.alloc(22);
  end.writeUInt32LE(0x06054b50, 0); end.writeUInt16LE(names.length, 8); end.writeUInt16LE(names.length, 10);
  end.writeUInt32LE(directory.length, 12); end.writeUInt32LE(offset, 16);
  return Buffer.concat([...locals, directory, end]);
}

test('stageConf carries the package version and size plus SHA-256 of every payload file', () => {
  const payload = { IPOD: Buffer.from('aa'), AIRPLAY: Buffer.from('bbbb') };
  const conf = stageConf(eu, {}, payload, PKG_VERSION);
  assert.ok(conf.split('\n').includes(`STAGE_VERSION='${PKG_VERSION}'`), 'the version of package.json is written as STAGE_VERSION');
  assert.match(conf, /^EXPECT_PAYLOAD_IPOD='2 [0-9a-f]{64}'$/m);
  assert.match(conf, /^EXPECT_PAYLOAD_AIRPLAY='4 [0-9a-f]{64}'$/m);
  assert.doesNotMatch(conf, /[$`"\\;&|<>]/);
  assert.doesNotMatch(stageConf(eu), /STAGE_VERSION|EXPECT_PAYLOAD_/, 'without a payload and version the old shape stays');
  assert.throws(() => stageConf(eu, {}, {}, "1.0';rm"), /unsafe value/);
});

test('jarEntryNames reads the central directory and the jar must have a class for every HMI source file', () => {
  const jar = makeZip(['META-INF/MANIFEST.MF', 'mst2/eu/A.class', 'mst2/eu/sub/B.class']);
  assert.deepEqual(jarEntryNames(jar), ['META-INF/MANIFEST.MF', 'mst2/eu/A.class', 'mst2/eu/sub/B.class']);
  assert.throws(() => jarEntryNames(Buffer.from('not a zip at all, not a zip at all')), /no central directory/);
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'mst2-jar-'));
  try {
    fs.mkdirSync(path.join(dir, 'mst2', 'eu', 'sub'), { recursive: true });
    fs.writeFileSync(path.join(dir, 'mst2', 'eu', 'A.java'), '');
    fs.writeFileSync(path.join(dir, 'mst2', 'eu', 'sub', 'B.java'), '');
    assert.equal(checkJarAgainstSources(jar, dir), 3);
    fs.writeFileSync(path.join(dir, 'mst2', 'eu', 'NeueKlasse.java'), '');
    assert.throws(() => checkJarAgainstSources(jar, dir), /older than its sources, rebuild it \(hmi\/build\.sh\); no class for: mst2\/eu\/NeueKlasse\.class/);
  } finally {
    fs.rmSync(dir, { recursive: true, force: true });
  }
});

test('the real HMI sources are covered by the class names the jar check expects (every .java file maps to one .class path)', () => {
  const sources = path.join(root, 'hmi', 'src');
  const walk = (directory) => fs.readdirSync(directory, { withFileTypes: true }).flatMap((entry) => (entry.isDirectory() ? walk(path.join(directory, entry.name)) : entry.name.endsWith('.java') ? [path.join(directory, entry.name)] : []));
  const files = walk(sources);
  assert.ok(files.length > 10, 'HMI sources found');
  const jar = makeZip(files.map((file) => `${path.relative(sources, file).split(path.sep).join('/').replace(/\.java$/, '')}.class`));
  assert.equal(checkJarAgainstSources(jar, sources), files.length);
});

test('checkShellScript refuses CR characters, a missing final newline, a missing interpreter line and syntax errors', () => {
  const good = Buffer.from('#!/bin/sh\necho ok\n');
  checkShellScript('good.sh', good);
  checkShellScript('sourced.sh', Buffer.from('t_x() { :; }\n'), false);
  assert.throws(() => checkShellScript('cr.sh', Buffer.from('#!/bin/sh\r\necho ok\r\n')), /CR characters/);
  assert.throws(() => checkShellScript('noeol.sh', Buffer.from('#!/bin/sh\necho ok')), /does not end with a line ending/);
  assert.throws(() => checkShellScript('nointerp.sh', Buffer.from('echo ok\n')), /no interpreter line/);
  assert.throws(() => checkShellScript('broken.sh', Buffer.from('#!/bin/sh\nif then fi (\n')), /syntax error/);
  for (const name of ['install.sh', 'uninstall.sh']) checkShellScript(name, fs.readFileSync(path.join(root, 'installer', name)));
  checkShellScript('tools.sh', fs.readFileSync(path.join(root, 'installer', 'tools.sh')), false);
});

test('install.sh checks the whole package before the first change and copies through <target>.new with a direct fallback', () => {
  const install = read('installer', 'install.sh');
  for (const variable of ['EXPECT_PAYLOAD_IPOD', 'EXPECT_PAYLOAD_LAUNCH', 'EXPECT_PAYLOAD_GATE', 'EXPECT_PAYLOAD_AIRPLAY', 'EXPECT_PAYLOAD_JAR', 'EXPECT_PATCHED_IAP2', 'EXPECT_PATCHED_BUNDLES']) {
    assert.match(install, new RegExp(`package_pair "[^"]+" ${variable} "`), `${variable} is checked`);
  }
  // vor Sicherung, mkdir und jedem Kopieren / before the backup, the mkdir and every copy
  for (const later of ['sd_copy "$APP_ROOT/cfg/iap2.cfg" iap2.cfg', 'mkdir "$INSTALL_DIR"', 'copy_checked "$SELF_DIR/payload/libmst2_eu_ipod.so"']) {
    assert.ok(install.indexOf(later) > install.lastIndexOf('package_pair "'), `${later} comes after the package check`);
  }
  // der Kopierweg / the copy path
  const copy = install.slice(install.indexOf('copy_checked() {'), install.indexOf('remove_new_leftovers() {'));
  assert.match(copy, /cp "\$SOURCE" "\$TMP_DEST" && chmod "\$MODE" "\$TMP_DEST" && t_same "\$SOURCE" "\$TMP_DEST" && t_mv "\$TMP_DEST" "\$DESTINATION" && t_same "\$SOURCE" "\$DESTINATION"/);
  assert.match(copy, /cp "\$SOURCE" "\$DESTINATION" \|\| return 1/, 'direct fallback');
  assert.match(install, /for _lf in \$LIVE_FILES; do[\s\S]*?rm -f "\$\{_lf:\?\}\.new"/);
  assert.match(install, /rollback\(\) \{[\s\S]*?remove_new_leftovers[\s\S]*?t_rmdir "\$INSTALL_DIR"/);
  assert.match(install, /MountPathSync "\$PERSIST_DIR"/);
  assert.match(install, /STAGE_VERSION/);
  assert.doesNotMatch(install, /rm\s+-rf/);
  // alle vier Dateien des Radios stehen in der Liste der Aufraeumreste / all four live files are in the cleanup list
  assert.match(install, /LIVE_FILES="\$APP_ROOT\/cfg\/iap2\.cfg \$APP_ROOT\/hmi\/HMI\/runHMI\.sh \$APP_ROOT\/hmi\/HMI\/config\/bundles\.properties \$ETC_DIR\/procman_core\.cfg"/);
});

test('every shipped payload file has an expectation row in stage.conf and a check in install.sh', () => {
  const install = read('installer', 'install.sh');
  const build = read('tools', 'build-stage.cjs');
  const names = [...install.matchAll(/^package_pair "\$SELF_DIR\/payload\/([^"]+)" (EXPECT_PAYLOAD_[A-Z]+) /gm)];
  assert.equal(names.length, 5);
  for (const [, file, variable] of names) {
    assert.ok(install.includes(`copy_checked "$SELF_DIR/payload/${file}"`), `${file} is copied`);
    assert.match(build, new RegExp(`${variable.replace('EXPECT_PAYLOAD_', '')}: `), `${variable} is produced by build-stage.cjs`);
  }
});

test('uninstall.sh removes the option files of the owner and everything else in the own folder, with a copy on the card first', () => {
  const uninstall = read('installer', 'uninstall.sh');
  const native = read('native', 'delphi-qnx', 'src', 'airplay_hook.c');
  // jede vom nativen Teil gelesene Optionsdatei steht in der Liste / every option file the native part reads is in the list
  const listed0 = uninstall.match(/^OPTION_FILES="([^"]+)"$/m)[1].split(' ');
  const read_names = [...native.matchAll(/read_option\("([a-z.]+)"/g)].map((m) => m[1]);
  assert.ok(read_names.length >= 3, 'option files found in the native part');
  assert.ok(listed0.includes('layout.mode'), '0.5.3.22: not read any more, but versions up to 0.5.3.21 wrote it, so the uninstall still removes it');
  const listed = uninstall.match(/^OPTION_FILES="([^"]+)"$/m)[1].split(' ');
  assert.ok(listed.includes('speedlimit.mode'), '0.5.2.9: not read any more, but versions up to 0.5.2.8 wrote it, so the uninstall still removes it');
  for (const name of new Set(read_names)) assert.ok(listed.includes(name), `${name} is removed by the uninstall`);
  assert.match(uninstall, /Weitere Datei im eigenen Ordner entfernt/);
  assert.match(uninstall, /eigener-ordner/);
  assert.match(uninstall, /MountPathSync "\$PERSIST_DIR"/);
  assert.match(uninstall, /remove_new_leftovers/);
  assert.match(uninstall, /"\$AP_LOG_OLD" "\$PERSIST_DIR\/mst2-eu-off" "\$PERSIST_DIR\/mst2-eu-drive\.log" "\$PERSIST_DIR\/mst2-eu-drive\.log\.1" "\$PERSIST_DIR\/mst2-eu-drive\.log\.tmp"; do[\s\S]*"\$AP_LOG_OLD" "\$PERSIST_DIR\/mst2-eu-off" "\$PERSIST_DIR\/mst2-eu-drive\.log" "\$PERSIST_DIR\/mst2-eu-drive\.log\.1" "\$PERSIST_DIR\/mst2-eu-drive\.log\.tmp"; do/, 'the persistent kill file and the record of the last drives are removed and checked at the end');
  assert.doesNotMatch(uninstall, /rm\s+-rf/);
});

// beta.40: zwei Softwarestaende mit gleich grossen Dateien / two software trains with files of the same size
test('stageConf names the interface version of the prepared runHMI.sh and refuses variants that disagree', () => {
  const hmi = (v) => Buffer.from(`#!/bin/sh\n# x\nVERSION=${v}\nBOOTCLASSPATH="a"\n`, 'latin1');
  assert.match(stageConf(eu, { HMI_STOCK: hmi('H29.319.115'), HMI_NAVIGNORE: hmi('H29.319.115'), IAP2: Buffer.from('x') }), /^EXPECT_HMI_VERSION='H29\.319\.115'$/m);
  assert.match(stageConf(eu, { HMI_STOCK: hmi('H29.319.120') }), /^EXPECT_HMI_VERSION='H29\.319\.120'$/m);
  assert.throws(() => stageConf(eu, { HMI_STOCK: hmi('H29.319.115'), HMI_NAVIGNORE: hmi('H29.319.120') }), /VERSION=/);
  assert.throws(() => stageConf(eu, { HMI_STOCK: Buffer.from('#!/bin/sh\nnothing\n') }), /VERSION=/);
  assert.throws(() => stageConf(eu, { HMI_STOCK: Buffer.from('VERSION=A\nVERSION=B\n') }), /VERSION=/);
  assert.doesNotMatch(stageConf(eu), /EXPECT_HMI_VERSION/, 'without prepared files the old shape stays');
});

test('install.sh refuses a radio whose runHMI.sh names another interface version, using the shell only', () => {
  const install = read('installer', 'install.sh');
  // the check of the install path starts a line (beta.42: the update path has the same check, indented, on the saved file)
  const start = install.indexOf('\nif [ -n "${EXPECT_HMI_VERSION:-}" ]; then') + 1;
  const end = install.indexOf('\nfi\n', start);
  assert.ok(start > 0 && end > start, 'the version check is in install.sh');
  assert.ok(start < install.indexOf('# CRC-Vertrag:'), 'the version check comes before the size comparison with the radio');
  const block = install.slice(start, end + 4);
  assert.doesNotMatch(block, /\b(grep|sed|awk|cat|head|cmp|sha256sum)\b/, 'no helper program in the version check');
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'mst2-hmiver-'));
  try {
    const run = (content, expect) => {
      fs.writeFileSync(path.join(dir, 'runHMI.sh'), content);
      const script = `fail() { echo "FAIL: $2"; exit 1; }\nTARGET_TRAIN=T\nHMI_LIVE='${path.join(dir, 'runHMI.sh')}'\nEXPECT_HMI_VERSION='${expect}'\n${block}\necho PASSED\n`;
      return spawnSync('/bin/sh', ['-c', script], { env: { PATH: '' }, encoding: 'utf8' });
    };
    const body = (v) => `#!/bin/sh\n\n# comment\nVERSION=${v}\nBOOTCLASSPATH="x"\n`;
    assert.match(run(body('H29.319.115'), 'H29.319.115').stdout, /PASSED/);
    let r = run(body('H29.319.120'), 'H29.319.115');
    assert.equal(r.status, 1); assert.match(r.stdout, /another software version/);
    r = run(body('H29.319.1150'), 'H29.319.115');
    assert.equal(r.status, 1, 'a longer version text is not accepted');
    r = run('#!/bin/sh\n', 'H29.319.115');
    assert.equal(r.status, 1, 'a cut-off runHMI.sh is refused');
    r = run(`${'\n'.repeat(45)}VERSION=H29.319.115\n`, 'H29.319.115');
    assert.equal(r.status, 1, 'only the first 40 lines count');
    assert.match(run(body('H29.319.120'), '').stdout, /PASSED/, 'a stage.conf without the row behaves as before');
  } finally { fs.rmSync(dir, { recursive: true, force: true }); }
});
