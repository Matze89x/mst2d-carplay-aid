'use strict';
// Macht eine veraenderte Startdatei "CRC-neutral": gleiche Laenge UND gleiche CRC32 wie das Original.
// Hintergrund: Die SystemManager des Delphi-MST2 (MU 0879) berechnet CRC32-Ketten ueber feste Dateilisten (u. a.
// /etc/procman_core.cfg und /extbin/apps/hmi/HMI/runHMI.sh); jede Datei geht mit dem Ergebnis der vorigen als Startwert ein.
// Zwei Dateien liefern fuer jeden Startwert dasselbe Ergebnis genau dann, wenn Laenge und CRC32 gleich sind. Die Community-Skripte
// (Congo/Duke, NavIgnore) halten deshalb beides ein: Leerraum wird gekuerzt, vier Korrekturbytes stehen hinter einem Kommentar.
// Quelle der Erkenntnis: tetesh/mst2-delphi-mod, docs "MU0879: CRC32 and SystemManager integrity checks"; unsere eigenen Daten
// (NavIgnore-runHMI.sh auf dem Radio: 12222 Byte, CRC32 46C6D4CA wie das Original) bestaetigen das Verfahren.
//
// Makes a modified startup file "CRC neutral": same length AND same CRC32 as the original. The SystemManager of the Delphi MST2
// (MU 0879) computes CRC32 chains over fixed file lists, so two files give the same result for every incoming state exactly
// when length and CRC32 are equal. Whitespace is shortened to make room, and four correction bytes sit behind a comment.
//
// Nur Zeichenketten im Format "latin1" (ein Byte = ein Zeichen), damit Fuellbytes unveraendert bleiben.

const CRC_POLY = 0xedb88320;
const TABLE = new Uint32Array(256);
for (let i = 0; i < 256; i += 1) {
  let c = i;
  for (let k = 0; k < 8; k += 1) c = (c & 1) ? (c >>> 1) ^ CRC_POLY : c >>> 1;
  TABLE[i] = c >>> 0;
}
const INVERSE = new Map();
for (let i = 0; i < 256; i += 1) INVERSE.set(TABLE[i] >>> 24, i);

function rawState(buffer, state = 0xffffffff) {
  let s = state >>> 0;
  for (let i = 0; i < buffer.length; i += 1) s = (TABLE[(s ^ buffer[i]) & 0xff] ^ (s >>> 8)) >>> 0;
  return s;
}
function crc32(buffer) { return (rawState(buffer) ^ 0xffffffff) >>> 0; }

// Vier Bytes fuer buffer[pos..pos+4), damit crc32(buffer) == target wird (Laenge bleibt).
// Four bytes for buffer[pos..pos+4) so that crc32(buffer) == target (length unchanged).
function forgeFour(buffer, pos, target) {
  const before = rawState(buffer.subarray(0, pos));
  let state = (target ^ 0xffffffff) >>> 0;
  for (let i = buffer.length - 1; i >= pos + 4; i -= 1) {
    const index = INVERSE.get(state >>> 24);
    state = ((((state ^ TABLE[index]) << 8) >>> 0) | (index ^ buffer[i])) >>> 0;
  }
  const needed = state;
  const indexes = [];
  let s = needed;
  for (let k = 0; k < 4; k += 1) {
    const index = INVERSE.get(s >>> 24);
    indexes.push(index);
    s = (((s ^ TABLE[index]) << 8) >>> 0);
  }
  indexes.reverse();
  const out = Buffer.alloc(4);
  let forward = before;
  for (let k = 0; k < 4; k += 1) {
    out[k] = (indexes[k] ^ forward) & 0xff;
    forward = (TABLE[(forward ^ out[k]) & 0xff] ^ (forward >>> 8)) >>> 0;
  }
  if (forward !== needed) throw new Error('internal error: CRC correction bytes do not close');
  return out;
}

