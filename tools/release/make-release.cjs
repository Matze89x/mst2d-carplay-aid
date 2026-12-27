#!/usr/bin/env node
'use strict';
// Makes the release ZIP: the page make-card.html with the built files of the mod in it, the licences and the source of FFmpeg.
// No file of the VW firmware goes in. The owner of a radio opens the page and builds the card from the own copy of the firmware.
//
// Usage:  node tools/release/make-release.cjs <build/native> <HMI jar> <new output folder>
//         <build/native> is the work folder of native/delphi-qnx/build_all.sh (built files, FFmpeg archive, licences of musl and compiler-rt)
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const childProcess = require('node:child_process');

const ROOT = path.join(__dirname, '..', '..');
const MODULES = ['tools/crc-neutral.cjs', 'tools/build-iap2-config.cjs', 'tools/build-stage.cjs'];
const PAYLOAD = ['libmst2_eu_ipod.so', 'libmst2_eu_launch.so', 'libmst2_eu_video_gate.so', 'libmst2_eu_airplay.so', 'mst2-eu-decoder'];
const read = (name) => fs.readFileSync(path.join(ROOT, name));

// the script of the page: stand-ins for Node.js, the same modules that build the package on the command line, and the built files
function bundle(nativeOut, jar) {
  const assets = { 'target.json': read('targets/MST2_EU_VW_P0879D.json'), 'package.json': read('package.json'), 'payload/mst2-eu-rgi-hmi.jar': fs.readFileSync(jar),
    'root/delphi.sh': read('tools/release/delphi.sh') };
  for (const name of PAYLOAD) assets[`payload/${name}`] = fs.readFileSync(path.join(nativeOut, name));
  for (const name of ['install.sh', 'uninstall.sh', 'tools.sh']) assets[`installer/${name}`] = read(`installer/${name}`);
  if (Buffer.from(assets['payload/mst2-eu-rgi-hmi.jar']).includes('mst2/eu/cluster/egg/')) throw new Error('the jar holds picture files that do not belong into a release: build it without hmi/egg');
  if (assets['root/delphi.sh'].includes(13)) throw new Error('delphi.sh must have LF line endings');
  const modules = MODULES.map((name) => `${JSON.stringify(name)}: function (module, exports, require, __dirname) {${read(name).toString('utf8').replace(/^#!.*\n/, '')}\n}`);
  const script = `${read('tools/release/shim.js')}
const SOURCES = {${modules.join(',\n')}};
const loaded = {};
function requireModule(name) {
  if (!loaded[name]) { const module = loaded[name] = { exports: {} }; SOURCES[name](module, module.exports, (want) => nodeModules[want] || requireModule('tools/' + want.replace('./', '')), '/tools'); }
  return loaded[name].exports;
}
const ASSETS = ${JSON.stringify(Object.fromEntries(Object.entries(assets).map(([k, v]) => [k, Buffer.from(v).toString('base64')])))};
${read('tools/release/card.js')}`;
  return script.replace(/<\/script/gi, '<\\/script').replace(/<!--/g, '<\\!--');
}

function main(argv) {
  if (argv.length !== 3) throw new Error('usage: node tools/release/make-release.cjs <build/native> <HMI jar> <new output folder>');
  const [work, jar, out] = argv.map((v) => path.resolve(v));
  if (fs.existsSync(out)) throw new Error(`refusing to overwrite ${out}`);
  const version = /^RELEASE=([a-z0-9-]+)$/m.exec(read('tools/release/delphi.sh').toString())[1];
  const script = bundle(path.join(work, 'out'), jar), ffmpeg = 'ffmpeg-6.1.5.tar.gz';
  const lgpl = childProcess.spawnSync('tar', ['-xzOf', ffmpeg, 'ffmpeg-6.1.5/COPYING.LGPLv2.1'], { cwd: work, maxBuffer: 1 << 20 });
  if (lgpl.status !== 0 || !lgpl.stdout.length) throw new Error('the licence text is not in the FFmpeg archive');
  const files = [
    ['make-card.html', read('tools/release/make-card.html').toString('utf8').replace('/*BUNDLE*/', () => script)],
    ['README.txt', read('tools/release/README.txt').toString('utf8').replace(/\r?\n/g, '\r\n')],
    ['licences/LICENSE-MIT.txt', read('LICENSE')], ['licences/NOTICE.txt', read('NOTICE')],
    ['licences/menu-PolyForm-Noncommercial-1.0.0.md', read('third_party/tetesh-mod-menu/LICENSES/PolyForm-Noncommercial-1.0.0.md')],
    ['licences/FFmpeg-LGPL-2.1.txt', lgpl.stdout],
    ['licences/musl-COPYRIGHT.txt', fs.readFileSync(path.join(work, 'qnx/src/musl-1.2.5/COPYRIGHT'))],
    ['licences/compiler-rt-LICENSE.txt', fs.readFileSync(path.join(work, 'qnx/src/compiler-rt-19.1.7.src/LICENSE.TXT'))],
    [`source-of-ffmpeg/${ffmpeg}`, fs.readFileSync(path.join(work, ffmpeg))],
    ['source-of-ffmpeg/ffmpeg-6.1.5-arm-aligned.patch', read('native/delphi-qnx/feed/ffmpeg-6.1.5-arm-aligned.patch')],
  ].map(([name, data]) => [name, Buffer.from(data)]);
  const context = vm.createContext({ TextEncoder, TextDecoder, Blob, DecompressionStream, TransformStream, atob });
  vm.runInContext(`${script}\nglobalThis.zipFiles = (list) => zip(list.map(([n, d]) => [n, Buffer.from(d)]));`, context);
  return context.zipFiles(files).arrayBuffer().then((data) => {
    fs.mkdirSync(out, { recursive: true });
    fs.writeFileSync(path.join(out, 'make-card.html'), files[0][1]);
    fs.writeFileSync(path.join(out, `mst2d-carplay-${version}.zip`), Buffer.from(data));
    process.stdout.write(`${path.join(out, `mst2d-carplay-${version}.zip`)} (${data.byteLength} bytes)\n`);
  });
}
if (require.main === module) Promise.resolve().then(() => main(process.argv.slice(2))).catch((error) => { process.stderr.write(`${error.message}\n`); process.exitCode = 1; });
module.exports = { bundle };
