#!/usr/bin/env node
'use strict';
// Liest die Zaehler der Teststufen (mst2-eu-stage-stufen.txt, ab beta.34) und sagt, welche Stufe am besten lief.
// Reads the counters of the test stages (mst2-eu-stage-stufen.txt, from beta.34) and says which stage ran best.
//   node tools/stufen.cjs <Datei oder Ordner / file or folder>
// Ein Ordner wird nach allen Dateien dieses Namens durchsucht (auch mit Vorsilbe, z. B. hook_mst2-eu-stage-stufen.txt); jede Datei ist ein Lauf.
const fs = require('fs');
const path = require('path');

const NAMES = ['Automatik', '1: eigenes Programm', '2: eigenes Programm, schnell', '3: wie 2 mit Datenbremse', '4: im Kartenprogramm', '5: wie beta.28', 'Einzelschalter'];
const MIN_SECONDS = 60;

function parse(text) {
  const stages = {};
  for (const line of text.split(/\r?\n/)) {
    const m = /^s(\d)_([a-z0-9_]+)=(\d+)$/.exec(line.trim());
    if (!m) continue;
    (stages[m[1]] = stages[m[1]] || {})[m[2]] = Number(m[3]);
  }
  return stages;
}

// Kennzahlen einer Stufe / figures of one stage
function figures(k, c) {
  const seconds = c.seconds || 0;
  const per = (a, b) => (b ? a / b : 0);
  return {
    stage: Number(k), name: NAMES[Number(k)] || `Stufe ${k}`, seconds,
    picturesPerSecond: per(c.pictures || 0, seconds),
    faults: c.faults || 0, programEnds: c.program_ends || 0, decodeErrors: c.decode_errors || 0, keyWaits: c.key_waits || 0,
    gapAverageMs: per(c.gap_sum_ms || 0, c.gaps || 0), gapMaxMs: c.gap_max_ms || 0, stuttersPerMinute: per((c.gaps_over_200ms || 0) * 60, seconds),
    kbitPerSecond: per((c.out_bytes || 0) * 8 / 1000, seconds), workMs: per(c.work_ms_sum || 0, c.decoded || 0),
    stable: !(c.faults || 0) && !(c.program_ends || 0), enough: seconds >= MIN_SECONDS,
  };
}

// Reihenfolge: ohne Fehler zuerst, dann mehr Bilder je Sekunde, dann weniger Ruckler / order: no faults first, then more pictures per second, then fewer stutters
function rank(list) {
  return list.filter((f) => f.enough).sort((a, b) => (Number(b.stable) - Number(a.stable)) || (b.picturesPerSecond - a.picturesPerSecond) || (a.stuttersPerMinute - b.stuttersPerMinute));
}

function report(text) {
  const stages = parse(text);
  const list = Object.keys(stages).sort().map((k) => figures(k, stages[k]));
  const lines = [];
  if (!list.length) return { lines: ['Keine Stufen-Zaehler in der Datei / no stage counters in the file'], best: null, list };
  for (const f of list) {
    lines.push(`${f.name}: ${f.seconds} s, ${f.picturesPerSecond.toFixed(1)} Bilder/s, Abstand ${f.gapAverageMs.toFixed(0)} ms (max ${f.gapMaxMs} ms), ` +
      `${f.stuttersPerMinute.toFixed(1)} Ruckler/min, ${f.kbitPerSecond.toFixed(0)} kbit/s, Decoder-Fehler ${f.faults}, Programm-Enden ${f.programEnds}` +
      (f.workMs ? `, ${f.workMs.toFixed(0)} ms je Bild` : '') + (f.enough ? '' : `  (zu kurz fuer ein Urteil, unter ${MIN_SECONDS} s)`));
  }
  const ranked = rank(list);
  const best = ranked[0] || null;
  if (!best) lines.push(`Kein Urteil: keine Stufe lief ${MIN_SECONDS} s oder laenger / no verdict: no stage ran for ${MIN_SECONDS} s or more`);
  else if (!best.stable) lines.push(`Keine Stufe lief ohne Fehler; am wenigsten schlecht: ${best.name} / no stage ran without faults; least bad: ${best.name}`);
  else lines.push(`Am besten lief: ${best.name} (${best.picturesPerSecond.toFixed(1)} Bilder/s, ohne Fehler) / best: stage ${best.stage}`);
  lines.push('Ob das Bild im Kombi sauber aussieht, sieht nur ein Mensch / whether the picture looks clean in the cluster only a person can see');
  return { lines, best, list };
}

function find(target) {
  if (fs.statSync(target).isFile()) return [target];
  const out = [];
  const walk = (dir) => { for (const e of fs.readdirSync(dir, { withFileTypes: true })) { const p = path.join(dir, e.name); if (e.isDirectory()) walk(p); else if (e.name.endsWith('mst2-eu-stage-stufen.txt')) out.push(p); } };
  walk(target);
  return out.sort();
}

if (require.main === module) {
  const target = process.argv[2];
  if (!target) { process.stderr.write('node tools/stufen.cjs <Datei oder Ordner>\n'); process.exit(2); }
  const files = find(target);
  if (!files.length) { process.stdout.write('Keine Datei mst2-eu-stage-stufen.txt gefunden / no such file found\n'); process.exit(1); }
  for (const file of files) process.stdout.write(`== ${file}\n${report(fs.readFileSync(file, 'latin1')).lines.join('\n')}\n`);
}

module.exports = { parse, figures, rank, report };
