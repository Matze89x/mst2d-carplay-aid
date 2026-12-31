'use strict';
/*
 * Builds third_party/tetesh-mod-menu/src/mst2/eu/menu/MenuLanguages.java from the text files in third_party/tetesh-mod-menu/texts.
 * One file per language (its two-letter code), one line per text: key=text. German, English and Polish live in MenuCatalog.java itself.
 * A language is complete or it is refused: every file must hold exactly the keys of the first one, in the same order.
 * Run: node tools/menu-languages.cjs            writes the Java file
 *      node tools/menu-languages.cjs --print    prints it (the test compares this with the file in the repository)
 */
const fs = require('node:fs');
const path = require('node:path');

const ROOT = path.join(__dirname, '..', 'third_party', 'tetesh-mod-menu');
const TEXTS = path.join(ROOT, 'texts');
const TARGET = path.join(ROOT, 'src', 'mst2', 'eu', 'menu', 'MenuLanguages.java');

/** the name of each language in that language, as the list in the menu shows it */
const NAMES = {
  bg: 'Български', cs: 'Čeština', da: 'Dansk', el: 'Ελληνικά', es: 'Español', et: 'Eesti', fi: 'Suomi', fr: 'Français', hr: 'Hrvatski',
  hu: 'Magyar', it: 'Italiano', lt: 'Lietuvių', lv: 'Latviešu', nl: 'Nederlands', no: 'Norsk', pt: 'Português', ro: 'Română', ru: 'Русский',
  sk: 'Slovenčina', sl: 'Slovenščina', sr: 'Srpski', sv: 'Svenska', tr: 'Türkçe', uk: 'Українська',
};

function java(text) {
  let out = '';
  for (const unit of text.split('')) {
    const code = unit.charCodeAt(0);
    if (unit === '"' || unit === '\\') throw new Error('a quote or a backslash in a text: ' + text);
    out += code >= 32 && code < 127 ? unit : '\\u' + code.toString(16).padStart(4, '0');
  }
  return '"' + out + '"';
}

function read() {
  const codes = fs.readdirSync(TEXTS).filter((name) => /^[a-z]{2}\.txt$/.test(name)).map((name) => name.slice(0, 2)).sort();
  let keys = null;
  const tables = {};
  for (const code of codes) {
    if (!NAMES[code]) throw new Error('no name for the language ' + code);
    const lines = fs.readFileSync(path.join(TEXTS, code + '.txt'), 'utf8').split('\n').filter((line) => line.length > 0);
    const own = [], texts = [];
    for (const line of lines) {
      const at = line.indexOf('=');
      if (at < 1 || at === line.length - 1 || line.slice(at + 1) !== line.slice(at + 1).trim()) throw new Error(code + ': not key=text: ' + line);
      own.push(line.slice(0, at));
      texts.push(line.slice(at + 1));
    }
    if (keys === null) keys = own;
    if (own.join('\n') !== keys.join('\n')) throw new Error(code + ': the keys differ from those of ' + codes[0]);
    tables[code] = texts;
  }
  if (new Set(keys).size !== keys.length) throw new Error('a key is there twice');
  for (const code of Object.keys(NAMES)) if (!tables[code]) throw new Error('a name without texts: ' + code);
  return { codes, keys, tables };
}

function build() {
  const { codes, keys, tables } = read();
  const list = (items) => items.map((item, i) => (i % 4 === 0 ? '\n            ' : ' ') + java(item) + (i < items.length - 1 ? ',' : '')).join('');
  let out = 'package mst2.eu.menu;\n\n';
  out += '/**\n * The texts of the menu in the further languages of the radio. German, English and Polish are in MenuCatalog; a text that is missing here is shown in English.\n';
  out += ' * MADE by tools/menu-languages.cjs from third_party/tetesh-mod-menu/texts - change the text files, not this file.\n';
  out += ' * Each language is built only when it is asked for the first time (one method each, so that no method grows too long).\n */\n';
  out += 'final class MenuLanguages {\n    private MenuLanguages() {}\n\n';
  out += '    static final String[] CODES = {' + codes.map((code) => java(code)).join(', ') + '};\n';
  out += '    static final String[] NAMES = {' + codes.map((code) => java(NAMES[code])).join(', ') + '};\n';
  out += '    static final String[] KEYS = {' + list(keys) + '\n    };\n';
  out += '    private static final String[][] TABLES = new String[CODES.length][];\n\n';
  out += '    static int index(String code) {\n        for (int i = 0; i < CODES.length; i++) if (CODES[i].equals(code)) return i;\n        return -1;\n    }\n\n';
  out += '    /** The name of a language in that language; null when there are no texts for it here. */\n';
  out += '    static String name(String code) {\n        int i = index(code);\n        return i < 0 ? null : NAMES[i];\n    }\n\n';
  out += '    /** The text of a key in a language; null when the language or the key is not here. */\n';
  out += '    static synchronized String text(String code, String key) {\n        int i = index(code);\n        if (i < 0) return null;\n';
  out += '        if (TABLES[i] == null) TABLES[i] = table(i);\n';
  out += '        for (int k = 0; k < KEYS.length; k++) if (KEYS[k].equals(key)) return k < TABLES[i].length ? TABLES[i][k] : null;\n        return null;\n    }\n\n';
  out += '    static String[] table(int i) {\n        switch (i) {\n';
  codes.forEach((code, i) => { out += '            case ' + i + ': return ' + code + '();\n'; });
  out += '            default: return new String[0];\n        }\n    }\n';
  for (const code of codes) out += '\n    private static String[] ' + code + '() {\n        return new String[] {' + list(tables[code]) + '\n        };\n    }\n';
  out += '}\n';
  return out;
}

if (require.main === module) {
  const text = build();
  if (process.argv.includes('--print')) process.stdout.write(text);
  else { fs.writeFileSync(TARGET, text); console.log('written: ' + path.relative(path.join(__dirname, '..'), TARGET)); }
}
module.exports = { build, read, TARGET };
