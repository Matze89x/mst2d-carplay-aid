#!/usr/bin/env node
'use strict';
// Baut das installierbare Stage-Verzeichnis fuer EIN Ziel (targets/*.json). Alle Eingaben werden gegen die
// Pruefsummen des Ziels geprueft; bei der kleinsten Abweichung wird nichts gebaut.
// Builds the installable stage directory for ONE target (targets/*.json). Every input is checked against
// the target's fingerprints; on the slightest mismatch nothing is built.
//
// Aufruf / Usage:
//   node tools/build-stage.cjs <target.json> <apps.tmp> <STDF.bin> <native-build-dir> <HMI-jar> <empty-output-dir> [<NavIgnore-runHMI.sh>] [--start-path=bildtest|kette]
//
// Startpfad / start path (Bau-Variante der drei Startdateien / build variant of the startup files):
//   bildtest (nur auf ausdruecklichen Wunsch, seit 0.5.1.4 kein Rueckfall mehr / only when asked for by name, no fallback any more since 0.5.1.4):
//                    Karte OHNE Werks-Pfeile / map WITHOUT factory arrows. MediaHandler in procman_core.cfg bleibt wie im Original (kein LD_PRELOAD, keine iPod-/launch-Bibliothek);
//                    iap2.cfg = Original mit genau einer Aenderung ([nowplaying] enable=yes, Original: no), KEIN [ident]-Abschnitt.
//                    Nur NavigationServer (Video) und CarPlay (AirPlay) bekommen ihre Bibliothek (LD_PRELOAD).
//                    MediaHandler stays as in the original (no LD_PRELOAD, no iPod/launch library); iap2.cfg = original with exactly one
//                    change ([nowplaying] enable=yes, original: no), NO [ident] section. Only NavigationServer (video) and CarPlay (AirPlay) get their library.
//   kette (Standard, auch von den Zielen gesetzt, noetig fuer die Werks-Pfeile / the standard, also set by the targets, needed for the factory arrows):
//                    launch-Bibliothek auf MediaHandler, [ident] 0x5200/0x5203 in iap2.cfg / launch library on MediaHandler, [ident] in iap2.cfg (iPod chain).
// Waehlbar ueber --start-path=..., die Umgebungsvariable MST2_STAGE_STARTPATH oder "stage.startPath" im Ziel (in dieser Reihenfolge).
// Selectable by --start-path=..., the environment variable MST2_STAGE_STARTPATH or "stage.startPath" in the target (in this order).

const crypto = require('node:crypto');
const fs = require('node:fs');
const path = require('node:path');
const childProcess = require('node:child_process');
const { rewriteIap2Config } = require('./build-iap2-config.cjs');
const { neutralize, crc32, comparableLines } = require('./crc-neutral.cjs');
const { makeDelta } = require('./delta.cjs');

const INSTALL = '/extbin/apps/mst2-eu-carplay-maps';
const INPUTS = {
  iap2: 'cfg/iap2.cfg',
  hmi: 'hmi/HMI/runHMI.sh',
  bundles: 'hmi/HMI/config/bundles.properties',
  mediaHandler: 'bin/MediaHandler',
  ipod: 'usr/bin/mm-ipod',
  navigationServer: 'bin/NavigationServer',
};
const JAR = `${INSTALL}/mst2-eu-rgi-hmi.jar`;
const START_PATHS = ['bildtest', 'kette'];
const DEFAULT_START_PATH = 'kette';   // 0.5.1.4: was 'bildtest'. A target file without "stage.startPath" gave a package without the factory arrows, the fault of the early versions.
                                        // 'bildtest' is only built when somebody asks for it by name.

