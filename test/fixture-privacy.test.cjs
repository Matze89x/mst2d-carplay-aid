'use strict';
/*
 * Guard over the test data and fixtures in the five test folders of the repository (beta.25, the native cluster arrows):
 *   native/rgi/tests/**, native/delphi-qnx/test/**, native/video/tests/**, hmi/test/**, test/**.
 * Nothing else is scanned: the sources, the documents and the tools are not covered by this guard. Skipped inside those folders are only the build output and
 * the packages (build, node_modules, .git); every other folder, a folder named tmp included, is scanned.
 * Test data here is SYNTHETIC: invented numbers and invented placeholder texts. This test turns red when something that looks like a recording from a car, a
 * person or a place has slipped in: NMEA lines, coordinates, long hex dumps, e-mail addresses, vehicle identification numbers, device addresses, user paths,
 * initials of a person, a street or place name that is not one of the placeholders, or any byte outside of ASCII (a real German street name has an umlaut;
 * the fixtures write such a letter as an escape sequence, never as the letter).
 *
 * What it can NOT do: recognise a real place name that looks like an ordinary word, a place or street name in a comment or in another language than the
 * patterns below know, or a real recording that is short enough to stay under the length limits. There is deliberately NO list of real names anywhere in the
 * repository (such a list would itself be data). Protection against that comes from the structure: a text that is given to a decoder as a street or a destination
 * (the street and after values of a state text, a text field of a message) must be one of the placeholders below; every other value is red. A new placeholder
 * is added here, with a reason.
 *
 * Exceptions are listed in ALLOWED: each names the rule, the file, the exact text and the reason. Nothing is excluded by file name alone.
 * The scan root can be moved with the environment variable FIXTURE_PRIVACY_ROOT (used to prove that the guard turns red on a copy with an inserted violation).
 */
const test = require('node:test');
const { after } = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');

const REPO = process.env.FIXTURE_PRIVACY_ROOT ? path.resolve(process.env.FIXTURE_PRIVACY_ROOT) : path.join(__dirname, '..');

/** the folders that hold test data (relative to the root of the repository) */
const SCAN_DIRS = ['native/rgi/tests', 'native/delphi-qnx/test', 'native/video/tests', 'hmi/test', 'test'];
const SKIP_DIRS = new Set(['build', 'node_modules', '.git']);   // build output and packages only; a folder named tmp IS scanned (a leak file could be left there)
const MAX_BYTES = 2 * 1024 * 1024;

/** the placeholder texts that may be given to a decoder as a street or a destination (text of a street=/after= value, or a literal in a text field of a message) */
const PLACEHOLDER_TEXTS = new Set([
  'Teststrasse',                       // the invented street of the arrow fixtures (also written with an escaped umlaut: see the B19_STREET define)
  'Teststrasse 12 Beispielstadt',      // leak probe of the Java chain test: it asserts that none of these words ever reaches the output
  'Zielweg Nordring',                  // the same leak probe (a destination)
  'Beispielweg', 'Neuweg', 'T-99', 'T1', 'Zielort',
  'Main St', 'Short Rd', 'Test Rd', 'Broadway', 'Somewhere', 'After',   // generic English placeholders of the decoder's own test (route_test.c, from the MIT original)
  'Turn right\\tonto Broadway',         // AID2 build: the spoken instruction of the decoder's own test, with an escaped control character inside
  'hauptstrasse nr 7 geheim',          // leak probe of the relay test ("geheim" = secret): it asserts that the text never reaches a trace or a counter
  'ZIELSTRASSE-GEHEIM', 'Strasse 12345 und 67890',   // leak probes of the trace test, the same idea
]);
/** the single words of the placeholders (a phrase is allowed, so each of its words is too) */
const PLACEHOLDER_WORDS = new Set([...PLACEHOLDER_TEXTS].flatMap((t) => t.split(/\s+/)));
/** the beginnings of the placeholders that are written with an escape sequence inside (a two-byte letter, a control character) */
const ESCAPED_PLACEHOLDERS = new Set(['Teststra', 'Test']);

