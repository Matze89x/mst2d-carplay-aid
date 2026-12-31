# Build plan 0.6.0 "Wireless" (pre-alpha, 2026-12-31)

Changed after this plan was written: there is NO menu switch. The wireless parts are installed only when a file named `mst2-eu-wireless` lies on the install card; without it nothing of them is copied or loaded.

> **PRE-ALPHA working paper** of the branch `wireless-0.6`. Written from static reading of the firmware and of public projects; nothing in it has been run on a radio, and the plan has not been reviewed by a second pass. Names of other projects are sources of knowledge; their code is not copied.

Nothing was created, changed or run; all checks were static reads. Paths: `FW/` = `firmware/P0879D-arbeit/apps_entpackt/extbin/apps.tmp/`, `R/` = `repo/`, `N/` = `repo/native/delphi-qnx/`. `S:n` = line of `strings -a`.

## 0. Facts verified in this run (beyond the six reports)

- **V1 PROVEN:** `FW/bin/PhoneServer` imports `open`, `close`, `devctl`, `read`, `write`, `spawn`, `spawnvpe`, `pthread_create` (`objdump -T`). The module link can therefore be tapped by a preloaded library.
- **V2 PROVEN:** PhoneServer has the string `unhandled InMsg opCode=%s` (S:7605). INFERRED: unknown incoming ids are logged, not fatal.
- **V3 PROVEN:** `FW/bin/CarPlay` imports `setenv`, `spawnp`, `AirPlayReceiverServerCreate`, `AirPlayReceiverServerControl`; strings `setEnv`, `/dev/d_carplay`, `carplay0` (S:800-815). Our library in that process can interpose `setenv`.
- **V4 PROVEN:** `FW/bin/MediaHandler` strings `%s - start mm-ipod for CARPLAY`, `Process_Request_CarPlay_Mode`, `*** REQUEST CARPLAY (device type (%d) NOT SUPPORTING CARPLAY) ***`. INFERRED: the factory `mm-ipod` runs only after a cable CarPlay request, not permanently.
- **V5 PROVEN:** `FW/cfg/MHConfig.cfg:74` `USB_APPLE_AUTH_IC_ADDR="0x22"`, `:79` `USB_APPLE_AUTH_IC_DEVICE_PATH="/dev/i2c_usb0"`. These are the Apple-chip arguments for a second `mm-ipod`.
- **V6 PROVEN (disassembly):**
  - `usbhost_type_get` (0x1860) writes byte 1 to `*r1` and returns 0; `usbdevice_type_get` (0x1abc) writes 2.
  - `usbhost_link_params_get` (0x1810) returns 22 on a NULL output pointer and fills a 12-byte record.
  - `usbdevice` has one more slot, `usbdevice_caps_get` (0x1acc).
- **V7 PROVEN (disassembly, `FW/lib/ipod-drvr-iap2.so`):**
  - `ident_info_tspserial` (0xd348) adds the serial component only when the transport type is 0.
  - `ident_info_tspbt` (0x10088) is gated by bit 0x4 of device+0xac, not by transport type.
  - `ident_info_tspwifi` (0xd384) is gated by bit 0x8000 of device+0xac and then calls `ipod_cfg_find`.
  - Strings `Doesn't support WIFI`, `wifi`, `transport` are adjacent (S:524-527).
  - INFERRED: a `[wifi]` section sets bit 0x8000.
- **V8 PROVEN:** the driver logs `RequestAccessoryWiFiConfigurationInformation Passphrase = %s` (S:1274). The log of a wireless `mm-ipod` therefore holds the passphrase.
- **V9 PROVEN:** the logger card copies every `/dev/shmem/mst2-eu-*` (`R/sdcard/delphi_card1.sh.template:261,563`) and names `/persistence` files one by one (`:264-268,457,565`).
- **V10 INFERRED:** the start list around the PhoneServer line (STDF S:880-930) has about 1370 removable alignment spaces, so a fourth changed line should fit CRC-neutral. The exact file was not rebuilt.
- **V11 PROVEN:** the PhoneServer start line has no `-r`; CarPlay has `-r` (STDF S:896, S:914).

## A. The chain

Processes: PS = PhoneServer, WL = own program `mst2-eu-wl`, IP2 = second `mm-ipod`, CP = CarPlay, HMI = our bundle 98.