function sha256(data) { return crypto.createHash('sha256').update(data).digest('hex'); }
function validateArmElf(data, name) {
  if (data.length < 52 || data[0] !== 0x7f || data.subarray(1, 4).toString('ascii') !== 'ELF' ||
      data[4] !== 1 || data[5] !== 1 || data.readUInt16LE(16) !== 3 || data.readUInt16LE(18) !== 40) {
    throw new Error(`${name} is not an ELF32 little-endian ARM shared object`);
  }
}
function validateJar(data) {
  if (data.length < 22 || data.readUInt32LE(0) !== 0x04034b50 || !data.includes(Buffer.from('mst2/eu/cluster/Activator.class'))) {
    throw new Error('HMI jar does not contain the route-guidance bundle activator');
  }
}
// Namen der Eintraege eines Jars (Zentralverzeichnis, ohne Entpacken) / names of the entries of a jar (central directory, without unpacking)
function jarEntryNames(data) {
  let eocd = -1;
  for (let i = data.length - 22; i >= Math.max(0, data.length - 22 - 65535); i -= 1) {
    if (data.readUInt32LE(i) === 0x06054b50) { eocd = i; break; }
  }
  if (eocd < 0) throw new Error('HMI jar has no central directory');
  const count = data.readUInt16LE(eocd + 10);
  let p = data.readUInt32LE(eocd + 16);
  const names = [];
  for (let n = 0; n < count; n += 1) {
    if (p + 46 > data.length || data.readUInt32LE(p) !== 0x02014b50) throw new Error('HMI jar has a damaged central directory');
    const nameLength = data.readUInt16LE(p + 28), extraLength = data.readUInt16LE(p + 30), commentLength = data.readUInt16LE(p + 32);
    names.push(data.subarray(p + 46, p + 46 + nameLength).toString('utf8'));
    p += 46 + nameLength + extraLength + commentLength;
  }
  return names;
}
function javaFiles(directory) {
  const found = [];
  for (const entry of fs.readdirSync(directory, { withFileTypes: true })) {
    const full = path.join(directory, entry.name);
    if (entry.isDirectory()) found.push(...javaFiles(full));
    else if (entry.name.endsWith('.java')) found.push(full);
  }
  return found;
}
// Jede Quelldatei des HMI-Teils muss ihre Klasse im Jar haben: ein Jar, das aelter ist als die Quellen (vergessen neu zu bauen), wird NICHT eingepackt.
// Every source file of the HMI part must have its class in the jar: a jar that is older than the sources (rebuild forgotten) is NOT packaged.
function checkJarAgainstSources(jar, sourceRoot) {
  const have = new Set(jarEntryNames(jar));
  const missing = [];
  for (const file of javaFiles(sourceRoot)) {
    const cls = `${path.relative(sourceRoot, file).split(path.sep).join('/').replace(/\.java$/, '')}.class`;
    if (!have.has(cls)) missing.push(cls);
  }
  if (missing.length) {
    throw new Error(`the HMI jar is older than its sources, rebuild it (hmi/build.sh); no class for: ${missing.sort().join(', ')}`);
  }
  return have.size;
}
// Die vier nativen Teile sind aelter als der neueste Quelltext? Nur eine Warnung (Dateizeiten sind nach einem Kopieren nicht verlaesslich).
// Are the four native parts older than the newest source text? A warning only (file times are not reliable after a copy).
function nativeStaleness(nativeDir, files, roots) {
  const newest = { time: 0, file: '' };
  const walk = (directory) => {
    if (!fs.existsSync(directory)) return;
    for (const entry of fs.readdirSync(directory, { withFileTypes: true })) {
      const full = path.join(directory, entry.name);
      if (entry.isDirectory()) { walk(full); continue; }
      if (!/\.(c|h)$/.test(entry.name)) continue;
      const time = fs.statSync(full).mtimeMs;
      if (time > newest.time) { newest.time = time; newest.file = full; }
    }
  };
  roots.forEach(walk);
  const warnings = [];
  for (const name of files) {
    if (fs.statSync(path.join(nativeDir, name)).mtimeMs + 1000 < newest.time) {
      warnings.push(`${name} is older than the newest native source (${path.relative(path.join(__dirname, '..'), newest.file)}): rebuild it if the sources changed`);
    }
  }
  return warnings;
}
// Ein Shell-Skript des Pakets: nur LF, endet mit Zeilenende, Interpreterzeile (ausser dem eingelesenen tools.sh), Syntax in Ordnung (sh -n), falls sh da ist
// a shell script of the package: LF only, ends with a newline, interpreter line (except the sourced tools.sh), syntax ok (sh -n) when sh is there
function checkShellScript(name, data, executable = true) {
  if (data.includes(13)) throw new Error(`${name} has CR characters (it must have LF line endings)`);
  if (data.length === 0 || data[data.length - 1] !== 10) throw new Error(`${name} does not end with a line ending`);
  if (executable && !data.subarray(0, 2).equals(Buffer.from('#!'))) throw new Error(`${name} has no interpreter line`);
  const probe = childProcess.spawnSync('sh', ['-n'], { input: data });
  if (!probe.error && probe.status !== 0) throw new Error(`${name} has a shell syntax error: ${String(probe.stderr).trim()}`);
}
// 0.5.1: work states. Between two releases `main` carries the coming version with a fourth number: 0.5.1.1, 0.5.1.2 ... (owner's naming). package.json
// holds the coming release in "version" and the number of the work state in "workState"; the release itself has no "workState". A work state is
// never offered as a download. WORK_STATES names the highest work state each release had, so that the release and every later version can name
// them in UPDATE_FROM: a radio that carries a work state built from `main` is updated in place like any other.
const WORK_STATES = { '0.5.1': 13, '0.5.2': 22, '0.5.3': 23 };
function versionOf(version, workState) {
  if (!/^[0-9A-Za-z.-]+$/.test(String(version))) throw new Error('package.json has no usable version');
  if (workState === undefined || workState === null || workState === 0) return version;
  if (!Number.isInteger(workState) || workState < 1 || !/^\d+\.\d+\.\d+$/.test(String(version))) throw new Error('package.json: workState must be a whole number from 1 on, next to a plain version');
  if (workState > (WORK_STATES[version] || 0)) throw new Error(`package.json: work state ${workState} of ${version} is not named in WORK_STATES (tools/build-stage.cjs)`);
  return `${version}.${workState}`;
}
function packageVersion() {
  const pkg = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'package.json'), 'utf8'));
  return versionOf(pkg.version, pkg.workState);
}

