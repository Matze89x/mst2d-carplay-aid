'use strict';
const test=require('node:test');const assert=require('node:assert/strict');
const fs=require('node:fs');const path=require('node:path');
const {patchBundles,patchHmi,patchProcman,validateArmElf,validateJar}=require('../tools/build-stage.cjs');
const {patchIap2Bildtest,patchIap2,chooseStartPath,checkProcmanStartPath,stageConf,START_PATHS,DEFAULT_START_PATH}=require('../tools/build-stage.cjs');
const {neutralize,crc32}=require('../tools/crc-neutral.cjs');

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
test('patchProcman (start path kette) scopes the launcher to the stock MediaHandler service',()=>{
  const stock=' -f  MediaHandler           -n"mediahandler"             -l20 -x10 -p12 -c0         -a"-c../cfg/MHConfig.cfg"';
  const nav=' -f  NavigationServer       -n"navigationserver"         -l99  -x5   -r               -c6 -a"-fcfg" -a"../cfg/NAV/v0/NC/Delphi/NavServer.cfg"';
  const cp15=' -f  CarPlay                -n"carplay"                  -l20 -x10 -r   -c15';
  const result=patchProcman(`before\n${stock}\n${nav}\n${cp15}\nafter`,'kette');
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

// ---- Startpfad "bildtest": MediaHandler unveraendert, iap2.cfg mit genau einer Aenderung / start path "bildtest": MediaHandler unchanged, iap2.cfg with exactly one change
const MEDIA=' -f  MediaHandler           -n"mediahandler"             -l20 -x10 -p12 -c0         -a"-c../cfg/MHConfig.cfg"';
const NAV=' -f  NavigationServer       -n"navigationserver"         -l99  -x5   -r               -c6 -a"-fcfg" -a"../cfg/NAV/v0/NC/Delphi/NavServer.cfg"';
const CP15=' -f  CarPlay                -n"carplay"                  -l20 -x10 -r   -c15';
const PROCMAN_STOCK=['##  core managers',' -f  RearViewCam            -n"rearviewcam"                        -p25 -c0',' -f  ECD                    -n"ecd"                      -l5  -x5  -p40 -c0',' -f  CPUMonitor             -n"cpumonitor"                              -c0         -a"-c 5"',' -f  PrioWatchdog           -n"priowatchdog"                            -c0         -a"-n5" -a"-m0x07729C00"',' -f  TraceServer            -n"traceserver"                        -r   -c0',' -f  VIPLogger              -n"viplogger"                               -c0         -a"-t"',' -f  SystemManager          -n"systemmanager"            -l5  -x5       -c0         -a"-m400,500"',MEDIA,NAV,CP15,' -f  GPSUpdate              -n"im_gpsupdate"                            -c3 -a"-s"'].join('\n');

test('0.5.1.4: the default start path is kette (with the factory arrows); bildtest is only built when asked for by name',()=>{
  assert.equal(DEFAULT_START_PATH,'kette');
  assert.deepEqual(START_PATHS,['bildtest','kette']);
  delete process.env.MST2_STAGE_STARTPATH;
  assert.equal(chooseStartPath({}),'kette');
  assert.equal(chooseStartPath({},'bildtest'),'bildtest');
  process.env.MST2_STAGE_STARTPATH='bildtest';
  try{assert.equal(chooseStartPath({}),'bildtest');}finally{delete process.env.MST2_STAGE_STARTPATH;}
  assert.equal(chooseStartPath({stage:{startPath:'kette'}}),'kette');
  assert.equal(chooseStartPath({stage:{startPath:'kette'}},'bildtest'),'bildtest');
  process.env.MST2_STAGE_STARTPATH='kette';
  try{assert.equal(chooseStartPath({}),'kette');}finally{delete process.env.MST2_STAGE_STARTPATH;}
  assert.throws(()=>chooseStartPath({}, 'quatsch'),/unknown start path/);
  const eu=require('../targets/MST2_EU_VW_P0879D.json');
  assert.equal(eu.stage.startPath,'kette');   // from beta.35: without the launch library the arrow relay never runs
  assert.equal(chooseStartPath(eu),'kette');
});
test('patchProcman bildtest leaves the MediaHandler line byte for byte and changes only NavigationServer and CarPlay',()=>{
  const result=patchProcman(PROCMAN_STOCK,'bildtest');
  assert.notEqual(patchProcman(PROCMAN_STOCK),result,'0.5.1.4: without a name the chain is built');
  assert.equal(patchProcman(PROCMAN_STOCK),patchProcman(PROCMAN_STOCK,'kette'));
  assert.ok(result.split('\n').includes(MEDIA),'stock MediaHandler line is still there');
  assert.doesNotMatch(result,/libmst2_eu_launch|libmst2_eu_ipod/);
  assert.match(result,/libmst2_eu_video_gate\.so" -a"NavigationServer"/);
  assert.match(result,/libmst2_eu_airplay\.so" -a"CarPlay"/);
  const before=PROCMAN_STOCK.split('\n'),after=result.split('\n');
  assert.equal(after.length,before.length);
  assert.equal(after.filter((line,index)=>line!==before[index]).length,2);
  assert.throws(()=>patchProcman(result),/already patched/);
  assert.equal(patchProcman(PROCMAN_STOCK,'bildtest'),result);
});
test('procman_core.cfg of the bildtest path keeps length and CRC32 of the original',()=>{
  const original=Buffer.from(`${PROCMAN_STOCK}\n`.padEnd(PROCMAN_STOCK.length+60,'\n'),'latin1');
  const candidate=Buffer.from(patchProcman(original.toString('latin1'),'bildtest'),'latin1');
  const done=neutralize(original,candidate,'procman');
  assert.equal(done.length,original.length);
  assert.equal(crc32(done),crc32(original));
  checkProcmanStartPath(done,original,'bildtest');
  assert.throws(()=>checkProcmanStartPath(done,original,'kette'),/kette/);
  // die Kettenvariante gleicher Eingabe besteht ihre eigene Pruefung / the chain variant of the same input passes its own check
  const chain=neutralize(original,Buffer.from(patchProcman(original.toString('latin1'),'kette'),'latin1'),'procman');
  assert.equal(crc32(chain),crc32(original));
  checkProcmanStartPath(chain,original,'kette');
  assert.throws(()=>checkProcmanStartPath(chain,original,'bildtest'),/bildtest/);
});
const IAP2_STOCK='[general]\nenable=no\n\n[nowplaying]\nenable=no\nmetadata=A,B\nplayback=Status\n\n[other]\nenable=no\n#btconnectstatus=btconnectstatus@/pps/hwinfostatus';
test('patchIap2Bildtest changes exactly one line: [nowplaying] enable=no -> yes, no [ident] section, one byte longer',()=>{
  const result=patchIap2Bildtest(IAP2_STOCK);
  assert.equal(result.length,IAP2_STOCK.length+1);
  const before=IAP2_STOCK.split('\n'),after=result.split('\n');
  assert.equal(after.length,before.length);
  assert.deepEqual(after.map((line,index)=>line===before[index]?null:[before[index],line]).filter(Boolean),[['enable=no','enable=yes']]);
  assert.equal(after[4],'enable=yes');       // [nowplaying]
  assert.equal(after[1],'enable=no');        // [general] bleibt / stays
  assert.equal(after[9],'enable=no');        // [other] bleibt / stays
  assert.doesNotMatch(result,/\[ident\]/);
  assert.equal(result.endsWith('\n'),false);  // das Original endet ohne Zeilenende und bleibt so / the original has no final newline and stays so
  assert.equal(patchIap2(IAP2_STOCK,'bildtest'),result);
  assert.equal(patchIap2(IAP2_STOCK),patchIap2(IAP2_STOCK,'kette'),'0.5.1.4: without a name the chain is built');
  assert.match(patchIap2(IAP2_STOCK,'kette'),/\[ident\]\nsendmsgs=0x5200,0x5203/);
  assert.match(patchIap2(IAP2_STOCK,'kette'),/\[nowplaying\]\nenable=yes\nmetadata=A,B/);   // from beta.30 the chain path switches now playing on too
  assert.match(patchIap2(IAP2_STOCK,'kette'),/\[general\]\nenable=no/);
});
test('patchIap2Bildtest refuses files that are not the stock file',()=>{
  assert.throws(()=>patchIap2Bildtest(IAP2_STOCK.replace('[nowplaying]\nenable=no','[nowplaying]\nenable=yes')),/not "no"/);
  assert.throws(()=>patchIap2Bildtest(`${IAP2_STOCK}\n[ident]\nsendmsgs=1`),/already has an \[ident\]/);
  assert.throws(()=>patchIap2Bildtest('[general]\nenable=no\n'),/exactly one \[nowplaying\]/);
  assert.throws(()=>patchIap2Bildtest('[nowplaying]\nmetadata=A\n'),/exactly one enable=/);
  assert.throws(()=>patchIap2Bildtest('[nowplaying]\nenable=no\nenable=no\n'),/exactly one enable=/);
});
test('stageConf names the start path',()=>{
  const eu=require('../targets/MST2_EU_VW_P0879D.json');
  assert.match(stageConf(eu,{},{},'x.1','bildtest'),/^STARTPATH='bildtest'$/m);
  assert.doesNotMatch(stageConf(eu,{},{},'x.1'),/STARTPATH/);
});