| Step | What happens | Process / our part | Factory interface | Status |
|---|---|---|---|---|
| **Stage 0, measurement** | | | | |
| S01 | Gates: menu switch, kill switch, boot breaker, own process, PhoneServer hash, cable session idle | PS / `libmst2_eu_bt.so` | `dcc_guard.h` | PROVEN (own code) |
| S02 | Read module revision, second-phone coding, hotspot role | WL | `/persistence/ver/ALPS_BT`; PS string `PS_DiagPers_isSupport2ndPhone` | file names PROVEN; coding read path UNKNOWN |
| S03 | Tap alive: `open("/dev/ugzzf")` seen, first `devctl` write and read seen | PS / bt | libc `open`, `devctl` (V1) | constants 0x80010501 / 0x40010502 INFERRED |
| S04 | Module start message 0x0401 seen; histogram of ids and lengths; factory service masks per instance (0x030F) | PS / bt | HIF frame = 16-bit id + length | framing INFERRED |
| **Stage 1, serial channel** | | | | |
| S05 | Probe: 0x6205 with the factory identifier 0x1101 on the chosen instance (changes nothing) | PS / bt, own write under a lock shared with the interposed write | `devctl` write | UNKNOWN on C300 (gate A) |
| S06 | Set the Apple iAP2 identifier with 0x6205 on a free instance; wait for confirm 0 | PS / bt | same | UNKNOWN; persistence class UNPROVEN |
| S07 | Authorisation 0x0402 for function bit 0: PhoneServer answers, we only observe the accept byte | PS / bt (observer) | factory `BT_authorizeRsp` | INFERRED |
| S08 | Connect 0x0407, function 1, status 0 or 0x80, instance noted | PS / bt | factory connect path | layout PROVEN on Technisat only |
| S09 | First data 0x6300; compare the first 6 bytes with the iAP2 detect pattern (yes/no only) | PS / bt | — | pattern from general knowledge, in no project file |
| **Stage 2, sign-in** | | | | |
| S10 | Byte bridge up (two RAM rings); WL starts IP2 with `-tmst2bt`, own `-m`, own `ppsdir`, RAM config | WL, IP2 / `ipod-transport-mst2bt.so` | `mm-ipod` loader, `ipod_module` version 0x0200 | loader PROVEN; argument lists partly PROVEN (V6) |
| S11 | Link negotiation: packets both ways through 0x6200 / 0x6300, flow control 0x6302 honoured | IP2 / transport, PS / bt pump | driver `data_send` / `data_recv` | INFERRED |
| S12 | Authentication with the Apple chip | IP2 | `ipod-acp-i2c.so`, `addr=0x22,path=/dev/i2c_usb0` (V5) | PROVEN names; sharing with a cable session UNKNOWN |
| S13 | Identification accepted; rejection counter at device+0xb0 read | IP2 / `libmst2_eu_ipod.so` | `ident_info_*` | type value for Bluetooth UNKNOWN (V6, V7) |
| **Stage 3, Wi-Fi hand-over** | | | | |
| S14 | Hotspot data present: role is access point, `wlan1` up, profile read (flags only) | HMI / `WlanProfile.java`, WL | DSI WLAN `ATTR_PROFILE` | service PROVEN in PS; bundle access UNKNOWN |
| S15 | Identification carried the Wi-Fi component (bit 0x8000 set through `[wifi]`) | IP2 | `ident_info_tspwifi` (V7) | key spelling UNKNOWN |
| S16 | Phone asks for the Wi-Fi data; driver answers from the config | IP2 | `wifi_acc_config_info` | PROVEN handler; never run |
| S17 | Phone joined: station count or lease count rises | WL | `/ramdisk/dhcpd.leases`, `SOCK=/dev/d_ugzzf ifconfig wlan1` | PROVEN paths |
| **Stage 4, CarPlay over Wi-Fi** | | | | |
| S18 | CP restarted in wireless mode: interposed `setenv` swaps `/dev/d_carplay`→`/dev/d_ugzzf`, `carplay0`→`wlan1`; responder spawned | CP / `libmst2_eu_airplay.so` (`airplay_net.c`) | CP `setEnv` (V3), procman `-r` | INFERRED: `setEnv` runs once at start |
| S19 | Phone's control service found on `wlan1` and resolved | WL | `libdns_sd.so`, `mdnsd` | UNKNOWN: service name and direction in no project file |
| S20 | Control request sent to the phone; answer class noted | WL | plain TCP on stack 2 | UNKNOWN (request format) |
| S21 | AirPlay session set up, main picture runs, stable 15 s | CP / existing hooks | `AirPlayReceiverSessionSetup` | UNKNOWN whether version 210.81 is accepted without cable |
| S22 | Cluster: stream 111 answered; arrow component offered by IP2; 0x5200 sent on the wireless device path | CP, IP2 | existing hooks; `rgi_start.c` path from state | INFERRED |
| S23 | Way back: 0x0309 for function 1, 0x6205 back to 0x1101, IP2 ended, mode file removed, CP back on the cable stack | all | — | INFERRED |

