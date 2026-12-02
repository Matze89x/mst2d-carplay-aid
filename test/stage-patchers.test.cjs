'use strict';
const test=require('node:test');const assert=require('node:assert/strict');
const fs=require('node:fs');const path=require('node:path');
const {patchBundles,patchHmi,patchProcman,validateArmElf,validateJar}=require('../tools/build-stage.cjs');

test('installer is driven by stage.conf and keeps a reversible stock backup',()=>{
  const install=fs.readFileSync(path.join(__dirname,'..','installer','install.sh'),'utf8');
  const uninstall=fs.readFileSync(path.join(__dirname,'..','installer','uninstall.sh'),'utf8');
  assert.match(install,/stage\.conf/);
  assert.match(install,/--check/);
  assert.match(install,/mst2-eu-carplay-maps-backup/);
  assert.match(install,/sha256sum/);
  assert.match(install,/chmod 755 .*runHMI\.sh/);
  assert.match(uninstall,/restore "\$S_HMI" "\$HMI_LIVE" 755/);
  assert.match(uninstall,/pick runHMI\.sh \|\| fail/);   // alle Quellen werden VOR jeder Aenderung gewaehlt und geprueft
  assert.match(uninstall,/Nachkontrolle/);
  assert.doesNotMatch(install,/rm\s+-rf/);
  assert.doesNotMatch(uninstall,/rm\s+-rf/);
});

test('installer copies prepared CRC-neutral files and never edits runHMI.sh on the radio (beta.12)',()=>{
  const install=fs.readFileSync(path.join(__dirname,'..','installer','install.sh'),'utf8');
  const uninstall=fs.readFileSync(path.join(__dirname,'..','installer','uninstall.sh'),'utf8');
  assert.match(install,/EXPECT_PATCHED_PROCMAN/);
  assert.match(install,/EXPECT_PATCHED_HMI_\$HMI_VARIANT/);
  assert.match(install,/CRC-Vertrag/);                       // Laenge der vorbereiteten Datei = Laenge der Datei auf dem Radio
  assert.doesNotMatch(install,/patch_hmi|HMI_NEW/);          // kein Umschreiben auf dem Radio
  assert.doesNotMatch(uninstall,/reverse_hmi/);
  assert.match(uninstall,/runHMI\.navignore\.sh/);          // eigene Kopie der bekannten Community-Variante
});

test('patchHmi appends exactly one target jar',()=>{
  const result=patchHmi('before\nBOOTCLASSPATH="/ifs1/a.jxe:/x/b.jar"\nafter\n');
  assert.match(result,/BOOTCLASSPATH="\/ifs1\/a\.jxe:\/x\/b\.jar:\/extbin\/apps\/mst2-eu-carplay-maps\/mst2-eu-rgi-hmi\.jar"/);
  assert.throws(()=>patchHmi(result),/already patched/);
});
test('patchProcman scopes the launcher to the stock MediaHandler service',()=>{
  const stock=' -f  MediaHandler           -n"mediahandler"             -l20 -x10 -p12 -c0         -a"-c../cfg/MHConfig.cfg"';
  const nav=' -f  NavigationServer       -n"navigationserver"         -l99  -x5   -r               -c6 -a"-fcfg" -a"../cfg/NAV/v0/NC/Delphi/NavServer.cfg"';
  const cp15=' -f  CarPlay                -n"carplay"                  -l20 -x10 -r   -c15';
  const result=patchProcman(`before\n${stock}\n${nav}\n${cp15}\nafter`);
  assert.match(result,/-f  env .*LD_PRELOAD=\/extbin\/apps\/mst2-eu-carplay-maps\/libmst2_eu_launch\.so/);
  assert.match(result,/-a"MediaHandler" -a"-c\.\.\/cfg\/MHConfig\.cfg"/);
  assert.match(result,/LD_PRELOAD=\/extbin\/apps\/mst2-eu-carplay-maps\/libmst2_eu_video_gate\.so" -a"NavigationServer"/);
  assert.match(result,/LD_PRELOAD=\/extbin\/apps\/mst2-eu-carplay-maps\/libmst2_eu_airplay\.so" -a"CarPlay"/);
  assert.throws(()=>patchProcman(result),/already patched/);
});
test('patchBundles registers an unused late-load bundle',()=>{
  const result=patchBundles('Bundle.Startup.Lateload = 61,62,75,70,71\nBundle.Name.1 = JDSI\n');
  assert.match(result,/Bundle\.Startup\.Lateload = 61,62,75,70,71,98/);
  assert.match(result,/Bundle\.Activator\.98 = mst2\.eu\.cluster\.Activator/);
  assert.throws(()=>patchBundles(result),/already patched/);
});
test('patchers reject ambiguous input',()=>{
  assert.throws(()=>patchHmi('BOOTCLASSPATH="a"\nBOOTCLASSPATH="b"\n'),/unrecognized/);
  assert.throws(()=>patchBundles('Bundle.Startup.Lateload = nope\n'),/unrecognized/);
});
test('artifact validators reject host or mislabeled files',()=>{
  assert.throws(()=>validateArmElf(Buffer.from('not elf'),'bad.so'),/ELF32/);
  const arm=Buffer.alloc(52);arm.write('\x7fELF',0,'binary');arm[4]=1;arm[5]=1;arm.writeUInt16LE(3,16);arm.writeUInt16LE(40,18);assert.doesNotThrow(()=>validateArmElf(arm,'arm.so'));
  assert.throws(()=>validateJar(Buffer.from('PK fake')),/activator/);
});