/** Exceptions: the rule, the file (relative, exact), the text the match must start with, and why. */
const ALLOWED = [
  { rule: 'hex-run', file: 'test/h264probe.test.cjs', startsWith: '67640020acb200a00b76', reason: 'an SPS of a public H.264 test vector (High 3.2, 1280x720, 35 bytes): codec parameters, no content of a picture' },
  { rule: 'byte-list', file: 'native/delphi-qnx/test/gate_carrier_host.c', startsWith: '0x00,0x02,0xb0,0x21,0x00,0x01', reason: 'the frame table of a program map section (MPEG-TS, 37 bytes) that the video part test builds: stream structure, no data of a person or a place' },
  { rule: 'long-number', file: 'native/delphi-qnx/test/health_host.c', text: '9'.repeat(20), reason: 'twenty nines: the overflow probe of a number parser (a value above 32 bits), not an identifier' },
  { rule: 'long-number', file: 'native/rgi/tests/core_test.c', text: `${'900719925'}${'4740993'}`, reason: '2 to the power of 53 plus 1: the probe that a 64-bit value is not rounded through a double, not an identifier' },
  { rule: 'byte-list', file: 'native/video/tests/avc_test.c', startsWith: '0x01,0x64,0x00,0x1f,0xff,0xe1,0x00,0x1b', reason: 'an avcC (decoder configuration record of an H.264 stream, High 3.1, one SPS and one PPS, ffprobe-checked): codec parameters, no picture content, no position' },
  { rule: 'byte-list', file: 'native/video/tests/avc_test.c', startsWith: '0x01,0x64,0x00,0x1e,0xff,0xe1,0x00,0x16', reason: 'an avcC of the same kind (High 3.1, SPS and PPS of 41 bytes; its comment names it as the one a phone sent, beta.23): codec parameters only (profile, level, picture size), no picture content, no position; it may be replaced by a made-up one without loss' },
  { rule: 'byte-list', file: 'native/video/tests/carrier_test.c', startsWith: '0x00, 0x02, 0xb0, 0x21, 0x00, 0x01', reason: 'the frame table of a program map section (MPEG-TS, 37 bytes) that the carrier test builds: stream structure (PIDs, descriptors), no data of a person or a place' },
  { rule: 'hex-run', file: 'native/video/tests/sps_test.c', startsWith: '67640020acb200a00b76', reason: 'an SPS of an H.264 stream (High 3.2, 1280x720, the same bytes as the public test vector allowed for test/h264probe.test.cjs): codec parameters, no content of a picture' },
  { rule: 'street-word', file: 'test/install-beta25.test.cjs', text: `Kopier${'weg'}`, reason: 'an ordinary German word in a comment (copy path), not a street' },
];