## B. Debug trail

**Files**

- `/dev/shmem/mst2-eu-wl-journal.txt`: RAM, marker only, append, stops at 32 KiB. The existing logger glob copies it (V9), so no card change is needed for it.
- `/persistence/mst2-eu-wl.log` and `.log.1`: marker only, 16 KiB each, same lines. They survive ignition off. The card scripts need them added to the explicit lists (`delphi_card1.sh.template:264-268,457,565`).
- `/persistence/mst2-eu-wl.dat`: the ladder, functional, 24 bytes, format copied from `dcc_ap.h` with tag `W1` and its own check seed. It holds the level, strikes, last step id and last code only.
- `/dev/shmem/mst2-eu-stage-wl.txt` (counters) and `/dev/shmem/mst2-eu-wl.state` (one line `step=Sxx code=…`, read by the menu status line).

**Line format**

`W1 <boot> <try> <seq> <ms> <Sxx> <CODE> <reason> n=<count> a=<hex> b=<hex>`

Each step writes `BEGIN` before it acts and exactly one result line after. A crash therefore leaves a `BEGIN` without a result. Reasons come from a fixed word list in `dcc_wl.h`; free text is impossible.

**Result codes**

| Code | Meaning |
|---|---|
| BEGIN | step entered |
| OK | done |
| SKIP | switch or gate off |
| TMO | awaited event did not come; `a` = awaited id, `b` = ms |
| REFUSED | the other side said no; `a` = status |
| NOTSENT_PERSIST | command withheld, would be persistent |
| MISMATCH | hash, offset or layout check failed |
| NOFACT | factory precondition missing (hotspot off, coding) |
| ERR | call failed; `a` = errno |
| ABORT | cable session, kill switch or strike limit |
| DOWN | channel lost after success |

**Recorded per step**

| Step | Fields |
|---|---|
| S01 | which gate |
| S02 | revision number, coding bits |
| S03 | the two `devctl` numbers seen |
| S04 | init version, count per id, service mask per instance |
| S05, S06 | instance, confirm status, ms |
| S07 | service mask, accept byte |
| S08 | status, function, instance |
| S09 | length, detect match 0/1 |
| S10 | spawn result, plug-in init result |
| S11 | packets and bytes each way, pause count, ring high-water |
| S12 | reached 0/1, i2c errno |
| S13 | accepted or rejected, rejection count |
| S14 | has-name, has-key, security class, channel-valid as 0/1 |
| S15, S16 | handler result class |
| S17 | station count before and after |
| S18 | both substitutions done 0/1, responder pid > 0 |
| S19 | instances found, resolve result |
| S20 | answer class |
| S21 | address family, stable 0/1 |
| S22 | stream 111 0/1, component offered or omitted, send result |
| S23 | each restore command and its status |

**Deliberately not recorded**

- Bluetooth addresses: bytes 1-6 of 0x0402, 0x0407, 0x0409 are never copied.
- Name, key, hardware address and IP of the hotspot, and the phone name.
- Any payload of 0x6200 / 0x6300, iAP2 parameters, the certificate, and lease contents.
- The log of IP2 (V8) and the RAM config. Both get names outside the logger glob (`/dev/shmem/mst2wl_*`, mode 600), and `test/fixture-privacy.test.cjs` gets a case for them.

**Reading it**

- `tools/diagnose.cjs` gets a section "Wireless" that prints the first step without OK.
- The menu status shows the same `Sxx CODE`.