function expected(target, relative) {
  const suffix = `extbin/apps.tmp/${relative}`;
  return target.requiredEntries.find((entry) => entry.path === suffix);
}
function checkedRead(target, root, relative) {
  const data = fs.readFileSync(path.join(root, ...relative.split('/')));
  const want = expected(target, relative);
  if (!want || data.length !== want.bytes || sha256(data) !== want.sha256) {
    throw new Error(`${relative} is not the exact stock input of ${target.release}`);
  }
  return data;
}
function checkedProcman(target, stdfPath) {
  const stdf = fs.readFileSync(stdfPath), want = target.systemImages.stdf;
  if (stdf.length !== want.bytes || sha256(stdf) !== want.sha256) throw new Error(`STDF.bin is not the exact stock system image of ${target.release}`);
  const marker = Buffer.from('##  core managers\n'), file = want.procmanCore, matches = [];
  let start = 0;
  while ((start = stdf.indexOf(marker, start)) >= 0) {
    const end = stdf.indexOf(0xff, start); if (end < 0) break;
    const candidate = stdf.subarray(start, end);
    if (candidate.length === file.bytes && sha256(candidate) === file.sha256) matches.push(candidate);
    start += marker.length;
  }
  if (matches.length !== 1) throw new Error('exact procman_core.cfg is missing or ambiguous');
  return matches[0];
}