function isComment(line) { return /^\s*#/.test(line); }
function activeLines(text) { return text.split('\n').filter((line) => line.trim() !== '' && !isComment(line)); }
// Vergleichsform: Leerzeichenfolgen ausserhalb von Anfuehrungszeichen zaehlen als eines / comparison form: runs of spaces outside quotes count as one
function squeezed(line) {
  let quoted = false, out = '', space = false;
  for (const ch of line) {
    if (ch === '"') quoted = !quoted;
    if (ch === ' ' && !quoted) { space = true; continue; }
    if (space) { out += out === '' ? '' : ' '; space = false; }
    out += ch;
  }
  return out;
}
function comparableLines(text, kind) { return activeLines(text).map((line) => (kind === 'procman' ? squeezed(line) : line)); }

// Kuerzt Ausrichtungs-Leerzeichen in Zeilen ohne Kommentar (nur ausserhalb von Anfuehrungszeichen, mindestens eines bleibt).
// Shortens alignment spaces in non-comment lines (outside quotes only, at least one stays).
function shrinkAlignment(text, remove) {
  let left = remove;
  return text.split('\n').map((line) => {
    if (left <= 0 || isComment(line)) return line;
    let quoted = false, out = '', run = 0;
    const flush = () => {
      if (run > 0) {
        const take = quoted ? 0 : Math.min(run - 1, left);
        left -= take;
        out += ' '.repeat(run - take);
        run = 0;
      }
    };
    for (const ch of line) {
      if (ch === ' ') { run += 1; continue; }
      if (run > 0) {
        // Leerzeichen am Zeilenanfang bleiben unveraendert / leading spaces stay as they are
        if (out === '') { out += ' '.repeat(run); run = 0; } else flush();
      }
      if (ch === '"') quoted = !quoted;
      out += ch;
    }
    flush();
    return out;
  }).join('\n');
}

// Kuerzt Zierlinien in Kommentarzeilen (Folgen von # - = * ab 12 Zeichen) und doppelte Leerzeilen.
// Shortens decoration runs in comment lines (runs of # - = * from 12 characters) and doubled blank lines.
function shrinkShell(text, remove) {
  let left = remove;
  let out = text.split('\n').map((line) => {
    if (left <= 0 || !isComment(line)) return line;
    return line.replace(/([#=*-])\1{11,}/g, (run) => {
      const take = Math.min(run.length - 8, left);
      if (take <= 0) return run;
      left -= take;
      return run.slice(0, run.length - take);
    });
  }).join('\n');
  while (left > 0) {
    const next = out.replace(/\n\n\n+/, (run) => { left -= run.length - 2; return '\n\n'; });
    if (next === out) break;
    out = next;
  }
  if (left > 0) {
    // zuletzt auch einzelne Leerzeilen / lastly single blank lines as well
    out = out.split('\n').filter((line, index, all) => {
      if (left > 0 && line === '' && index > 0 && index < all.length - 1) { left -= 1; return false; }
      return true;
    }).join('\n');
  }
  return out;
}

// original: Buffer mit dem Original (Laenge und CRC32 sind das Ziel); candidate: Buffer mit der funktional geaenderten Datei;
// kind: 'procman' oder 'shell'. Ergebnis: Buffer mit gleicher Laenge und CRC32 wie das Original, sonst Ausnahme.
// original: the stock bytes (length and CRC32 are the target); candidate: the functionally changed file; kind as above.
function neutralize(original, candidate, kind) {
  if (kind !== 'procman' && kind !== 'shell') throw new Error('unknown kind');
  const target = crc32(original);
  const tailHead = '#crc-neutral ';
  const reserve = 1 + tailHead.length + 4 + 4 + 1;      // Zeilenende + Kopf + Fuellung + Korrekturbytes + Zeilenende
  const wanted = candidate.length + reserve - original.length;
  let text = candidate.toString('latin1');
  if (wanted > 0) text = kind === 'procman' ? shrinkAlignment(text, wanted) : shrinkShell(text, wanted);
  const base = Buffer.from(text, 'latin1');
  const startsLine = base.length === 0 || base[base.length - 1] === 0x0a;
  const prefix = Buffer.concat([base, Buffer.from(startsLine ? tailHead : `\n${tailHead}`, 'latin1')]);
  const fill = original.length - prefix.length - 4 - 1;
  if (fill < 4) throw new Error(`not enough room to keep the original length (${fill} bytes short of the minimum)`);
  // Fuellung: letzte vier Zeichen durchprobieren, bis alle vier Korrekturbytes druckbares ASCII sind
  const alphabet = 'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789';
  for (let counter = 0; counter < 64 ** 4; counter += 1) {
    const variation = [counter, counter >> 6, counter >> 12, counter >> 18].map((v) => alphabet[v & 63]).join('');
    const filler = '.'.repeat(fill - 4) + variation;
    const data = Buffer.concat([prefix, Buffer.from(filler, 'latin1'), Buffer.alloc(4), Buffer.from('\n', 'latin1')]);
    const position = prefix.length + filler.length;
    const four = forgeFour(data, position, target);
    if (four.every((byte) => byte >= 0x21 && byte <= 0x7e && byte !== 0x5c && byte !== 0x22 && byte !== 0x27)) {
      four.copy(data, position);
      if (data.length !== original.length || crc32(data) !== target) throw new Error('internal error: result differs from the original in length or CRC32');
      if (JSON.stringify(comparableLines(data.toString('latin1'), kind)) !== JSON.stringify(comparableLines(candidate.toString('latin1'), kind))) {
        throw new Error('internal error: active lines changed');
      }
      return data;
    }
  }
  throw new Error('no printable correction bytes found');
}

module.exports = { crc32, forgeFour, neutralize, activeLines, comparableLines, shrinkAlignment, shrinkShell };