## C. Parts

**Can be written now with confidence**

| Part | Process, load | Size | Steps |
|---|---|---|---|
| `N/include/dcc_wl.h` (journal, ladder, pure `dcc_wl_decide`, word list, persistence table of opcodes) | header, all parts | ~600 lines | all |
| `N/include/dcc_hif.h` (frame builders and parsers for 0x6205, 0x6200, 0x6300, 0x6302, 0x0402, 0x0407, 0x0409, 0x0309; address bytes masked at parse) | header | ~350 | S04-S09, S23 |
| `N/include/dcc_ring.h` (single-writer ring in shared memory, `/dev/shmem/mst2_eu_wl_rx` and `_tx`) | header | ~200 | S10, S11 |
| `N/src/bt_tap.c` → `libmst2_eu_bt.so` | PS, fourth `env` line in `procman_core.cfg` | ~900 | S01, S03-S09, S11, S23 |
| `N/tool/wl_main.c` → `mst2-eu-wl` | own program, spawned by the bt part with a clean environment | ~900 | S02, S10, S14, S17, S19, S20, S23 |
| `N/src/airplay_net.c` in `libmst2_eu_airplay.so` | CP, existing line | ~250 | S18 |
| Menu, status, tests, packaging | — | — | — |

The bt part interposes `open`, `close` and `devctl`. With the switch off it only forwards: no thread, no file, no command, proven by a host test in the style of `N/test/debug_host.c`. Own frames are consumed on the read side so PhoneServer never sees them. The pump follows the kkrvch design as knowledge, with own code (one thread, at most 4 chunks per pass, any send error ends the session).

**Built on assumptions**

| Part | Assumption | How the journal shows it was wrong |
|---|---|---|
| bt part, sending | C300 knows 0x62xx / 0x63xx; one `devctl` write is one message | S05 TMO or REFUSED; S03 MISMATCH |
| `N/src/ipod_bt.c` → `ipod-transport-mst2bt.so` (~500 lines; found through `LD_LIBRARY_PATH` set by WL) | Table has 7 slots as in usbhost; argument lists as in V6; type value 0 | S10 ERR/MISMATCH (loader text "Version mismatch" or "Missing interface"); S13 REFUSED |
| RAM config generator in WL (installed `iap2.cfg` plus `[wifi]`) | Section `wifi`, keys `SSID`, `Passphrase`, `SecurityType`, `Channel` | S15 MISMATCH ("Doesn't support WIFI"); S16 REFUSED ("no SSID in config file") |
| `hmi/src/mst2/eu/cluster/WlanProfile.java` (~200) | Our bundle can read the WLAN profile attribute | S14 NOFACT, reason `profile` |
| `airplay_net.c` | `setEnv` runs once at start; a clean exit is restarted by procman; `-x10` is no restart limit | S18 TMO (no `setenv` seen), or CP absent |
| Finder in WL | The phone announces a control service on the hotspot and accepts a start request | S19 TMO or S20 REFUSED |
| Arrow path: `relay.c` log path and `rgi_start.c` device path taken from the state file | The second instance logs in the same text form | S22 reason `relay` |

## D. Packaging

- **Version source:** branch `wireless-0.6`, `package.json` 0.6.0. `stageName` (`R/tools/build-stage.cjs:289-291`) gets "Wireless Alpha" for 0.6.x. `updateFrom` already refuses both directions (`:274-286`); add the tests.
- **No fifth system file.** The wireless config lives in RAM. An older card 2 therefore still restores all four files from the backup on the unit and sweeps the own folder (`R/installer/uninstall.sh:226-233,313-318`).
- **procman:** new start path `funk` beside `kette` in `START_PATHS` (`:41`), with a fourth replacement for the PhoneServer line. `checkProcmanStartPath` expects 4 lines (`:257`). Add a CRC room test.
- **Payload:** `libmst2_eu_bt.so`, `ipod-transport-mst2bt.so`, `mst2-eu-wl`. They are added in `build-stage.cjs:348-369,412-433`, `install.sh:60,194-197,322-327,376-383,606-615,730-739`, `uninstall.sh:54,285`, `test/install-beta25.test.cjs:113`, `test/update.test.cjs:19-20`. Keys are letters only.
- **Guard:** an own-process test for PhoneServer and the core name `PhoneServer` in `dcc_boot.h:201`. A new allow-list in `verify.sh` for `devctl`, `spawn`, `pthread_*`.
- **Menu:** `MenuSettings.TABLE` row `feat-wlan` with the three values off / measure / on, default off. `MenuCatalog` rows; status row `status.wireless` through `MenuBridge.status()`. 24 text files regenerated, and the key counts raised (`test/menu-languages.test.cjs:15`, `MenuSettingsCheck.java:235`). PhoneServer starts before the HMI restores the menu, so the bt part polls the switch and never reads it only once.
- **Uninstall:** only plain files `/persistence/mst2-eu-wl*`. Nothing is written to the radio's own stores, and the hotspot is never switched or changed by us.
- **Rehearsals** (`R/tools/rehearse-install.sh`): cross-line refusal both ways, a 0.5 card 2 on a 0.6 install, the new persistence files gone, the optional payload present and absent.
- **Before every push:** `N/host_test.sh` and the CMake tests.