// Haengt das HMI-Jar an die Basis-Zuweisung des Boot-Klassenpfads an. Weitere Zuweisungen, die die Variable
// nur erweitern (z. B. Community-Patches wie "BOOTCLASSPATH=\"$BOOTCLASSPATH -Xbootclasspath/p:...\""), bleiben erhalten.
// Appends the HMI jar to the base boot class path assignment. Further assignments that only extend the
// variable (community patches) are preserved.
function patchHmi(text) {
  const base = text.match(/^BOOTCLASSPATH="(\/[^"]+)"$/gm);
  if (!base || base.length !== 1) throw new Error('unrecognized runHMI.sh boot class path');
  for (const line of text.split('\n')) {
    if (/^BOOTCLASSPATH=/.test(line) && !line.startsWith('BOOTCLASSPATH="/') && !line.startsWith('BOOTCLASSPATH="$BOOTCLASSPATH ')) {
      throw new Error('unrecognized runHMI.sh boot class path');
    }
  }
  const match = base[0].match(/^BOOTCLASSPATH="([^"]+)"$/);
  if (match[1].split(':').includes(JAR)) throw new Error('runHMI.sh is already patched');
  return text.replace(base[0], `BOOTCLASSPATH="${match[1]}:${JAR}"`);
}
function patchBundles(text) {
  const late = /^Bundle\.Startup\.Lateload = ([0-9,]+)$/m;
  const match = text.match(late);
  if (!match || /^Bundle\.Name\.98/m.test(text)) throw new Error('unrecognized or already patched bundles.properties');
  const output = text.replace(late, `${match[0]},98`);
  return `${output.replace(/\s*$/, '')}\n\n# MST2 EU route-guidance bridge\nBundle.Name.98 = MST2EURGI\nBundle.Activator.98 = mst2.eu.cluster.Activator\n`;
}
const PROCMAN_MEDIA = ' -f  MediaHandler           -n"mediahandler"             -l20 -x10 -p12 -c0         -a"-c../cfg/MHConfig.cfg"';
function checkStartPath(startPath) {
  if (!START_PATHS.includes(startPath)) throw new Error(`unknown start path "${startPath}" (known: ${START_PATHS.join(', ')})`);
  return startPath;
}
// Waehlt den Startpfad: Aufrufer > Umgebung > Ziel > Standard / chooses the start path: caller > environment > target > default
function chooseStartPath(target, requested) {
  const value = requested || process.env.MST2_STAGE_STARTPATH || (target && target.stage && target.stage.startPath) || DEFAULT_START_PATH;
  return checkStartPath(value);
}
// startPath 'bildtest': die MediaHandler-Zeile bleibt UNVERAENDERT (Original), nur NavigationServer und CarPlay bekommen ihre Bibliothek.
// startPath 'kette': zusaetzlich die launch-Bibliothek auf MediaHandler (iPod-Kette).
// 'bildtest': the MediaHandler line stays UNCHANGED (original), only NavigationServer and CarPlay get their library. 'kette': the launch library on MediaHandler as well (iPod chain).
function patchProcman(text, startPath = DEFAULT_START_PATH) {
  checkStartPath(startPath);
  const media = PROCMAN_MEDIA;
  const nav = ' -f  NavigationServer       -n"navigationserver"         -l99  -x5   -r               -c6 -a"-fcfg" -a"../cfg/NAV/v0/NC/Delphi/NavServer.cfg"';
  const carplay15 = ' -f  CarPlay                -n"carplay"                  -l20 -x10 -r   -c15';
  if (text.split(media).length !== 2 || text.split(nav).length !== 2 || text.split(carplay15).length !== 2) {
    throw new Error('unrecognized or already patched procman_core.cfg');
  }
  const mediaReplacement = ` -f  env                    -n"mediahandler"             -l20 -x10 -p12 -c0         -a"LD_PRELOAD=${INSTALL}/libmst2_eu_launch.so" -a"MediaHandler" -a"-c../cfg/MHConfig.cfg"`;
  const navReplacement = ` -f  env                    -n"navigationserver"         -l99  -x5   -r               -c6 -a"LD_PRELOAD=${INSTALL}/libmst2_eu_video_gate.so" -a"NavigationServer" -a"-fcfg" -a"../cfg/NAV/v0/NC/Delphi/NavServer.cfg"`;
  const carplay15Replacement = ` -f  env                    -n"carplay"                  -l20 -x10 -r   -c15 -a"LD_PRELOAD=${INSTALL}/libmst2_eu_airplay.so" -a"CarPlay"`;
  const patched = text.replace(nav, navReplacement).replace(carplay15, carplay15Replacement);
  return startPath === 'kette' ? patched.replace(media, mediaReplacement) : patched;
}
// iap2.cfg fuer den Startpfad 'bildtest': das Original mit GENAU einer Aenderung, [nowplaying] enable=no -> enable=yes; kein [ident]-Abschnitt.
// Keine CRC-Kette ueber diese Datei (nur procman_core.cfg und runHMI.sh); die Laenge waechst um 1 Byte ("no" -> "yes").
// iap2.cfg for the start path 'bildtest': the original with EXACTLY one change, [nowplaying] enable=no -> enable=yes; no [ident] section.
// No CRC chain runs over this file (only procman_core.cfg and runHMI.sh); the length grows by 1 byte.
function patchIap2Bildtest(text) {
  if (typeof text !== 'string' || text.includes('\0')) throw new Error('invalid iAP2 configuration input');
  const lines = text.split('\n');
  if (lines.some((line) => /^\s*\[ident\]/i.test(line))) throw new Error('iap2.cfg already has an [ident] section (not the stock file)');
  return nowPlayingOn(text);
}
// [nowplaying] enable=no -> enable=yes, sonst nichts. Der iAP2-Treiber des Radios fuehrt dann das Objekt /pps/iap2/nowplaying (Titel, Interpret, Album).
// [nowplaying] enable=no -> enable=yes and nothing else. The radio's iAP2 driver then keeps the object /pps/iap2/nowplaying (title, artist, album).
function nowPlayingOn(text) {
  if (typeof text !== 'string' || text.includes('\0')) throw new Error('invalid iAP2 configuration input');
  const lines = text.split('\n');
  const sections = lines.map((line, index) => ({ line, index })).filter((entry) => /^\s*\[[^\]]+\]/.test(entry.line));
  const now = sections.filter((entry) => /^\s*\[nowplaying\]\s*(?:[;#].*)?\r?$/i.test(entry.line));
  if (now.length !== 1) throw new Error('iap2.cfg: expected exactly one [nowplaying] section');
  const next = sections.find((entry) => entry.index > now[0].index);
  const end = next ? next.index : lines.length;
  const hits = [];
  for (let i = now[0].index + 1; i < end; i += 1) if (/^\s*enable\s*=/i.test(lines[i])) hits.push(i);
  if (hits.length !== 1) throw new Error('iap2.cfg: expected exactly one enable= line in [nowplaying]');
  const match = lines[hits[0]].match(/^(\s*enable\s*=\s*)no(\s*)$/i);
  if (!match) throw new Error('iap2.cfg: [nowplaying] enable is not "no" (not the stock file)');
  lines[hits[0]] = `${match[1]}yes${match[2]}`;
  return lines.join('\n');
}
function patchIap2(text, startPath = DEFAULT_START_PATH) {
  // kette (ab beta.30): [ident]-Abschnitt UND [nowplaying] enable=yes / kette (from beta.30): [ident] section AND [nowplaying] enable=yes
  return checkStartPath(startPath) === 'kette' ? nowPlayingOn(rewriteIap2Config(text)) : patchIap2Bildtest(text);
}
// Pruefung der fertigen procman_core.cfg gegen den Startpfad (nach der CRC-Neutralisierung) / check the finished procman_core.cfg against the start path (after CRC neutralisation)
function checkProcmanStartPath(finished, original, startPath) {
  const text = finished.toString('latin1');
  const lines = comparableLines(text, 'procman');
  const stockMedia = comparableLines(PROCMAN_MEDIA, 'procman')[0];
  const hasMediaStock = lines.includes(stockMedia);
  const hasLaunch = text.includes('libmst2_eu_launch');
  if (startPath === 'bildtest' && (hasLaunch || !hasMediaStock || /libmst2_eu_ipod/.test(text))) throw new Error('start path bildtest: the MediaHandler line is not the stock line');
  if (startPath === 'kette' && (!hasLaunch || hasMediaStock)) throw new Error('start path kette: the MediaHandler line carries no launch library');
  if (!text.includes('libmst2_eu_video_gate') || !text.includes('libmst2_eu_airplay')) throw new Error('the navigation server or carplay line carries no library');
  // alle Zeilen ausser den geaenderten gleich dem Original / every line except the changed ones equals the original
  const before = new Set(comparableLines(original.toString('latin1'), 'procman'));
  const changed = lines.filter((line) => !before.has(line));
  if (changed.length !== (startPath === 'kette' ? 3 : 2)) throw new Error(`start path ${startPath}: unexpected number of changed procman lines (${changed.length})`);
}

// Erwartungswerte fuer den Installer als Shell-Datei. Nur Ziffern, Hexzeichen und Bezeichner, daher sicher.
// Expected values for the installer as a shell file. Digits, hex and identifiers only, hence safe.
// Die Zeile VERSION=... aus den ersten 40 Zeilen einer runHMI.sh (genau eine, sonst '') / the VERSION=... line of the first 40 lines of a runHMI.sh
function hmiVersionOf(data) {
  const found = data.toString('latin1').split('\n').slice(0, 40).filter((l) => /^VERSION=[A-Za-z0-9.]+$/.test(l));
  return found.length === 1 ? found[0].slice('VERSION='.length) : '';
}

// beta.42: the versions an installed package can be updated from in place (install.sh, do_update). The first one is beta.41 (owner's decision:
// older installations are uninstalled once and installed anew). Every jump in this list is rehearsed before a release.
// 0.5.0 "Public Beta": a new line with plain numbers (0.5.0, 0.5.1, 0.5.2 ...; 0.5.0 is kept for the later release). The package holds no file
// of the radio any more and is installed in another way, so nothing older can be updated in place: an installation of 0.1.0-beta.x is uninstalled
// first (owner's decision). Inside one line (same first two numbers, from 0.5 on) every earlier version can be updated: 0.5.3 names 0.5.0 0.5.1 0.5.2.
const UPDATE_FIRST_BETA = 41;
function updateFrom(version) {
  const list = [];
  const p = /^(\d+)\.(\d+)\.(\d+)(?:\.(\d+))?$/.exec(String(version));
  if (p) {
    if (Number(p[1]) === 0 && Number(p[2]) < 5) return '';
    // every earlier release of the line, each after its own work states; then the earlier work states of this very version (all of them for the release)
    const states = (release, below) => { for (let w = 1; w < below; w += 1) list.push(`${release}.${w}`); };
    for (let n = 0; n < Number(p[3]); n += 1) {
      const release = `${p[1]}.${p[2]}.${n}`;
      states(release, (WORK_STATES[release] || 0) + 1);
      list.push(release);
    }
    const own = `${p[1]}.${p[2]}.${p[3]}`;
    if (p[4] !== undefined && (Number(p[4]) < 1 || Number(p[4]) > (WORK_STATES[own] || 0))) return '';
    states(own, p[4] !== undefined ? Number(p[4]) : (WORK_STATES[own] || 0) + 1);
    return list.join(' ');
  }
  const m = /^(0\.1\.0-beta\.)(\d+)$/.exec(String(version));
  if (!m) return '';
  for (let n = UPDATE_FIRST_BETA; n < Number(m[2]); n += 1) list.push(m[1] + n);
  return list.join(' ');
}

// the name shown by the installer: plain numbers are the Public Beta line
function stageName(version) {
  return 'MST2 CarPlay AID ' + version + (/^0\.\d+\.\d+$/.test(String(version)) ? ' Public Beta' : /^0\.\d+\.\d+\.\d+$/.test(String(version)) ? ' work state' : '');
}

function stageConf(target, patched = {}, payload = {}, version = '', startPath = '', tool = null) {
  const line = (name, value) => {
    if (!/^[A-Za-z0-9_. -]+$/.test(String(value))) throw new Error(`unsafe value for ${name}`);
    return `${name}='${value}'`;
  };
  const pair = (e) => `${e.bytes} ${e.sha256}`;
  const rows = [
    '# erzeugt von tools/build-stage.cjs - nicht von Hand aendern / generated by tools/build-stage.cjs - do not edit',
    line('TARGET_ID', target.id),
    line('TARGET_TRAIN', target.release),
    line('TARGET_MU', target.muVersion),
    ...(version ? [line('STAGE_VERSION', version), line('STAGE_NAME', stageName(version))] : []),
    ...(version && updateFrom(version) ? [line('UPDATE_FROM', updateFrom(version))] : []),
    ...(startPath ? [line('STARTPATH', startPath)] : []),
    line('EXPECT_IAP2', pair(expected(target, INPUTS.iap2))),
    line('EXPECT_BUNDLES', pair(expected(target, INPUTS.bundles))),
    line('EXPECT_PROCMAN', pair(target.systemImages.stdf.procmanCore)),
    line('EXPECT_HMI_STOCK', pair(expected(target, INPUTS.hmi))),
  ];
  const variants = (target.knownVariants || {})[INPUTS.hmi] || [];
  for (const v of variants) rows.push(line(`EXPECT_HMI_${v.name.toUpperCase()}`, pair(v)));
  rows.push(line('HMI_VARIANTS', ['STOCK', ...variants.map((v) => v.name.toUpperCase())].join(' ')));
  // beta.40: Stand der Oberflaeche als Klartext (Zeile VERSION=... in runHMI.sh). Zwei Softwarestaende koennen Dateien GLEICHER Groesse haben
  // (P0879D und P0883D: runHMI.sh, procman_core.cfg, iap2.cfg, bundles.properties). Ein Radio ohne sha256sum prueft nur Groessen und wuerde das
  // Paket des anderen Stands annehmen. Diese Zeile liest install.sh ohne jedes Hilfsprogramm.
  // beta.40: interface version as plain text (line VERSION=... in runHMI.sh). Two software trains can have files of the SAME size; a radio
  // without sha256sum checks sizes only and would accept the package of the other train. install.sh reads this line without any helper program.
  const hmiVersions = Object.entries(patched).filter(([name]) => name.startsWith('HMI_')).map(([, data]) => hmiVersionOf(data));
  if (hmiVersions.length) {
    if (!hmiVersions[0] || hmiVersions.some((v) => v !== hmiVersions[0])) throw new Error('runHMI.sh: no single VERSION= line in the first 40 lines of every prepared variant');
    rows.push(line('EXPECT_HMI_VERSION', hmiVersions[0]));
  }
  // Vorbereitete, CRC-neutrale Dateien (Groesse = Groesse des Originals): fuer die Pruefung auf dem Radio
  // prepared CRC-neutral files (size = size of the original): for the check on the radio
  for (const [name, data] of Object.entries(patched)) rows.push(line(`EXPECT_PATCHED_${name}`, `${data.length} ${sha256(data)}`));
  const preparedVariants = Object.keys(patched).filter((n) => n.startsWith('HMI_')).map((n) => n.slice(4));
  if (preparedVariants.length) rows.push(line('HMI_PATCHED_VARIANTS', preparedVariants.join(' ')));
  // Groesse und SHA-256 aller mitgelieferten Nutzlast-Dateien: install.sh prueft sie VOR jeder Aenderung (halb kopierte oder beschaedigte Karte)
  // size and SHA-256 of every shipped payload file: install.sh checks them BEFORE any change (half-copied or damaged card)
  for (const [name, data] of Object.entries(payload)) rows.push(line(`EXPECT_PAYLOAD_${name}`, `${data.length} ${sha256(data)}`));
  if (tool) rows.push(line('EXPECT_TOOL', `${tool.length} ${sha256(tool)}`));
  return `${rows.join('\n')}\n`;
}

function mkdir(directory) { fs.mkdirSync(directory, { recursive: true }); }
function write(root, relative, data, mode = 0o644) {
  const output = path.join(root, ...relative.split('/'));
  mkdir(path.dirname(output)); fs.writeFileSync(output, data, { flag: 'wx', mode });
  return output;
}

function build({ target, firmwareRoot, stdf, nativeDir, hmiJar, output, navignoreHmi, startPath: requestedStartPath, warn = (text) => process.stderr.write(`WARNING: ${text}\n`) }) {
  if (fs.existsSync(output)) throw new Error(`refusing to overwrite ${output}`);
  const startPath = chooseStartPath(target, requestedStartPath);
  for (const relative of Object.values(INPUTS)) checkedRead(target, firmwareRoot, relative);
  const binaries = ['libmst2_eu_ipod.so', 'libmst2_eu_launch.so', 'libmst2_eu_video_gate.so', 'libmst2_eu_airplay.so'];
  const native = {};
  for (const name of binaries) {
    const file = path.join(nativeDir, name);
    if (!fs.statSync(file).isFile()) throw new Error(`missing native artifact: ${name}`);
    native[name] = fs.readFileSync(file); validateArmElf(native[name], name);
  }
  if (!native['libmst2_eu_launch.so'].includes(Buffer.from(`${INSTALL}/libmst2_eu_ipod.so`))) throw new Error('launcher artifact has the wrong child preload path');
  if (!native['libmst2_eu_ipod.so'].includes(Buffer.from('/extbin/apps/lib/ipod-drvr-iap2.so'))) throw new Error('iAP2 artifact is not the Delphi hook');
  if (!native['libmst2_eu_video_gate.so'].includes(Buffer.from('/dev/transport_server/spawn/isoTX'))) throw new Error('video gate artifact has the wrong Delphi transport path');
  if (!native['libmst2_eu_airplay.so'].includes(Buffer.from('/dev/shmem/mst2_eu_alt111'))) throw new Error('AirPlay artifact has the wrong shared video path');
  // Das Decoder-Programm (ab beta.34) liegt neben den Bibliotheken, wenn der Bildweg mitgebaut wurde; ohne es bleibt das Paket wie bisher.
  // The decoder program (from beta.34) lies next to the libraries when the picture path was built; without it the package stays as before.
  const decoderFile = path.join(nativeDir, 'mst2-eu-decoder');
  let decoder = null;
  if (fs.existsSync(decoderFile)) {
    decoder = fs.readFileSync(decoderFile);
    if (decoder.length < 52 || decoder[0] !== 0x7f || decoder.subarray(1, 4).toString('ascii') !== 'ELF' || decoder[4] !== 1 || decoder[5] !== 1 ||
        decoder.readUInt16LE(16) !== 2 || decoder.readUInt16LE(18) !== 40) throw new Error('mst2-eu-decoder is not an ELF32 little-endian ARM program');
    if (!decoder.includes(Buffer.from('/dev/shmem/mst2_eu_dec_pics'))) throw new Error('decoder program has the wrong shared picture path');
    if (!native['libmst2_eu_video_gate.so'].includes(Buffer.from(`${INSTALL}/mst2-eu-decoder`))) throw new Error('video gate artifact does not start the decoder program of this package');
  }
  // 0.5.0: the program of the package (native/delphi-qnx/tool/pkg_tool.c). It makes the changed files on the radio from the radio's own files.
  const toolFile = path.join(nativeDir, 'mst2-eu-pkgtool');
  if (!fs.existsSync(toolFile)) throw new Error('missing native artifact: mst2-eu-pkgtool (native/delphi-qnx/tool/build_tool.sh)');
  const tool = fs.readFileSync(toolFile);
  if (tool.length < 52 || tool[0] !== 0x7f || tool.subarray(1, 4).toString('ascii') !== 'ELF' || tool[4] !== 1 || tool[5] !== 1 ||
      tool.readUInt16LE(16) !== 2 || tool.readUInt16LE(18) !== 40) throw new Error('mst2-eu-pkgtool is not an ELF32 little-endian ARM program');
  if (!tool.includes(Buffer.from('MST2DELTA1'))) throw new Error('mst2-eu-pkgtool does not read the recipes of this package');
  if (!fs.statSync(hmiJar).isFile()) throw new Error('missing HMI jar');
  const jar = fs.readFileSync(hmiJar); validateJar(jar);
  const warnings = [];
  const hmiSources = path.join(__dirname, '..', 'hmi', 'src');
  if (process.env.MST2_STAGE_ALLOW_OLD_JAR === '1') warnings.push('MST2_STAGE_ALLOW_OLD_JAR=1: the HMI jar was NOT checked against the sources');
  else if (fs.existsSync(hmiSources)) checkJarAgainstSources(jar, hmiSources);
  warnings.push(...nativeStaleness(nativeDir, binaries, [path.join(__dirname, '..', 'native', 'delphi-qnx', 'src'), path.join(__dirname, '..', 'native', 'delphi-qnx', 'include'), path.join(__dirname, '..', 'native', 'video', 'src'), path.join(__dirname, '..', 'native', 'video', 'include')]));
  const version = packageVersion();
  const shellScripts = ['install.sh', 'uninstall.sh', 'tools.sh'].map((name) => [name, fs.readFileSync(path.join(__dirname, '..', 'installer', name))]);
  for (const [name, data] of shellScripts) checkShellScript(name, data, name !== 'tools.sh');   // tools.sh is sourced, it has no interpreter line
  const procman = checkedProcman(target, stdf);
  // CRC-neutrale Fassungen der beiden von der SystemManager ueberwachten Dateien (gleiche Laenge UND gleiche CRC32 wie das Original)
  const hmiStock = checkedRead(target, firmwareRoot, INPUTS.hmi);
  const neutralProcman = neutralize(procman, Buffer.from(patchProcman(procman.toString('latin1'), startPath), 'latin1'), 'procman');
  checkProcmanStartPath(neutralProcman, procman, startPath);
  const neutralHmi = { STOCK: neutralize(hmiStock, Buffer.from(patchHmi(hmiStock.toString('latin1')), 'latin1'), 'shell') };
  if (navignoreHmi) {
    const known = ((target.knownVariants || {})[INPUTS.hmi] || []).find((v) => v.name === 'navignore');
    const variant = fs.readFileSync(navignoreHmi);
    if (!known || variant.length !== known.bytes || sha256(variant) !== known.sha256) throw new Error('the NavIgnore runHMI.sh is not the known variant of this target');
    neutralHmi.NAVIGNORE = neutralize(variant, Buffer.from(patchHmi(variant.toString('latin1')), 'latin1'), 'shell');
  }
  for (const [name, data] of [['procman_core.cfg', neutralProcman], ...Object.entries(neutralHmi)]) {
    const original = name === 'procman_core.cfg' ? procman : name === 'STOCK' ? hmiStock : fs.readFileSync(navignoreHmi);
    if (data.length !== original.length || crc32(data) !== crc32(original)) throw new Error(`${name}: the prepared file does not keep length and CRC32`);
  }
  const staging = `${output}.partial-${process.pid}`;
  if (fs.existsSync(staging)) throw new Error(`temporary stage already exists: ${staging}`);
  mkdir(staging);
  const files = [];
  function add(relative, data, mode) {
    const file = write(staging, relative, data, mode);
    files.push({ path: relative, bytes: fs.statSync(file).size, sha256: sha256(fs.readFileSync(file)) });
  }
  try {
    for (const name of binaries) add(`payload/${name}`, native[name], 0o755);
    add('payload/mst2-eu-rgi-hmi.jar', jar);
    if (decoder) add('payload/mst2-eu-decoder', decoder, 0o755);
    // 0.5.0: no file of the radio goes into the package. Per file one recipe to make the changed file from the stock file (.fwd) and one for the
    // way back (.rev); both hold only the bytes that differ (tools/delta.cjs). makeDelta proves each recipe by applying it.
    const bundlesStock = checkedRead(target, firmwareRoot, INPUTS.bundles);
    const patchedBundles = Buffer.from(patchBundles(bundlesStock.toString('utf8')), 'utf8');
    const iap2Stock = checkedRead(target, firmwareRoot, INPUTS.iap2);
    const patchedIap2 = Buffer.from(patchIap2(iap2Stock.toString('utf8'), startPath), 'utf8');
    // bildtest: genau eine Zeile weicht vom Original ab / bildtest: exactly one line differs from the original
    if (startPath === 'bildtest') {
      const a = iap2Stock.toString('utf8').split('\n'), b = patchedIap2.toString('utf8').split('\n');
      if (a.length !== b.length || a.filter((l, i) => l !== b[i]).length !== 1 || patchedIap2.length !== iap2Stock.length + 1 || patchedIap2.includes('[ident]')) throw new Error('start path bildtest: iap2.cfg does not differ from the original in exactly one line');
    }
    const recipes = [['iap2', iap2Stock, patchedIap2], ['bundles', bundlesStock, patchedBundles], ['procman', procman, neutralProcman], ['hmi.stock', hmiStock, neutralHmi.STOCK]];
    if (neutralHmi.NAVIGNORE) recipes.push(['hmi.navignore', fs.readFileSync(navignoreHmi), neutralHmi.NAVIGNORE]);
    for (const [name, stock, changed] of recipes) { add(`delta/${name}.fwd`, makeDelta(stock, changed)); add(`delta/${name}.rev`, makeDelta(changed, stock)); }
    add('mst2-eu-pkgtool', tool, 0o755);
    const patchedConf = { PROCMAN: neutralProcman, HMI_STOCK: neutralHmi.STOCK, IAP2: patchedIap2, BUNDLES: patchedBundles };
    if (neutralHmi.NAVIGNORE) patchedConf.HMI_NAVIGNORE = neutralHmi.NAVIGNORE;
    const payloadConf = { IPOD: native['libmst2_eu_ipod.so'], LAUNCH: native['libmst2_eu_launch.so'], GATE: native['libmst2_eu_video_gate.so'], AIRPLAY: native['libmst2_eu_airplay.so'], JAR: jar };
    if (decoder) payloadConf.DECODER = decoder;
    add('stage.conf', stageConf(target, patchedConf, payloadConf, version, startPath, tool));
    add('install.sh', shellScripts[0][1], 0o755);
    add('uninstall.sh', shellScripts[1][1], 0o755);
    add('tools.sh', shellScripts[2][1], 0o644);
    const manifest = {
      schemaVersion: 1, version, startPath, target: target.id, installDirectory: INSTALL,
      stockInputs: [...Object.values(INPUTS).map((relative) => expected(target, relative)), target.systemImages.stdf, target.systemImages.stdf.procmanCore],
      files,
    };
    add('stage-manifest.json', `${JSON.stringify(manifest, null, 2)}\n`);
    fs.renameSync(staging, output);
    for (const warning of warnings) warn(warning);
    return manifest;
  } catch (error) { fs.rmSync(staging, { recursive: true, force: true }); throw error; }
}

function main(rawArgv) {
  // Wahlschalter --start-path=<name> darf an beliebiger Stelle stehen / the option --start-path=<name> may stand anywhere
  let startPath;
  const argv = [];
  for (const arg of rawArgv) {
    const m = /^--start-path=(.+)$/.exec(arg);
    if (m) startPath = m[1]; else argv.push(arg);
  }
  if (argv.length !== 6 && argv.length !== 7) throw new Error('usage: node tools/build-stage.cjs <target.json> <apps.tmp> <STDF.bin> <native-build-dir> <HMI-jar> <empty-output-dir> [<NavIgnore-runHMI.sh>] [--start-path=bildtest|kette]');
  const [targetPath, firmwareRoot, stdf, nativeDir, hmiJar, output, navignoreHmi] = argv.map((value) => path.resolve(value));
  const target = JSON.parse(fs.readFileSync(targetPath, 'utf8'));
  const result = build({ target, firmwareRoot, stdf, nativeDir, hmiJar, output, navignoreHmi, startPath });
  process.stdout.write(`${JSON.stringify(result, null, 2)}\n`);
}
if (require.main === module) { try { main(process.argv.slice(2)); } catch (error) { process.stderr.write(`${error.message}\n`); process.exitCode = 1; } }
module.exports = { build, stageConf, updateFrom, versionOf, stageName, WORK_STATES, patchBundles, patchHmi, patchProcman, patchIap2, patchIap2Bildtest, chooseStartPath, checkProcmanStartPath, START_PATHS, DEFAULT_START_PATH, validateArmElf, validateJar, jarEntryNames, checkJarAgainstSources, checkShellScript, nativeStaleness, INSTALL, JAR };