/** The rules. `test(text)` returns the list of {text, index} that violate it, `why` says what the rule protects. */
const word = (...parts) => parts.join('');   // the forbidden word is never written out in one piece, so that this file does not carry it
const RULES = [
  { id: 'non-ascii', why: 'a byte outside of ASCII: a real name with an umlaut would look like this; write such a letter as an escape sequence', find: (t) => matches(t, /[^\x00-\x7f]/g) },
  { id: 'nmea', why: 'an NMEA sentence of a GNSS receiver (a position and a time of a real drive)', find: (t) => matches(t, /[$](?:G[PNLAB]|BD)[A-Z]{3}\b|[$]PUBX\b/g) },
  { id: 'coordinates', why: 'a pair of decimal degrees (a position)', find: (t) => matches(t, /(?<![\w.])-?\d{1,3}\.\d{4,}\s*[,;/]\s*-?\d{1,3}\.\d{4,}(?![\w.])/g).filter((m) => plausiblePosition(m.text)) },
  { id: 'coordinate-key', why: 'a latitude or longitude with its name', find: (t) => matches(t, /\b(?:lat|lon|lng|latitude|longitude)\w*\s*[=:]\s*-?\d{1,3}\.\d{3,}/gi) },
  { id: 'hex-run', why: 'more than 64 hex characters in a row: a dump of a real recording (frames are built in the tests from invented fields)', find: (t) => matches(t, /[0-9A-Fa-f]{65,}/g) },
  { id: 'byte-list', why: 'a list of more than 32 byte values (0xNN or \\xNN): a dump of a real recording', find: (t) => matches(t, /(?:0x[0-9A-Fa-f]{2}\s*,\s*){32,}0x[0-9A-Fa-f]{2}|(?:\\x[0-9A-Fa-f]{2}){33,}/g) },
  { id: 'email', why: 'an e-mail address', find: (t) => matches(t, /[A-Za-z0-9._%+-]{1,64}@[A-Za-z0-9-]+(?:\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,}/g) },
  { id: 'vin', why: 'a vehicle identification number (17 characters, letters and digits, no I, O or Q)', find: (t) => matches(t, /\b(?=[A-HJ-NPR-Z0-9]*\d)(?=[A-HJ-NPR-Z0-9]*[A-HJ-NPR-Z])[A-HJ-NPR-Z0-9]{17}\b/g) },
  { id: 'device-address', why: 'a MAC address, a UUID or the identifier of a device', find: (t) => matches(t, /\b(?:[0-9A-Fa-f]{2}[:-]){5}[0-9A-Fa-f]{2}\b|\b[0-9a-fA-F]{8}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{4}-[0-9a-fA-F]{12}\b|\b[0-9A-F]{8}-[0-9A-F]{16}\b/g) },
  { id: 'long-number', why: 'a number of 14 or more digits (a serial number, a telephone number)', find: (t) => matches(t, /(?<![\w.])\d{14,}(?![\w.])/g) },
  { id: 'user-path', why: 'a path of a user account or of this working environment', find: (t) => matches(t, /\/Users\/|\/home\/[a-z]|\/Volumes\/|[A-Za-z]:\\Users\\|\/private\/tmp\/claude/g) },
  { id: 'forbidden-word', why: 'the name of a private project or package, which must not appear anywhere in the repository', find: (t) => matches(t, new RegExp(word('ab', 'werk'), 'gi')) },
  { id: 'initials', why: 'the initials of a person', find: (t) => matches(t, /\b[A-Z]\.\s?[A-Z]\.|\b(?:[Tt]ester|[Ff]ahrer|[Dd]river|[Oo]wner|[Bb]esitzer|[Kk]unde|[Cc]ustomer)\s*[:=-]?\s*[A-Z]{2,3}\b(?![a-z])|\b[A-Z]{2,3}'s\s+(?:car|radio|phone|iphone|golf|passat|tiguan|touran)\b/g) },
  { id: 'street-word', why: 'a word that looks like a street name (a capital letter, then a designation such as -strasse or -weg): only the placeholders are allowed', find: (t) => matches(t, /\b[A-Z][a-z]{2,}(?:strasse|allee|platz|gasse|damm|ufer|chaussee|weg|stadt|dorf|hausen|heim|burg|berg)\b/g).filter((m) => !PLACEHOLDER_WORDS.has(m.text)) },
  { id: 'street-name', why: 'a capitalised word followed by a street designation: only the placeholders are allowed', find: (t) => matches(t, /\b[A-Z][a-z]{2,}\s+(?:Strasse|Str\.|Allee|Platz|Gasse|Weg|Damm|Ufer|Chaussee|Street|Avenue|Ave|Road|Rd|Boulevard|Blvd|Lane|St)\b/g).filter((m) => !PLACEHOLDER_TEXTS.has(m.text)) },
  { id: 'postcode', why: 'a postal code with a place name', find: (t) => matches(t, /\b\d{5}\s+[A-Z][a-z]{3,}\b/g) },
  { id: 'street-value', why: 'a street or after value of a state text that is not one of the placeholders', find: streetValues },
  { id: 'text-field', why: 'a text of a message field (street, destination) that is not one of the placeholders', find: textFields },
];

function matches(text, re) {
  const out = [];
  for (const m of text.matchAll(re)) out.push({ text: m[0], index: m.index });
  return out;
}
/** a latitude of at most 90 and a longitude of at most 180 degrees, one of them at least 1 in size: a position, not a pair of ratios */
function plausiblePosition(pair) {
  const [a, b] = pair.split(/\s*[,;/]\s*/).map(Number);
  return Math.abs(a) <= 90 && Math.abs(b) <= 180 && Math.max(Math.abs(a), Math.abs(b)) >= 1;
}
/** the text that is allowed: a placeholder, or one with an escaped letter inside ("Teststra" + a UTF-8 escape + "e", "Test" + a control escape + "strasse") */
function placeholderLike(value) {
  if (PLACEHOLDER_TEXTS.has(value)) return true;
  if (value.length >= 3 && [...PLACEHOLDER_TEXTS].some((p) => p.startsWith(value))) return true;   // the beginning of a placeholder (a test that looks for it in a state text)
  if (/^x{1,255}$/.test(value)) return true;   // a text of maximum length, made of one letter, to test the limits
  const cut = value.replace(/\\x[0-9A-Fa-f]{2}|\\u[0-9A-Fa-f]{4}|\\[0-7]{1,3}|"\s*"/g, '\u0000');
  const parts = cut.split('\u0000');
  return parts.length > 1 && /^(?:Teststra|Test)/.test(parts[0]) && /^(?:e|strasse)?$/.test(parts[parts.length - 1]) && parts.every((p) => /^[A-Za-z]*$/.test(p)) && ESCAPED_PLACEHOLDERS.has(parts[0]);
}
function streetValues(text) {
  const out = [];
  for (const m of text.matchAll(/(?<=\\n|[^A-Za-z_]|^)(?:street|after)=((?:[^\\"'`\r\n]|\\(?!n))*)/gm)) {
    const value = m[1].trim();
    if (!value || /[;(){}]|==|^[,=]/.test(value)) continue;   // an empty value, or code (an assignment, a call, a comment about the key), not a text
    if (!placeholderLike(value)) out.push({ text: `${m[0].slice(0, 60)}`, index: m.index });
  }
  return out;
}
/** a literal in a text field (2 = street, 3 = street at 0x5201, 4 = the street after) of a message that a C test builds: add(buffer, &n, <id>, "<text>", <length>) */
function textFields(text) {
  const out = [];
  for (const m of text.matchAll(/\badd\(\s*[A-Za-z_0-9]+\s*,\s*&?[A-Za-z_0-9]+\s*,\s*(?:2|3|4)\s*,\s*"((?:[^"\\]|\\.)*)"/g)) {
    const value = m[1];
    if (value === '' || placeholderLike(value) || /^(?:\\x[0-9A-Fa-f]{2}|\\[0-7]{1,3})/.test(value)) continue;   // empty, a placeholder, or bytes that start with an escape (binary, not text)
    out.push({ text: m[0].slice(0, 70), index: m.index });
  }
  for (const m of text.matchAll(/\bsend5201\(\s*[^,]+,\s*[^,]+,\s*"((?:[^"\\]|\\.)*)"/g)) {   // the helper of the relay test: its third argument is a text
    if (!placeholderLike(m[1])) out.push({ text: m[0].slice(0, 70), index: m.index });
  }
  return out;
}

function listFiles(root) {
  const files = [];
  const walk = (dir) => {
    let entries = [];
    try { entries = fs.readdirSync(dir, { withFileTypes: true }); } catch { return; }
    for (const e of entries) {
      if (e.isDirectory()) { if (!SKIP_DIRS.has(e.name)) walk(path.join(dir, e.name)); }
      else if (e.isFile()) files.push(path.join(dir, e.name));
    }
  };
  for (const d of SCAN_DIRS) walk(path.join(root, d));
  return files.sort();
}

function allowed(rule, rel, found) {
  return ALLOWED.some((a) => a.rule === rule && a.file === rel && ((a.text !== undefined && found.text === a.text) || (a.startsWith !== undefined && found.text.startsWith(a.startsWith))));
}

/** Scans a tree. Returns the violations as { file, line, rule, text, why }. The text of a violation is cut to 70 characters. */
function scan(root) {
  const violations = [];
  for (const file of listFiles(root)) {
    const rel = path.relative(root, file).split(path.sep).join('/');
    let buf;
    try { buf = fs.readFileSync(file); } catch { continue; }
    if (buf.length > MAX_BYTES) { violations.push({ file: rel, line: 0, rule: 'size', text: `${buf.length} bytes`, why: 'a test data file of more than 2 MiB is not a fixture but a recording' }); continue; }
    const text = buf.toString('latin1');
    // the file name itself is checked for the forbidden word and for non-ASCII letters too
    for (const rule of RULES.filter((r) => r.id === 'forbidden-word' || r.id === 'non-ascii')) {
      for (const f of rule.find(rel)) violations.push({ file: rel, line: 0, rule: rule.id, text: `(file name) ${f.text}`, why: rule.why });
    }
    for (const rule of RULES) {
      for (const f of rule.find(text)) {
        if (allowed(rule.id, rel, f)) continue;
        const line = text.slice(0, f.index).split('\n').length;
        violations.push({ file: rel, line, rule: rule.id, text: f.text.length > 70 ? `${f.text.slice(0, 70)}...` : f.text, why: rule.why });
      }
    }
  }
  return violations;
}
const describe = (v) => v.map((x) => `${x.file}:${x.line} [${x.rule}] ${JSON.stringify(x.text)} - ${x.why}`).join('\n');

// ----------------------------------------------------------------

test('fixture privacy: the scan covers the folders and files that hold the arrow fixtures (a moved folder must not switch the guard off)', () => {
  const files = listFiles(REPO).map((f) => path.relative(REPO, f).split(path.sep).join('/'));
  for (const must of ['native/rgi/tests/fixture_beta19.h', 'native/rgi/tests/route_test.c', 'native/rgi/tests/trace_test.c', 'native/delphi-qnx/test/relay_host.c', 'native/delphi-qnx/test/rgi_start_host.c', 'native/video/tests/avc_test.c', 'hmi/test/mst2/eu/cluster/Check.java', 'hmi/test/mst2/eu/cluster/ChainCheck.java', 'test/diagnose.test.cjs', 'test/fixture-privacy.test.cjs']) {
    assert.ok(files.includes(must), `${must} is not scanned`);
  }
  assert.ok(files.length >= 30, `only ${files.length} files are scanned`);
});

test('fixture privacy: the test data of the repository is synthetic - no NMEA, no coordinates, no dumps, no addresses, no names', () => {
  const violations = scan(REPO);
  assert.equal(violations.length, 0, `\n${describe(violations)}`);
});

test('fixture privacy: every exception names a rule, a file that exists and a reason', () => {
  const ids = new Set(RULES.map((r) => r.id));
  for (const a of ALLOWED) {
    assert.ok(ids.has(a.rule), `unknown rule ${a.rule}`);
    assert.ok(a.reason && a.reason.length > 20, `exception without a reason: ${a.file}`);
    assert.ok(a.text !== undefined || a.startsWith !== undefined, `exception without a text: ${a.file}`);
    if (!process.env.FIXTURE_PRIVACY_ROOT) assert.ok(fs.existsSync(path.join(REPO, a.file)), `${a.file} does not exist (a stale exception)`);
  }
});

// ---- the guard turns red: every rule fires on a text with an inserted violation, and stays quiet on clean synthetic text. The violations are built from parts, so
// ---- that this file does not contain one itself; each is put into a COPY of a fixture folder in a temporary directory.

const COPIES = [];
after(() => { for (const root of COPIES) fs.rmSync(root, { recursive: true, force: true }); });   // nothing is left in the temporary directory

function inCopy(files) {
  const root = fs.mkdtempSync(path.join(os.tmpdir(), 'fixture-privacy-'));
  COPIES.push(root);
  for (const [rel, content] of Object.entries(files)) {
    fs.mkdirSync(path.dirname(path.join(root, rel)), { recursive: true });
    fs.writeFileSync(path.join(root, rel), content, 'latin1');
  }
  return root;
}
const rulesOf = (root) => [...new Set(scan(root).map((v) => v.rule))].sort();
const join = (...parts) => parts.join('');
const addText = (id, text) => `add(b,&n,${id},"${text}",${text.length});`;   // a line of a C test that gives a text to the decoder
const NL = join('\\', 'n');   // the two characters backslash and n, as they stand in the text of a Java or C fixture

test('fixture privacy: clean synthetic fixtures give no violation', () => {
  const clean = [
    join('#define B19_STREET "Teststra', '\\xC3\\x9F" "e"'), '#define B19_AFTER "T-99"', 'static const unsigned b19_time[]={0,1000,2000};',
    `${addText(3, join('Test', 'strasse'))}${addText(4, 'T-99')}`,
    `String s="active=1${NL}state=1${NL}${join('str', 'eet=Test', 'strasse')}${NL}${join('aft', 'er=Beispiel', 'weg')}${NL}";`,
    `String t="${join('str', 'eet=Test')}${join('\\u', '0001')}strasse${NL}${join('aft', 'er=T-99')}${NL}";`,
    'const line = "c=101500 main=13 dir=64 dist=480 bar=-1 rtt=1500 dest=14000 ln=0 why=gate";',
    `const hash = "${'ab'.repeat(32)}";`,   // exactly 64 hex characters: a SHA-256 value is allowed
    'static const unsigned char f[]={0xFF,0x55,0x00,0x10,0x01};', '/* an arrival of 1700000900 seconds, 12.5 percent, the ratio 0.5000, 0.2500 */',
  ].join('\n');
  const root = inCopy({ 'native/rgi/tests/fixture_ok.h': clean, 'test/ok.test.cjs': 'assert.ok(true);\n' });
  assert.deepEqual(scan(root), []);
});

test('fixture privacy: each rule turns red on an inserted violation (tested in a copy)', () => {
  const dollar = '$';
  const cases = {
    'non-ascii': `static const char *s = "Teststra${String.fromCharCode(0xdf)}e";`,
    'nmea': `"${dollar}${'GPGGA'},123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47"`,
    'coordinates': `// "${join('51', '.123456')}, ${join('8', '.654321')}"`,
    'coordinate-key': `/* ${join('l', 'at')}=${join('48', '.1371')} */`,
    'hex-run': `const dump = "${'0123456789abcdef'.repeat(5)}";`,
    'byte-list': `static const unsigned char f[]={${Array.from({ length: 40 }, (_, i) => `0x${(i + 16).toString(16)}`).join(',')}};`,
    'email': `// ${join('dri', 'ver')}${'@'}${join('exam', 'ple')}.${join('o', 'rg')}`,
    'vin': `// ${join('WVW', 'ZZZ', '1KZ', 'AM', '123456')}`,
    'device-address': `// ${['00', '1A', '2B', '3C', '4D', '5E'].join(':')}`,
    'long-number': `// ${join('4930', '123456789012')}`,
    'user-path': `// ${join('/Us', 'ers/')}someone/file`,
    'forbidden-word': `// ${word('Ab', 'Werk')} is not to be named`,
    'initials': `// recorded by ${join('J', '.', 'K', '.')} in the car`,
    'street-word': `// the drive ended at the ${join('Muster', 'weg')}`,
    'street-name': `const a = "${join('Musterberger', ' Strasse')}";`,
    'postcode': `const b = "${join('80331', ' ', 'Muenchen')}";`,
    'street-value': `String s="active=1${NL}${join('str', 'eet=Muster', 'platz')}${NL}";`,
    'text-field': addText(4, join('Rathaus', 'platz')),
  };
  for (const [rule, content] of Object.entries(cases)) {
    const found = rulesOf(inCopy({ 'native/rgi/tests/probe.c': `${content}\n` }));
    assert.ok(found.includes(rule), `the rule ${rule} did not fire (fired: ${found.join(', ') || 'none'}) on ${JSON.stringify(content)}`);
  }
  // each violation names its file and line
  const root = inCopy({ 'hmi/test/Probe.java': `class Probe {\n  String a = "x";\n  String b = "${dollar}${'GNRMC'},1,2,3";\n}\n` });
  assert.deepEqual(scan(root).filter((x) => x.rule === 'nmea').map((x) => [x.file, x.line]), [['hmi/test/Probe.java', 3]]);
  // a forbidden word in a file NAME is caught as well
  assert.ok(rulesOf(inCopy({ [`test/${word('ab', 'werk')}.txt`]: 'x\n' })).includes('forbidden-word'));
  // a file that is far too big is a recording, not a fixture
  assert.ok(rulesOf(inCopy({ 'test/big.bin': 'a'.repeat(3 * 1024 * 1024) })).includes('size'));
});

test('fixture privacy: an exception counts only for its own file and its exact text', () => {
  const sps = join('67640020acb200a00b76', '0220000003002000000f0c90001e848003d09c9a700f183248');
  assert.equal(sps.length > 64, true);
  assert.deepEqual(scan(inCopy({ 'test/h264probe.test.cjs': `const a = '${sps}';\n` })), []);                      // the listed file and text: accepted
  assert.deepEqual(rulesOf(inCopy({ 'test/other.test.cjs': `const a = '${sps}';\n` })), ['hex-run']);              // the same text in another file: red
  assert.deepEqual(rulesOf(inCopy({ 'test/h264probe.test.cjs': `const a = '${'ab'.repeat(40)}';\n` })), ['hex-run']);   // another text in the listed file: red
  // the placeholders pass in the places where a text is given to a decoder; a text with a real-looking name does not
  assert.deepEqual(scan(inCopy({ 'native/rgi/tests/t.c': `${addText(4, join('Beispiel', 'weg'))}\n` })), []);
  assert.deepEqual(rulesOf(inCopy({ 'native/rgi/tests/t.c': `${addText(4, join('Hafen', 'stadt'))}\n` })), ['street-word', 'text-field']);
});

test('fixture privacy: a leak file in a folder named tmp is reported; only build output and packages are skipped', () => {
  const leak = [`// ${join('the drive ended at the Muster', 'weg')}`, `const n = "${'$'}${'GPGGA'},123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47";`, `// ${join('WVW', 'ZZZ', '1KZ', 'AM', '123456')}`].join('\n');
  const root = inCopy({ 'test/tmp/leak.txt': `${leak}\n`, 'native/rgi/tests/tmp/leak2.h': `${leak}\n`, 'test/build/skipped.txt': `${leak}\n`, 'test/node_modules/skipped.txt': `${leak}\n` });
  const found = scan(root);
  assert.deepEqual([...new Set(found.map((v) => v.file))].sort(), ['native/rgi/tests/tmp/leak2.h', 'test/tmp/leak.txt']);
  assert.deepEqual([...new Set(found.filter((v) => v.file === 'test/tmp/leak.txt').map((v) => v.rule))].sort(), ['nmea', 'street-word', 'vin']);
  assert.ok(!SKIP_DIRS.has('tmp'), 'tmp must not be skipped');
  // the folder with the video tests is scanned too
  assert.ok(rulesOf(inCopy({ 'native/video/tests/probe.c': `${leak}\n` })).includes('nmea'));
});

test('fixture privacy: the placeholders themselves are invented ASCII texts, and an escaped placeholder is recognised', () => {
  for (const p of PLACEHOLDER_TEXTS) assert.ok(/^[\x20-\x7e]+$/.test(p), `placeholder not ASCII: ${p}`);
  assert.ok(placeholderLike(join('Teststra', '\\xC3\\x9F" "e')));
  assert.ok(placeholderLike(join('Test', '\\u0001', 'strasse')));
  assert.ok(placeholderLike('x'.repeat(200)));
  assert.ok(!placeholderLike(join('Hafen', 'strasse')));
  assert.ok(!placeholderLike(join('Teststra', '\\xC3\\x9F', 'e plus a real name')));
});