## E. UNKNOWNs, most likely chain-stoppers first

1. **C300 and the serial commands (S05).** Check: search `20170328_UGZZF_X1A1A_C300.mot` for a command table containing 0x0407 and 0x0409 next to each other, then look for 0x6205 in the same table.
2. **Persistence of 0x6205 (S06).** No readback exists. PhoneServer sends its service masks at every start (`enabling ALPS services 0x%08x instance %d`), which hints at a volatile module; this is INFERRED only. Under the owner's rule S06 stays NOTSENT_PERSIST until this is settled, or the owner accepts the restore to 0x1101 as the way back. This needs his decision.
3. **Control service and start request (S19, S20).** In no file of the project; `carplay-ctrl` occurs 0 times in `FW/`. Check: the owner's permission for one documentation lookup.
4. **AirPlay 210.81 without cable (S21).** Check: strings of `FW/lib/libAirPlay.so` for feature bits and the transport names next to `WiFi`.
5. **Does the HMI open the CarPlay screen without MediaHandler's cable request?** (V4.) Check: strings of `CarPlayServices` and `MIBHMI.jar` for the request path.
6. **Transport type value and slot arguments (S10, S13).** Check: disassemble the callers of slot +0x1c in the driver and `usbhost_init`.
7. **Config key spelling (S15, S16).** Check: disassemble `wifi_acc_config_info` (0x283c0) and the `ipod_cfg_find` arguments at 0xd3d8.
8. **PhoneServer's reaction to serial function 1 from an iPhone (S07, S08).** It may treat it as a phone-book channel. Check: disassemble around `BT_authorizeRsp`.
9. **`setEnv` timing and procman `-x10` (S18).** Check: disassemble `setEnv` callers; read the procman usage text in STDF.
10. **Our bundle reading the WLAN profile (S14).** Check: class names `DSIWLAN` in `MIBHMI.jar`.
11. **Apple chip sharing with a cable session (S12).** Avoided by rule: wireless stops while a cable session is active.
12. **Meaning of `devctl` 0x503-0x505, and message boundaries (S03).** Check: disassemble `ugzzf_io_devctl` (0xa40c).
13. **P0883D and P0891D.** File sizes are equal for P0883D; contents were not compared. Check: SHA-256 of the six files.

## F. Build order

1. Branch, version rule, name, update tests.
2. `dcc_wl.h` with journal, codes and ladder, plus `wl_host.c`. Prove each test by breaking the code once.
3. `dcc_hif.h` and `dcc_ring.h` with host tests, including address masking.
4. `bt_tap.c` in measure mode only (S01-S04), with the off-is-silent test.
5. Start path `funk`, payload lists, installer, uninstall, rehearsals, CRC room.
6. Menu switch, status line, languages.
7. Sending side of the bt part (S05-S09, S23) with the persistence table.
8. Transport plug-in and `mst2-eu-wl` (S10-S13).
9. Config generator and `WlanProfile.java` (S14-S17), with the privacy tests.
10. `airplay_net.c` and the finder (S18-S21).
11. Arrow and cluster path (S22).
12. `diagnose.cjs` section, logger card lists, docs. Full test run; no card and no ZIP without the owner's word.

A first car run with the switch on "measure" settles S02-S04 and unknowns 8 and 12 without sending anything.
