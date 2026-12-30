# Protection against boot loops and foreign processes (from beta.14), levels of the CarPlay hooks (from beta.18)

**Archive: full text as of beta.38, kept for reference; parts describe older versions. / Archiv: Volltext Stand beta.38, zum Nachschlagen; Teile beschreiben ältere Fassungen.** Deutsch: [weiter unten](#deutsch).

**Honest status (beta.25):** the boot protection (beta.14) and the levels of the CarPlay hooks (from beta.18, section further down) **have run in vehicle tests**: in tests 3 to 5 and in the runs beta.18 to beta.24 in the project owner's vehicle
`/persistence` was writable, the journal was written (with `fsync` and read-back), confirmed (at the end of every run beta.18 to beta.24 the journal said `J1 O 00 - 5483`) and found again at the following boots; the levels went up and down there
(beta.19: 0 → 1 → 2 → 3; beta.18 and beta.21: one level down after two short connections; from beta.22 a fresh installation starts at level 3).
**Never seen in a car:** the **tripping** of the boot protection (phase T), level X, re-arming with the card (`mst2-eu-rearm`), the duration of `fsync` and the behaviour on a power loss in the middle of a write.
Tripping is **checked on a computer only** (host tests with a mock file system, installer rehearsals on a mock file tree). What is new in **beta.25** (repeated confirmation, visible tripping,
the persistent off switch on the Java side as well) is **checked on a computer only** and has not run in any radio. Everything is built so that, when in doubt, it does **nothing** (the radio then runs factory CarPlay) and never becomes an
additional source of faults. The uninstall card stays the way back.

## Why

A fault in one of our parts can make the radio restart. The hooks are loaded on **every** boot, so a fault hit early in a boot repeats forever (a "boot loop"). The protection marks of beta.11
(`dcc_guard.h`) live in RAM and are gone after a reset; the SD kill switch only helps when the radio gets far enough. The project `perkthefox/mst2-cluster-nav` (TechniSat) had to withdraw its
version 1.1.0 because units went into a permanent reset right after installing; its version 1.1.1 counts boots persistently and removes the libraries from the boot after several boots without
uptime. We take the **idea**, no code.

## The trial run and the journal

- **Journal:** a file `/persistence/mst2-eu-boot.dat` with **15 bytes of text** (for example `J1 P 01 - 3F2A`): format, phase, number of boots without confirmation, reason, check value. It is the
  **only** file of the boot protection outside RAM (the levels of the CarPlay hooks from beta.18 have files of their own, see below). `/persistence` is the radio's writable partition (qnx6, eMMC); `/ffs` was deliberately **not** used because boot-critical files live there.
- **Phases:**
  - **P (trial run):** after an install (or when the journal is missing or damaged). Up to **2** boots without confirmation are allowed, the **3rd** trips.
  - **O (confirmed):** a boot of this install stayed up long enough. Up to **3** boots without confirmation are allowed, the **4th** trips.
  - **T (tripped):** too many boots in a row without confirmation. **Every part stays off** until the install is renewed or the journal is removed. **T never lifts by itself:** the phase survives every restart until a reinstall or until the
    file `mst2-eu-rearm` on the card has run (section "Re-arming"). The radio has no reliable clock by which it could be taken back after some time.
- **Confirmation:** the radio has run long enough. There are **two ways, the faster one wins:**
  - **Video part (native):** the worker thread confirms as soon as the **uptime of the radio** reaches `DCC_BOOT_STABLE_MS` = **120,000 ms**. What is counted is the radio's monotonic clock, that is **since the system start, not since the start of the
    own process** (a part that only starts after 100 s confirms 20 s later). Without a readable clock this way never confirms.
  - **HMI part (Java):** after **480 passes** of its loop (`CONFIRM_TICKS`; a pass takes at most 250 ms but can be cut short), that is about 2 minutes **from the start of the HMI bundle**, not from power-on.
  - Confirming writes `O 00` to the journal. The threshold is unchanged.
- **Repeated confirmation (from beta.25):** if the write of the confirmation fails (partition briefly busy, `fsync` or read-back fails) it is repeated in **both ways every 10 seconds, at most 12 attempts per process** (the first included; in the video part at the earliest 10 s after the end of the last attempt, in the HMI bundle every 40 passes). Nothing ever waits in a loop: the attempt runs in the tick the part has anyway. After that it stops and the part **says so once** ("boot confirm gave up after N attempts …", in the HMI bundle "boot confirmation given up after N tries"):
  this boot stays unconfirmed, and the next one counts one more. **If there is nothing to confirm** (no journal, phase `T`, a boot that the parts were never cleared for) the part ends after one look without repeating. There is no endless loop and no lasting additional write access.
  Up to beta.24 there was exactly **one** attempt: a single failed write left a boot unconfirmed although the radio was running, and several such boots could have tripped the protection without any defect.
  In the runs beta.18 to beta.24 that single attempt worked (the journal said `O 00` afterwards); that a repeat is ever needed has **not** been seen in a car, and the repetition itself is checked on a computer only.
- **Sequence in every boot:** the **first** part to start (in whatever process) takes a lock file in RAM, reads the journal, counts this boot and writes it (with `fsync` and read-back) **before any part acts**.
  All other parts only read the result (`/dev/shmem/mst2-eu-boot-state`) and wait at most 1.5 s for the deciding part; with no answer they stay out of the way.
- **Tripping:** the journal gets phase `T`, and `/dev/shmem/mst2-eu-disable` is created (the same switch as the kill switch). Parts already running stand down at their next decision, the HMI part does nothing.
  The radio then runs as without the project; the installed files stay until the uninstall.
  **From beta.25 the tripping is visible** (next section): up to beta.24 it stayed silent, and a tester could only tell from the missing function that the protection had tripped.
- **Without a usable journal** (partition not writable, read-back fails): the parts run as before beta.14 (RAM marks and the SD kill switch only) and `/dev/shmem/mst2-eu-boot-nojournal` says so.
  A boot is then **never** confirmed or tripped.

- **Short normal boots (AID2 build):** when the driver switches the ignition and the radio off before the 2 minutes are over, that was no crash. The HMI bundle sees it from the state of the radio ("off" and ignition off: for 1.5 s when the
  radio was on before, otherwise 10 s) and takes the count of **this** boot back (`PowerOff.java`, `Guard.takeBack`). At most **9** in a row; every confirmation sets them to zero. Phase `T` is never touched. A crash or a hanging radio does not
  get that far and counts as before. Checked on a computer only.

Example: install → boot 1 (P, 1) hangs → boot 2 (P, 2) hangs → boot 3 (P, 3 > 2) trips: the radio starts the third time **without** our parts. If a boot stays up for 2 minutes instead, `O 00` is in the journal afterwards.

## Seeing the tripping (from beta.25)

A tripped protection must not stay silent: otherwise a driver would only see that the function is missing and nobody would know why. Since beta.25 (all lines begin with `PROTECTION TRIPPED:`; the thresholds and the journal format are unchanged):

- **Boot protection tripped (phase `T`), native parts:** **one** line per process and boot (not at every pass; the parts run in several processes, so there are several lines per boot), in the log `/dev/shmem/mst2-eu-rgi.log` (there with the prefix `guard boot:`) and in the
  shared event log `/dev/shmem/mst2-eu-stage-events.log` (which stops at 24000 bytes; the line is in the breaker's own log in any case); the SD logger copies both (`hook_mst2-eu-rgi.log`, `hook_mst2-eu-stage-events.log`). The process that decides names the reason: "boot N in a row did not stay up: every part off now, journal phase T (reinstall or rearm file ends it)"
  (at the tripping; if the journal could not be written it says "every part off for THIS boot (journal not written)": only this boot stays off) or "journal phase T (earlier boot, boots counted: N): every part stays off, reinstall or rearm file ends it" (every later boot); the other processes: "the boot-loop breaker holds every part off in this boot (decided by the first process, journal phase T)". **These lines live in RAM**
  (gone after switch-off) but come into being again at **every** boot with phase `T`.
- **Boot protection tripped, HMI bundle (Java):** one event line "PROTECTION TRIPPED: boot-loop breaker, all parts off" per run of the bundle in the event log, plus the counter `protection_tripped_seen=1` in `hook_mst2-eu-stage-hmi.txt`. The bundle only reads the journal for it.
- **Level X (hooks switched off):** one line "PROTECTION TRIPPED: CarPlay hooks off …" in the **persistent** level log `/persistence/mst2-eu-ap.log` (with `fsync`; copy as `protokoll_ap.txt`) and in the event log: **once** when the level falls to `X`, and once at every start of the `airplay` process as long as `X` stands.
  This line may exceed the limit of 12,000 bytes by at most 400 bytes so that a full log cannot swallow it.
- **No tripping, so no line:** the kill switch on the card, `/dev/shmem/mst2-eu-disable` by hand and `/persistence/mst2-eu-off` are **the owner's switches**, not a tripping of the protection.
- **Diagnosis:** `node tools/diagnose.cjs` puts the section "Schutz" (protection; steps `p1` and `p2`) **right at the start** of the report of every run, before any step of the chain. `p1` says "PROTECTION TRIPPED: all parts off" (FAIL; boot protection, shown by phase `T` in `journal_boot.txt`, `hook_mst2-eu-boot-state` = 0,
  a line `PROTECTION TRIPPED` or the emergency file `hook_mst2-eu-disable`), "PROTECTION TRIPPED: CarPlay hooks off (level X), the other parts run" (FAIL; level ladder, shown by level `X` in `journal_ap.txt` or `protokoll_ap.txt`), "Protection not tripped" (PASS) or "Protection: unknown (files missing)" (UNKNOWN);
  with a note on what to do (section "Re-arming"). `p2` shows whether the confirmation of the boot worked or was given up. Details: [`DIAGNOSE.md`](DIAGNOSE.md). If the journal files are missing from the folder, the diagnosis does **not** say the protection has not tripped, but "unknown".
- **For the driver:** if after an installation every effect is suddenly missing (map, arrows, cluster unchanged, even on a connection that worked before), that is a reason to send back the folder `mst2d-carplay-aid` and to look at `journal_boot.txt`:
  if it says `T`, the protection has tripped; it is **not a defect of the radio**.
- **Not seen in a car:** the tripping itself has never occurred in a vehicle; the lines, the diagnosis row and the behaviour after tripping are checked on a computer only.

## Kill switch: four paths, on both sides (from beta.25)

Each of these paths makes **all parts** stand down (the radio then runs as without the project). They are checked on the **native** side (all four libraries via `dcc_guard.h`) **and** on the **Java** side (`Guard.killed()` in the HMI bundle, every 2 seconds):

| Path | Stays after switch-off? | Effective from | Note |
|---|---|---|---|
| `/dev/shmem/mst2-eu-disable` | no (RAM) | at once, at the parts' next decision | the same switch that the tripping (phase `T`) creates |
| `/sdc0/mst2-eu-disable` | as long as the card is inserted | already at the start | root of the card, not the subfolder |
| `/sdc1/mst2-eu-disable` | as long as the card is inserted | already at the start | as above, second card slot |
| `/persistence/mst2-eu-off` | **yes, without a card** | at the start and at every decision | to be created by hand only; the project **never** creates it and only opens it to check; the uninstall removes it |

The fourth path is **new in beta.25** (up to beta.24 neither side knew it) and applies the same on the native and the Java side: whoever creates `/persistence/mst2-eu-off` switches off hooks, video part, start part **and** the HMI bundle,
not just one of them. **Not checked in a radio:** that the fourth path works in a car (host tests and the Java model test only).

## Own process only

A child process inherits `LD_PRELOAD` from its parent, so our library is loaded there too. Beta.14 therefore checks **first** whether the process is the one the part was built for: each part asks via
`dlopen(NULL)` and `dlsym` whether the program has a symbol that **no other program of the firmware** defines (checked against all 397 executables and libraries of the target firmware). See the table
in the German part. In any other process the part does nothing and leaves every mark alone. If the lookup itself cannot work (`dlopen(NULL)` fails or `dlsym(…, "open")` finds nothing), the process counts as the
right one (behaviour as before). Escape: a file `mst2-eu-any-process` in the main folder of the SD card turns the check off. That such child processes exist and used to cause false strikes is **a suspicion**, not a finding
(not shown in any tester log).

## What is touched

The record of the last drive (AID2 build: `/persistence/mst2-eu-drive.log` and `….log.1`, at most 200 KB together, written when the ignition goes off and at breaks, at most every 5 minutes and 6 times per start; **removed** by the uninstaller).
The journal (15 bytes, `/persistence/mst2-eu-boot.dat`; one write per boot plus one on confirmation, from beta.25 only on a failure up to 12 attempts 10 s apart, then nothing more; **removed** by the installer and the uninstaller), the level journal (19 bytes, `/persistence/mst2-eu-ap.dat`, from beta.18;
one write per process start and two per phone connection, with `fsync` and read-back; **removed** by the installer and the uninstaller), the level log (text, `/persistence/mst2-eu-ap.log` and `….log.1`, from beta.18; appended, at most 12,000 bytes per file (from beta.25 plus at most 400 bytes for the line `PROTECTION TRIPPED` when the level falls to `X`);
**removed** by the uninstaller, the installer leaves it), the persistent off switch (`/persistence/mst2-eu-off`, from beta.25 also on the Java side; **only checked** by opening and closing, never created or written; **removed** by the uninstaller if present), a probe file `/persistence/.mst2-write-test` (installer only, deleted at once) and RAM files (`/dev/shmem/mst2-eu-boot-lock`, `-state`, `-nojournal`, `mst2-eu-disable`, and the `PROTECTION TRIPPED` lines in `mst2-eu-rgi.log` and `mst2-eu-stage-events.log`).
Nothing else, nothing in `/ffs`. The installer checks **before any change** that `/persistence` exists **and** is
writable and aborts otherwise (nothing changed, no backup made). Exception: with a file `schutz-optional.txt` in the card's `mst2d-carplay-aid` folder the installation goes on **with a warning and without the boot-loop protection**.

## Re-arming

**A tripped protection (phase `T`) and a switched-off level (`X`) never lift by themselves.** There are only these two ways:

- **Reinstall** (the installer removes an old journal; uninstall first if still installed) or
- put a file `mst2-eu-rearm` into the card's `mst2d-carplay-aid` folder and repeat a boot with the SD script: it removes the journal **and the level journal** (the level log stays) and renames
the file (`mst2-eu-rearm.erledigt_…`). The next boot is a trial run again, and the CarPlay hooks start at the start level again (since beta.22: level 3).

**Not seen in a car:** re-arming with a real card (rehearsals on a computer only).

## Levels of the CarPlay hooks (from beta.18)

**Reason:** in beta.17 the CarPlay hooks acted in a radio for the first time, and the CarPlay connection broke off ([`FAHRZEUGTESTS.md`](FAHRZEUGTESTS.md), test 5). The boot protection above does not help there: the radio does not
restart, only the phone's connection fails, and nothing told the next start that the last attempt went wrong. The rule since then: **factory CarPlay always works first.** Our change is switched on in levels, and every level has
to survive a real connection first.

| Level | What the hooks do |
|---|---|
| **0** | installed, but only watching: every answer stays the factory's, only numbers are recorded |
| **1** | description of the second display as schema A (appended to the factory list), stream 111 is received, `showUI` and `forceKeyFrame` are sent |
| **2** | as 1, plus the start message 0x5200 (iAP2) from a thread of its own |
| **3** | as 2, plus the map options in the request (`showETA`, `showSpeedLimit`, `maneuverLayout`) |
| **X** | off: the hooks are not installed at all (the state of beta.16) |

- **Journal:** `/persistence/mst2-eu-ap.dat`, **19 bytes of text**, for example `A1 1 3 0 0 07 6FD2`: format, level of the **next** connection, ceiling, strikes, open (1 = an attempt is running and not yet judged), number of starts with hooks,
  check value (16 bit; a deviation at any position is refused). Written with `fsync` and read-back.
- **An attempt is one connection of the phone:** it begins with the first `/info` or `SETUP` (the journal says "open" **before** any answer is changed) and ends with the teardown of the whole session.
  - **good:** the connection stayed up at least **15 seconds** (or ended after that): the strikes are cleared and the next connection runs one level higher, as long as the ceiling (default 3) is not reached.
  - **bad:** the phone ended the connection sooner: one strike.
  - **open:** a process starts and finds "open" in the journal: the last attempt never ended (crash, reset, power lost): one strike.
  - **two strikes in a row** take the level down by **one** (3 → 2 → 1 → 0 → X; after every step the strikes count from zero again), and that level becomes the new ceiling (`dcc_ap_apply` in `dcc_ap.h`). From level 3 to X
    that is **eight bad attempts in a row** with no good connection in between. Nothing goes back up by itself except after a good attempt below the ceiling; a reinstall (or `mst2-eu-rearm`) starts at the start level again.
  - **Healing (AID2 build):** below a lowered ceiling good connections are counted (`DCC_AP_HEAL` in `dcc_ap.h`); the **sixth** raises level and ceiling by one, on probation: **one** bad attempt there takes them back at once.
    `X` (off) never heals by itself. Checked on a computer only.
  - **A level always applies to the next connection,** never in the middle of one.
- **A fresh installation has started at level 3 since beta.22** (`DCC_AP_START_LEVEL '3'` in `dcc_ap.h`), no longer at level 0. In beta.18 to beta.21 it started at level 0 (the first connection only watched) and rose by one level with every good
  connection so that a failure always belonged to exactly one level; in beta.19 that ran like this in the car (0 → 1 → 2 → 3, every connection good). Since beta.22 even the **first** connection runs with all interventions (schema A, stream 111, sender 0x5200, map options).
  The protection before that is the ladder downwards (two strikes, one level lower) and the boot protection above. The host test of the ladder (`ap_host.c`) sets the start level to 0 for itself and keeps testing the levels one by one.
- **Without a usable journal at the start** (neither readable **nor** writable) the hooks are **not installed at all**; the radio runs factory CarPlay (log line "the attempt journal cannot be read and written"). If the journal fails only in
  the middle of a run, the running connection stays at level 0 (nothing changes) and recording stops.
- **Two short connections** (under 15 s) **lower the level by one.** The radio cannot tell whether the phone drops the connection because of a fault in the hooks or because the plug wobbles, the cable briefly loses contact or the phone is pulled early:
  a **cable wobble counts like a fault.** That is unchanged and **intended** (better back once too early), but frankly a weakness: two wobbles step down, and because "up" is only reached again after a good connection below the ceiling (the ceiling is then the lower level),
  the level stays lower until a reinstall or `mst2-eu-rearm`. Measured in the vehicle: in the runs beta.18 and beta.21 two connections of only 0 to 2 s each took the level from 1 to 0 (whether a cable wobble or something else is not shown). Important for testers: keep every connection up for at least 1 minute.
- **Level X is a one-way street:** at X the hooks are no longer installed at all, so there can be no good connection that would lift it. Only a reinstall or `mst2-eu-rearm` helps (see "Re-arming"). **X has not occurred in any vehicle run.**
  From beta.25 reaching X is visible (section "Seeing the tripping").
- **Log:** `/persistence/mst2-eu-ap.log`, lines of the form `s07 t=123456 L1 text 42`: number of starts, the radio's time in ms (0 in the start code), level according to the journal, event. Only appended and never read by us; renamed to `….log.1`
  at the start of a process once it exceeds 6,000 bytes; nothing more is written at 12,000 bytes per file (the early lines are the interesting ones); key lines are flushed with `fsync` so that they survive a reset.
- **Evidence:** the permanent logger of the SD card copies the journal and both log files (`journal_ap.txt`, `protokoll_ap.txt`, `protokoll_ap_alt.txt`) and, after a crash, saves the **core files from `/persistence/coredumps`**
  (limited: 16 MB per file, 64 MB in total, at most 20 files, duplicates are recognised; notes in `abstuerze.txt`; reading and copying only, nothing is deleted on the radio). `node tools/diagnose.cjs` shows the row
  "Levels of the CarPlay hooks (journal)".
- **What the levels do not catch:** a crash of the `airplay` process on the very first call of a hook is only seen by the next start ("open" in the journal); the damage is limited to at most two aborted connections **per level** (level 3 to X: at most eight if the fault sits in all levels; if it lies only in the interventions of level 3, it is over after two connections at level 2). A boot loop that
  could come out of it is caught by the boot protection above; the kill switch and the uninstall card stay independent of all this.
- **Run in the vehicle:** the journal is written and read inside the `airplay` process (runs beta.18 to beta.24: `journal_ap.txt` and `protokoll_ap.txt` came back), the 15 s limit was applied (good attempts are recorded with "seconds 15", bad ones with 0 to 13 s; whether 15 s is the right limit remains an assumption),
  the levels moved up and down (see above), and from beta.22 the start level 3 ran in three runs without a strike. **Not seen in a radio:** level X, a drop below level 0, an "open" attempt after a crash or power loss,
  re-arming (`mst2-eu-rearm`) and the duration of the writes. The way back stays the uninstall card.
- **Checked (computer only):** `native/delphi-qnx/test/ap_host.c` (107 checks up to beta.24, more from beta.25: building and reading the record with four fixed vectors, every single falsified byte at all 19 positions, lengths 0 to 22, the ladder, strikes, open attempts,
  wrap of the clock, rotation and limits of the log, failures of the file system), diagnosis tests with the same vectors, rehearsals of the installer and the SD cards (re-arming, logger, saving of the core files, uninstall).

## What the log shows

In RAM `/dev/shmem/mst2-eu-rgi.log` (the permanent logger copies it as `hook_mst2-eu-rgi.log`), lines `guard <part>: …`: `trial boot counted` / `boot counted`, `boot confirmed (stayed up)`,
`too many boots in a row that did not stay up: breaker tripped, every part off`, `breaker tripped earlier: every part stays off`, `no usable journal: …`, `not the program this part is made for (child process): pass-through`.
From beta.25 the line `PROTECTION TRIPPED: …` takes the place of `too many boots in a row …` and `breaker tripped earlier …` (once per process and boot, see "Seeing the tripping"); the old wordings no longer exist.
New are also `boot confirm failed, trying again every 10 s (at most 12 attempts)`, `boot confirm worked after an earlier failed attempt` and `boot confirm gave up after N attempts …` (the repeated confirmation; in the video part also the counters `boot_confirm_tries` and `boot_confirm_state` in `hook_mst2-eu-stage-gate.txt`, in the HMI bundle `boot_confirm_tries` and `boot_confirm_gave_up`).
The permanent logger also copies the journal itself as `journal_boot.txt` into the run folder.

## Limits and what is not checked

- **Shown in a vehicle (runs beta.18 to beta.24):** `/persistence` is writable at run time, the boot journal is written and says `O 00` after the confirmation, the confirmation ran (counter `boot_confirmed=1` in the HMI bundle in all runs, and in beta.19, 22, 23 and 24 also the line `guard boot: boot confirmed (stayed up)` of the native part;
  which of the two ways wrote first cannot be read from that), and the "own process" check answers (child processes pass by with the pass-through lines).
- **Never seen or measured in a radio:** the **tripping** (phase `T`) and re-arming with the card; the **duration of `fsync`** during library loading and in the hook threads (the call has no time limit and has never been measured); the behaviour on a
  **power loss** in the middle of a write (according to the code a damaged journal is refused and the protection starts with a trial run again; not observed in a radio); that the journal survives a reset has not been checked on purpose; free space, size and wear of `/persistence`.
  Any of these assumptions can be wrong.
- **A fault before the first journal write** (in the loader, before our code runs) is **not** caught. Only the uninstall card helps there. This includes a hook library that is missing or cannot be loaded (the loader then aborts the process before
  `main()`; with `-r` in `procman_core.cfg` it starts again at once), and **the line in `procman_core.cfg` then points to nothing**. That does not arise in the installer's planned sequence (it copies the libraries **before** the line in `procman_core.cfg`
  and removes them only afterwards on the way back) but would be conceivable after a **partial update of the radio** (see below).
- **Note for updates of the radio [assumption, not checked]:** **run the uninstall card before every radio update.** The assumption: an update that replaces only the apps partition (`/extbin/apps`) and leaves `/etc/procman_core.cfg` on the other side
  would leave the lines pointing at libraries that are then missing. Whether such partial updates exist is not shown; the uninstall card does no harm without an update either.
- **False tripping is possible:** several short boots in a row (each under 2 minutes: ignition on and off again) count as unconfirmed; in the trial run three of them already trip (four after a confirmation). The radio then runs as without the project
  (safe, but without the function), and **silently and permanently** until a reinstall or `mst2-eu-rearm`; from beta.25 it is at least visible (see above). That is intended: better off once too early than a loop. **Rule for the driver:** after the installation, no more than **two** short boots
  (under 2 minutes) in a row; before the next start let the radio run for at least 2 minutes. The thresholds have deliberately not been changed.
- **The working Delphi system** also uses persistent files (small one-digit counters under `/persistence`) and a persistent off switch `/persistence/mst2-eu-off`, according to our analysis of its scripts (**not** checked in the program itself). It is not "RAM only";
  the difference is that, according to our analysis, nothing there switches off permanently by itself, whereas with us phase `T` and level `X` stay until a reinstall or `mst2-eu-rearm`. That is our deliberate caution; for drivers without Telnet access and without a card it is also the biggest weakness.
- **If neither the HMI part nor the video part runs** (for example because the Java bundle is not loaded), a boot is never confirmed and the project switches itself off after 3 boots. Also intended, and visible in the log.
- The protection does not prevent a fault, it **limits the consequences**: at most 2 (trial) or 3 (confirmed) failed boots.
- Whether it helps with the earlier failure (the radio dropped out after some minutes with an iPhone connected) is open: there the radio ran longer than 2 minutes first and would have been confirmed.

## Checked (computer only)

`native/delphi-qnx/test/boot_host.c` (over 50 checks with a mock file system, including failure cases; from beta.25 also the repetition of the confirmation: due from 120 s uptime, a pause of 10 s also across the wrap of the 32-bit clock, 12 attempts and then giving up, reported exactly once, "nothing to confirm" ends after one look,
and the `PROTECTION TRIPPED` lines per process with their whole wording), `ap_host.c` (additionally: wording and once-only of the line when the level falls to X, no tripping at levels 0 to 3, the reserve of 400 bytes with a full log), `guard_host.c` (four kill paths),
the Java test `hmi/test/…/Check.java` with the same check-value vectors as the C side (from beta.25 additionally: four kill files, the decision of one confirmation attempt, the schedule "first attempt at 480, then every 40 passes, at most 12", the line at phase `T`). The number of checks has not been recounted here. **None of it has run in a radio.** Installer rehearsal
`tools/rehearse-install.sh` (mksh and dash, three environments): an old journal is removed, missing or read-only storage aborts before any change, `schutz-optional.txt` lets it go on with a warning, the uninstall removes the
journal and leaves the unit byte-identical to before.

---

<a id="deutsch"></a>

# Schutz vor Boot-Schleifen und fremden Prozessen (ab beta.14), Stufen der CarPlay-Haken (ab beta.18)

**Ehrlicher Stand (beta.25):** Der Boot-Schutz (beta.14) und die Stufen der CarPlay-Haken (ab beta.18, Abschnitt weiter unten) sind **in Fahrzeugtests gelaufen**: in den Tests 3 bis 5 und in den Läufen beta.18 bis beta.24
im Fahrzeug des Projekteigners war `/persistence` beschreibbar, das Journal wurde geschrieben (mit `fsync` und Rücklesen), bestätigt (am Ende jedes Laufs beta.18 bis beta.24 stand `J1 O 00 - 5483` im Journal)
und bei den folgenden Starts wiedergefunden; die Stufen sind dort gestiegen und gefallen (beta.19: 0 → 1 → 2 → 3; beta.18 und beta.21: eine Stufe zurück nach zwei kurzen Verbindungen; ab beta.22 beginnt eine frische Installation auf Stufe 3).
**Nie im Auto gesehen:** das **Auslösen** des Boot-Schutzes (Phase T), die Stufe X, das Wiederscharfschalten mit der Karte (`mst2-eu-rearm`), die Dauer von `fsync` und das Verhalten bei Stromausfall mitten im Schreiben.
Das Auslösen ist **nur am Rechner geprüft** (Host-Tests mit nachgebautem Dateisystem, Probeläufe des Installers auf einem Nachbau des Dateibaums). Was in **beta.25** neu ist (wiederholte Bestätigung, sichtbares Auslösen,
der dauerhafte Aus-Schalter auch auf der Java-Seite), ist **nur am Rechner geprüft** und in keinem Radio gelaufen. Alles ist so gebaut, dass es im Zweifel **nichts** tut (das Radio
läuft dann mit Werks-CarPlay) und nie eine zusätzliche Fehlerquelle für das Radio wird. Die Deinstallationskarte bleibt der Weg zurück.

## Wozu

Ein Fehler in einem unserer Teile kann das Radio zum Neustart bringen. Die Hooks werden bei **jedem** Start des Radios geladen, ein Fehler, der früh im Start
auftritt, wiederholt sich dann unbegrenzt (eine „Boot-Schleife"). Die Schutzmarken aus beta.11 (`dcc_guard.h`) liegen im Arbeitsspeicher und sind nach einem Reset
weg; der Kill-Switch auf der SD-Karte hilft nur, wenn das Radio weit genug kommt. Das Projekt `perkthefox/mst2-cluster-nav` (TechniSat) musste seine Version 1.1.0
zurückziehen, weil Einheiten direkt nach der Installation in einen Dauer-Reset gingen; seine Version 1.1.1 zählt die Starts dauerhaft und nimmt die Bibliotheken
nach mehreren Starts ohne Laufzeit aus dem Start. Wir übernehmen die **Idee**, keinen Code.

## Der Probelauf und das Journal

- **Journal:** eine Datei `/persistence/mst2-eu-boot.dat` mit **15 Byte Text** (zum Beispiel `J1 P 01 - 3F2A`): Format, Phase, Zahl der Starts ohne Bestätigung, Grund,
  Prüfwert. Es ist die **einzige** Datei des Boot-Schutzes außerhalb des Arbeitsspeichers (die Stufen der CarPlay-Haken ab beta.18 haben eigene Dateien, siehe unten). `/persistence` ist die beschreibbare Partition des Radios (qnx6, eMMC);
  `/ffs` wurde bewusst **nicht** genommen, weil dort startkritische Dateien liegen.
- **Phasen:**
  - **P (Probelauf):** nach der Installation (oder wenn das Journal fehlt oder beschädigt ist). Bis zu **2** Starts ohne Bestätigung sind erlaubt, der **3.** löst aus.
  - **O (bestätigt):** ein Start dieser Installation hat lange genug durchgehalten. Bis zu **3** Starts ohne Bestätigung sind erlaubt, der **4.** löst aus.
  - **T (ausgelöst):** zu viele Starts hintereinander ohne Bestätigung. **Alle Teile bleiben aus**, bis neu installiert oder das Journal entfernt wird. **T hebt sich nie von allein auf:** die Phase bleibt über jeden
    Neustart stehen, bis zur Neuinstallation oder bis die Datei `mst2-eu-rearm` auf der Karte gelaufen ist (Abschnitt „Wieder scharf schalten"). Das Radio hat keine verlässliche Uhr, nach der man sie zeitlich zurücknehmen könnte.
- **Bestätigung:** das Radio ist lange genug gelaufen. Es gibt **zwei Wege, der schnellere gewinnt:**
  - **Videoteil (nativ):** der Arbeits-Faden bestätigt, sobald die **Betriebszeit des Radios** `DCC_BOOT_STABLE_MS` = **120 000 ms** erreicht hat. Gezählt wird die monotone Uhr des Radios, also **seit dem Systemstart, nicht seit dem
    Start des eigenen Prozesses** (ein Teil, der erst nach 100 s startet, bestätigt schon 20 s später). Ohne lesbare Uhr bestätigt dieser Weg nie.
  - **HMI-Teil (Java):** nach **480 Durchläufen** seiner Schleife (`CONFIRM_TICKS`; ein Durchlauf dauert höchstens 250 ms, kann aber verkürzt werden), also etwa 2 Minuten **ab dem Start des HMI-Bündels**, nicht ab dem Einschalten.
  - Die Bestätigung schreibt `O 00` ins Journal. Die Schwelle ist unverändert.
- **Wiederholte Bestätigung (ab beta.25):** misslingt der Schreibvorgang der Bestätigung (Partition kurz belegt, `fsync` oder Rücklesen scheitert), wird er in **beiden Wegen alle 10 Sekunden wiederholt, höchstens 12 Versuche je Prozess** (den ersten eingerechnet; im Videoteil frühestens 10 s nach dem
  Ende des letzten Versuchs, im HMI-Bündel alle 40 Durchläufe). Gewartet wird nie in einer Schleife: der Versuch läuft im Takt, den der Teil ohnehin hat. Danach ist Schluss und der Teil **sagt es einmal** („boot confirm gave up after N attempts …", im HMI-Bündel „boot confirmation given up after N tries"):
  dieser Start bleibt unbestätigt, und der nächste zählt einen mehr. **Gibt es nichts zu bestätigen** (kein Journal, Phase `T`, ein Start, den die Teile gar nicht freigegeben haben), endet der Teil nach einem Blick, ohne zu wiederholen. Es entsteht keine Dauerschleife und kein dauerhafter zusätzlicher Schreibzugriff. Bis beta.24 gab es genau **einen** Versuch: ein einziger misslungener Schreibvorgang ließ einen Start unbestätigt, obwohl das Radio lief, und mehrere solche Starts hätten den Schutz
  ohne Defekt auslösen können. In den Läufen beta.18 bis beta.24 hat dieser einzige Versuch geklappt (im Journal stand danach `O 00`); dass eine Wiederholung je nötig wird, ist **nicht** im Auto beobachtet, und die Wiederholung selbst ist nur am Rechner geprüft.
- **Ablauf in jedem Start:** der **erste** Teil, der im Start losläuft (in welchem Prozess auch immer), nimmt eine Sperrdatei im Arbeitsspeicher, liest das Journal, zählt den
  Start und schreibt ihn (mit `fsync` und Rücklesen) **bevor irgendein Teil etwas tut**. Alle anderen Teile lesen nur das Ergebnis (`/dev/shmem/mst2-eu-boot-state`)
  und warten höchstens 1,5 s auf den entscheidenden Teil; kommt keine Antwort, bleiben sie aus dem Weg.
- **Auslösen:** das Journal bekommt Phase `T`, es entsteht `/dev/shmem/mst2-eu-disable` (derselbe Schalter wie der Kill-Switch). Schon laufende Teile treten bei der
  nächsten Entscheidung zurück, der HMI-Teil tut nichts mehr. Das Radio läuft dann wie ohne das Projekt; die installierten Dateien bleiben aber liegen, bis zur Deinstallation.
  **Ab beta.25 ist das Auslösen sichtbar** (nächster Abschnitt): bis beta.24 blieb es still, und ein Tester konnte nur am Fehlen der Funktion merken, dass der Schutz ausgelöst hatte.
- **Ohne brauchbares Journal** (Partition nicht beschreibbar, Rücklesen scheitert): die Teile laufen wie vor beta.14 (nur Arbeitsspeicher-Marken und SD-Kill-Switch) und
  `/dev/shmem/mst2-eu-boot-nojournal` sagt das. Ein Start wird dann **nie** bestätigt oder ausgelöst.

- **Kurze normale Starts (AID2-Bau):** schaltet der Fahrer Zündung und Radio vor den 2 Minuten aus, war das kein Absturz. Das HMI-Bündel sieht das am Zustand des Radios („aus“ und Zündung aus: 1,5 s lang, wenn das Radio
  vorher an war, sonst 10 s) und nimmt die Zählung **dieses** Starts zurück (`PowerOff.java`, `Guard.takeBack`). Höchstens **9** Rücknahmen in Folge; jede Bestätigung setzt sie auf null. Phase `T` wird nie angefasst. Ein Absturz oder ein hängendes Radio
  erreicht diese Stelle nicht und zählt wie bisher. Nur am Rechner geprüft.

Beispiel: Installation → Start 1 (P, 1) hängt → Start 2 (P, 2) hängt → Start 3 (P, 3 > 2) löst aus: das Radio startet mit dem dritten Start **ohne** unsere Teile.
Bleibt dagegen ein Start 2 Minuten oben, steht danach `O 00` im Journal.

## Das Auslösen sehen (ab beta.25)

Ein ausgelöster Schutz darf nicht still bleiben: dann sähe ein Fahrer nur, dass die Funktion fehlt, und niemand wüsste warum. Seit beta.25 gilt (alle Zeilen beginnen mit `PROTECTION TRIPPED:`; die Schwellen und das Journalformat sind unverändert):

- **Boot-Schutz ausgelöst (Phase `T`), native Teile:** **eine** Zeile je Prozess und Start (nicht bei jedem Durchlauf; die Teile laufen in mehreren Prozessen, es stehen also mehrere Zeilen je Start da), im Protokoll `/dev/shmem/mst2-eu-rgi.log` (dort mit dem Vorsatz `guard boot:`) und im
  gemeinsamen Ereignisprotokoll `/dev/shmem/mst2-eu-stage-events.log` (das bei 24000 Byte aufhört; im Protokoll des Boot-Schutzes steht die Zeile in jedem Fall); der SD-Logger kopiert beide (`hook_mst2-eu-rgi.log`, `hook_mst2-eu-stage-events.log`). Der Prozess, der entscheidet, nennt den Grund: „boot N in a row did not stay up: every part off now, journal phase T (reinstall or rearm file ends it)"
  (beim Auslösen; ließ sich das Journal nicht schreiben, steht dort „every part off for THIS boot (journal not written)": nur dieser Start bleibt aus) beziehungsweise „journal phase T (earlier boot, boots counted: N): every part stays off, reinstall or rearm file ends it" (jeder spätere Start); die anderen Prozesse: „the boot-loop breaker holds every part off in this boot (decided by the first process, journal phase T)". **Diese Zeilen liegen im Arbeitsspeicher**
  (nach dem Ausschalten weg), entstehen aber in **jedem** Start mit Phase `T` neu.
- **Boot-Schutz ausgelöst, HMI-Bündel (Java):** eine Ereigniszeile „PROTECTION TRIPPED: boot-loop breaker, all parts off" je Lauf des Bündels im Ereignisprotokoll, dazu der Zähler `protection_tripped_seen=1` in `hook_mst2-eu-stage-hmi.txt`. Das Bündel liest dafür nur das Journal.
- **Stufe X (Haken ausgeschaltet):** eine Zeile „PROTECTION TRIPPED: CarPlay hooks off …" im **dauerhaften** Stufen-Protokoll `/persistence/mst2-eu-ap.log` (mit `fsync`; Kopie als `protokoll_ap.txt`) und im Ereignisprotokoll: **einmal**, wenn die Stufe auf `X` fällt, und einmal bei jedem Start des Prozesses `airplay`, solange `X` steht.
  Diese Zeile darf die Grenze von 12 000 Byte um höchstens 400 Byte überschreiten, damit ein volles Protokoll sie nicht verschluckt.
- **Kein Auslösen, daher keine Zeile:** der Kill-Schalter auf der Karte, `/dev/shmem/mst2-eu-disable` von Hand und `/persistence/mst2-eu-off` sind **Schalter des Besitzers**, kein Auslösen des Schutzes.
- **Diagnose:** `node tools/diagnose.cjs` stellt den Abschnitt „Schutz" (Schritte `p1` und `p2`) **ganz an den Anfang** des Berichts eines jeden Laufs, noch vor allen Schritten der Kette. `p1` sagt „SCHUTZ AUSGELOEST: alle Teile aus" (FAIL; Boot-Schutz, belegt durch Phase `T` in `journal_boot.txt`, `hook_mst2-eu-boot-state` = 0,
  eine Zeile `PROTECTION TRIPPED` oder die Notfalldatei `hook_mst2-eu-disable`), „SCHUTZ AUSGELOEST: CarPlay-Haken aus (Stufe X), die uebrigen Teile laufen" (FAIL; Stufenleiter, belegt durch Stufe `X` in `journal_ap.txt` oder `protokoll_ap.txt`), „Schutz nicht ausgeloest" (PASS) oder „Schutz: unbekannt (Dateien fehlen)" (UNKNOWN);
  mit einem Hinweis, was zu tun ist (Abschnitt „Wieder scharf schalten"). `p2` zeigt, ob die Bestätigung des Starts gelang oder aufgegeben wurde. Einzelheiten: [`DIAGNOSE.md`](DIAGNOSE.md). Fehlen die Journal-Dateien im Ordner, sagt die Diagnose **nicht**, der Schutz habe nicht ausgelöst, sondern „unbekannt".
- **Für den Fahrer** gilt: fehlt nach einer Installation plötzlich jede Wirkung (Karte, Pfeile, Kombi unverändert, auch bei einer Verbindung, die vorher ging), ist das ein Grund, den Ordner `mst2d-carplay-aid` zurückzuschicken und
  `journal_boot.txt` anzusehen: steht dort `T`, hat der Schutz ausgelöst, es ist **kein Defekt des Radios**.
- **Nicht im Auto gesehen:** das Auslösen selbst ist nie im Fahrzeug aufgetreten; die Zeilen, die Diagnosezeile und das Verhalten nach dem Auslösen sind nur am Rechner geprüft.

## Kill-Schalter: vier Wege, auf beiden Seiten (ab beta.25)

Jeder dieser Pfade lässt **alle Teile** zurücktreten (das Radio läuft dann wie ohne das Projekt). Geprüft wird auf der **nativen** Seite (alle vier Bibliotheken über `dcc_guard.h`) **und** auf der **Java-Seite** (`Guard.killed()` im HMI-Bündel, alle 2 Sekunden):

| Pfad | Bleibt nach dem Ausschalten? | Wirkt ab | Hinweis |
|---|---|---|---|
| `/dev/shmem/mst2-eu-disable` | nein (Arbeitsspeicher) | sofort, bei der nächsten Entscheidung der Teile | derselbe Schalter, den auch das Auslösen (Phase `T`) anlegt |
| `/sdc0/mst2-eu-disable` | solange die Karte steckt | schon beim Start | Wurzel der Karte, nicht der Unterordner |
| `/sdc1/mst2-eu-disable` | solange die Karte steckt | schon beim Start | wie oben, zweiter Kartenplatz |
| `/persistence/mst2-eu-off` | **ja, ohne Karte** | beim Start und bei jeder Entscheidung | nur von Hand anzulegen; das Projekt legt ihn **nie** an und öffnet ihn nur zum Prüfen; die Deinstallation entfernt ihn |

Der vierte Pfad ist **neu in beta.25** (bis beta.24 kannte ihn keine Seite) und gilt auf der nativen und der Java-Seite gleich: wer `/persistence/mst2-eu-off` anlegt, schaltet Haken, Videoteil, Startteil **und** das HMI-Bündel ab,
nicht nur einen Teil davon. **Nicht im Radio geprüft:** dass der vierte Pfad im Auto wirkt (nur Host-Tests und der Java-Modelltest).

## Nur im eigenen Prozess

Ein Kindprozess erbt `LD_PRELOAD` seines Elternprozesses, unsere Bibliothek wird dort mitgeladen. Beta.14 prüft deshalb **zuerst**, ob der Prozess der ist, für den der Teil
gebaut wurde: jeder Teil fragt per `dlopen(NULL)` und `dlsym`, ob das Programm ein Symbol besitzt, das **kein anderes Programm der Firmware** definiert (gegen alle 397 ausführbaren
Dateien und Bibliotheken der Ziel-Firmware geprüft):

| Teil | Programm | Symbol (gekürzt) |
|---|---|---|
| Video | `NavigationServer` | `_ZTV24EV_GetNavSWVersionNumber` |
| CarPlay | `CarPlay` | `_Z22Callback_SessionFailed…` |
| Start | `MediaHandler` | `_ZN19PersistenceSqFacade10mpInstanceE` (teilt die ganze App-Familie, geladen wird nur dort) |
| iPod | `mm-ipod` | `ipod_main` |

In jedem anderen Prozess tut der Teil nichts und lässt jede Marke in Ruhe. Kann die Abfrage selbst nicht arbeiten (`dlopen(NULL)` scheitert oder `dlsym(…, "open")` findet nichts), gilt der
Prozess als der richtige (Verhalten wie vorher). Ausweg: eine Datei `mst2-eu-any-process` im Hauptordner der SD-Karte schaltet die Prüfung ab.
Dass es solche Kindprozesse gibt und sie früher falsche Strikes auslösten, ist **ein Verdacht**, kein Befund (in keinem Tester-Protokoll belegt).

## Was angefasst wird

| Was | Wo | Wann |
|---|---|---|
| Journal (15 Byte) | `/persistence/mst2-eu-boot.dat` | je Start 1 Schreibvorgang, bei der Bestätigung noch einer (ab beta.25 nur bei einem Fehlschlag bis zu 12 Versuche im Abstand von 10 s, danach nichts mehr); vom Installer und Deinstaller **entfernt** |
| Stufen-Journal (19 Byte, ab beta.18) | `/persistence/mst2-eu-ap.dat` | je Start des Prozesses 1 Schreibvorgang, je Verbindung des Telefons 2 (`fsync`, Rücklesen); vom Installer und Deinstaller **entfernt** |
| Stufen-Protokoll (Text, ab beta.18) | `/persistence/mst2-eu-ap.log`, `…log.1` | angehängt, höchstens 12 000 Byte je Datei (ab beta.25 dazu höchstens 400 Byte für die Zeile `PROTECTION TRIPPED`, wenn die Stufe auf `X` fällt); vom Deinstaller **entfernt** (der Installer lässt es stehen) |
| Fahrtaufzeichnung (AID2-Bau) | `/persistence/mst2-eu-drive.log`, `….log.1` | höchstens 200 KB zusammen; beim Ausschalten der Zündung und bei Abbrüchen, höchstens alle 5 Minuten und 6-mal je Start; vom Deinstaller **entfernt** |
| Aus-Schalter (ab beta.25 auch in Java) | `/persistence/mst2-eu-off` | **nur geprüft** (öffnen und schließen), nie angelegt oder geschrieben; vom Deinstaller **entfernt**, falls vorhanden |
| Probedatei | `/persistence/.mst2-write-test` | nur im Installer, sofort wieder gelöscht |
| Arbeitsspeicher | `/dev/shmem/mst2-eu-boot-lock`, `-state`, `-nojournal`, `mst2-eu-disable` (und die Zeilen `PROTECTION TRIPPED` in `mst2-eu-rgi.log` und `mst2-eu-stage-events.log`) | je Start |

Sonst nichts, auch nicht in `/ffs`. Der Installer prüft **vor jeder Änderung**, ob `/persistence` vorhanden **und** beschreibbar ist, und bricht sonst ab (nichts geändert, keine
Sicherung angelegt). Ausnahme: liegt im Ordner `mst2d-carplay-aid` der Karte eine Datei `schutz-optional.txt`, geht die Installation **mit Warnung und ohne Boot-Schleifen-Schutz** weiter.

## Wieder scharf schalten

**Ein ausgelöster Schutz (Phase `T`) und eine abgeschaltete Stufe (`X`) heben sich nie von allein auf.** Es gibt nur diese beiden Wege:

- **Neu installieren** (der Installer entfernt ein altes Journal; vorher deinstallieren, wenn noch installiert) oder
- die Datei `mst2-eu-rearm` in den Ordner `mst2d-carplay-aid` der Karte legen und den Start mit der Karte „install" (oder einer anderen Aktion) wiederholen: das Skript entfernt das
  Journal **und das Stufen-Journal** (das Stufen-Protokoll bleibt) und benennt die Datei um (`mst2-eu-rearm.erledigt_…`). Der nächste Start ist wieder ein Probelauf, und die CarPlay-Haken beginnen wieder bei der Startstufe (seit beta.22: Stufe 3).

**Nicht im Auto gesehen:** das Wiederscharfschalten mit der echten Karte (nur Probeläufe am Rechner).

## Stufen der CarPlay-Haken (ab beta.18)

**Anlass:** in beta.17 wirkten die CarPlay-Haken zum ersten Mal in einem Radio, und die CarPlay-Verbindung brach ab ([`FAHRZEUGTESTS.md`](FAHRZEUGTESTS.md), Test 5). Der Boot-Schutz oben hilft dagegen nicht: das Radio
startet dabei nicht neu, nur die Verbindung des Telefons scheitert, und nichts sagte dem nächsten Start, dass der letzte Versuch schiefging. Regel seitdem: **das Werks-CarPlay geht immer zuerst.** Unser Eingriff
wird in Stufen zugeschaltet, und jede Stufe muss erst eine echte Verbindung überstehen.

| Stufe | Was die Haken tun |
|---|---|
| **0** | eingebaut, aber nur Beobachten: jede Antwort bleibt die des Werks, es werden nur Zahlen aufgezeichnet |
| **1** | Beschreibung der zweiten Anzeige nach Schema A (an die Werkliste angehängt), Strom 111 wird empfangen, `showUI` und `forceKeyFrame` werden gesendet |
| **2** | wie 1, dazu die Start-Nachricht 0x5200 (iAP2) aus einem eigenen Faden |
| **3** | wie 2, dazu die Karten-Optionen in der Anforderung (`showETA`, `showSpeedLimit`, `maneuverLayout`) |
| **X** | aus: die Haken werden gar nicht eingebaut (Zustand wie beta.16) |

- **Journal:** `/persistence/mst2-eu-ap.dat`, **19 Byte Text**, zum Beispiel `A1 1 3 0 0 07 6FD2`: Format, Stufe der **nächsten** Verbindung, Obergrenze, Fehlpunkte, offen (1 = ein Versuch läuft und ist nicht beurteilt), Zahl der Starts mit Haken,
  Prüfwert (16 Bit; jede Abweichung an irgendeiner Stelle wird abgelehnt). Geschrieben mit `fsync` und Rücklesen.
- **Ein Versuch ist eine Verbindung des Telefons:** sie beginnt mit dem ersten `/info` oder `SETUP` (das Journal sagt „offen", **bevor** eine Antwort verändert wird) und endet mit dem Abbau der ganzen Sitzung.
  - **gut:** die Verbindung hielt mindestens **15 Sekunden** (oder endete danach): die Fehlpunkte werden gelöscht, die nächste Verbindung läuft eine Stufe höher, solange die Obergrenze (Voreinstellung 3) nicht erreicht ist.
  - **schlecht:** das Telefon beendete die Verbindung früher: ein Fehlpunkt.
  - **offen:** ein Prozess startet und findet „offen" im Journal: der letzte Versuch ist nie zu Ende gegangen (Absturz, Reset, Strom weg): ein Fehlpunkt.
  - **zwei Fehlpunkte in Folge** nehmen die Stufe um **eine** zurück (3 → 2 → 1 → 0 → X; nach jedem Schritt zählen die Fehlpunkte wieder von null), und diese Stufe wird die neue Obergrenze (`dcc_ap_apply` in `dcc_ap.h`). Von Stufe 3 bis X
    sind das also **acht schlechte Versuche in Folge** ohne eine gute Verbindung dazwischen. Nichts geht von allein wieder hoch außer nach einem guten Versuch unterhalb der Obergrenze; eine Neuinstallation (oder `mst2-eu-rearm`) fängt wieder bei der Startstufe an.
  - **Heilung (AID2-Bau):** unter einer gesenkten Obergrenze werden gute Verbindungen gezählt (`DCC_AP_HEAL` in `dcc_ap.h`); die **sechste** hebt Stufe und Obergrenze um eins, auf Probe: **ein** schlechter Versuch dort nimmt sie sofort wieder
    zurück. `X` (aus) heilt nicht von allein. Nur am Rechner geprüft.
  - **Eine Stufe gilt immer erst für die nächste Verbindung,** nie mitten in einer.
- **Eine frische Installation beginnt seit beta.22 auf Stufe 3** (`DCC_AP_START_LEVEL '3'` in `dcc_ap.h`), nicht mehr auf Stufe 0. In beta.18 bis beta.21 begann sie auf Stufe 0 (die erste Verbindung beobachtete nur) und stieg mit jeder guten Verbindung
  um eine Stufe, damit ein Fehler immer zu genau einer Stufe gehörte; in beta.19 ist das im Auto so gelaufen (0 → 1 → 2 → 3, jede Verbindung gut). Seit beta.22 läuft schon die **erste** Verbindung mit allen Eingriffen (Schema A, Strom 111, Sender 0x5200, Karten-Optionen).
  Der Schutz davor ist die Leiter nach unten (zwei Fehlpunkte, eine Stufe tiefer) und der Boot-Schutz oben. Der Host-Test der Leiter (`ap_host.c`) setzt die Startstufe für sich auf 0 und prüft die Stufen weiter einzeln.
- **Ohne brauchbares Journal beim Start** (nicht lesbar **und** nicht beschreibbar) werden die Haken **gar nicht eingebaut**; das Radio fährt Werks-CarPlay (Protokollzeile „the attempt journal cannot be read and written"). Fällt das Journal erst
  mitten im Lauf aus, bleibt die laufende Verbindung auf Stufe 0 (nichts ändert sich) und das Aufzeichnen hört auf.
- **Zwei kurze Verbindungen** (unter 15 s) **senken die Stufe um eine.** Das Radio kann nicht unterscheiden, ob das Telefon wegen eines Fehlers der Haken abbricht oder weil der Stecker wackelt, das Kabel kurz Kontakt verliert oder das Telefon früh abgezogen wird:
  ein **Kabelwackler zählt wie ein Fehler.** Das ist unverändert und **gewollt** (lieber einmal zu früh zurück), aber offen gesagt eine Schwäche: zwei Wackler stufen herunter, und weil „oben" nur nach einer guten Verbindung unterhalb der Obergrenze wieder erreicht wird (die
  Obergrenze ist dann die tiefere Stufe), bleibt die Stufe tiefer, bis neu installiert oder `mst2-eu-rearm` ausgeführt wird. Gemessen im Fahrzeug: in den Läufen beta.18 und beta.21 senkten je zwei Verbindungen von nur 0 bis 2 s Dauer die Stufe von 1 auf 0
  (ob Kabelwackler oder anderes, ist nicht belegt). Für Tester wichtig: jede Verbindung mindestens 1 Minute halten.
- **Stufe X ist eine Einbahnstraße:** auf X werden die Haken gar nicht mehr eingebaut, es kann also keine gute Verbindung mehr geben, die sie hebt. Nur Neuinstallation oder `mst2-eu-rearm` helfen (siehe „Wieder scharf schalten"). **X ist in keinem Fahrzeuglauf aufgetreten.**
  Ab beta.25 ist das Erreichen von X sichtbar (Abschnitt „Das Auslösen sehen").
- **Protokoll:** `/persistence/mst2-eu-ap.log`, Zeilen der Form `s07 t=123456 L1 Text 42`: Zahl der Starts, Zeit des Radios in ms (0 im Startcode), Stufe laut Journal, Ereignis. Nur angehängt und von uns nie gelesen; ab 6 000 Byte beim Start eines
  Prozesses nach `….log.1` umbenannt, bei 12 000 Byte je Datei wird nichts mehr geschrieben (die frühen Zeilen sind die interessanten); wichtige Zeilen werden mit `fsync` gesichert, damit sie einen Reset überstehen.
- **Beweise:** der Dauer-Logger der SD-Karte kopiert das Journal und beide Protokolldateien (`journal_ap.txt`, `protokoll_ap.txt`, `protokoll_ap_alt.txt`) und sichert bei einem Absturz die **Kerndateien aus `/persistence/coredumps`**
  (begrenzt: 16 MB je Datei, 64 MB gesamt, höchstens 20 Dateien, doppelte werden erkannt; Hinweise in `abstuerze.txt`; nur Lesen und Kopieren, nichts wird im Radio gelöscht). `node tools/diagnose.cjs` zeigt die Zeile
  „Stufen der CarPlay-Haken (Journal)".
- **Was die Stufen nicht fangen:** einen Absturz des Prozesses `airplay` beim allerersten Aufruf eines Hakens sieht erst der nächste Start („offen" im Journal); der Schaden ist auf höchstens zwei abgebrochene Verbindungen **je Stufe** begrenzt (Stufe 3 bis X: höchstens acht, solange der Fehler in allen Stufen steckt; liegt er nur in den Eingriffen der Stufe 3, ist schon nach zwei Verbindungen auf Stufe 2 Schluss damit). Eine
  Boot-Schleife, die daraus entstünde, erfasst der Boot-Schutz oben, der Kill-Switch und die Deinstallationskarte bleiben unabhängig davon.
- **Im Fahrzeug gelaufen:** das Journal wird im Prozess `airplay` geschrieben und gelesen (Läufe beta.18 bis beta.24: `journal_ap.txt` und `protokoll_ap.txt` kamen zurück), die Grenze von 15 s wurde angewendet (gute Versuche stehen mit „seconds 15", schlechte mit 0 bis 13 s; ob 15 s die richtige Grenze ist, bleibt eine Annahme),
  die Stufen haben sich hoch- und heruntergeschaltet (siehe oben), und ab beta.22 lief die Startstufe 3 in drei Läufen ohne Fehlpunkt. **Nicht im Radio gesehen:** Stufe X, ein Absinken unter Stufe 0, ein „offener" Versuch nach Absturz oder Stromausfall,
  das Wiederscharfschalten (`mst2-eu-rearm`) und die Dauer der Schreibvorgänge. Der Weg zurück bleibt die Deinstallationskarte.
- **Geprüft (nur Rechner):** `native/delphi-qnx/test/ap_host.c` (bis beta.24 107 Prüfungen, ab beta.25 mehr: Aufbau und Lesen des Satzes mit vier festen Vektoren, jede einzelne Bytefälschung an allen 19 Stellen, Längen von 0 bis 22, Stufenleiter, Fehlpunkte,
  offene Versuche, Zeitüberlauf der Uhr, Drehung und Grenzen des Protokolls, Ausfälle des Dateisystems), Diagnose-Tests mit denselben Vektoren, Probeläufe des Installers und der SD-Karten (Wieder-scharf-schalten, Logger, Sicherung der Kerndateien, Deinstallation).

## Was im Protokoll steht

Im Arbeitsspeicher `/dev/shmem/mst2-eu-rgi.log` (der Dauer-Logger kopiert ihn als `hook_mst2-eu-rgi.log`), Zeilen der Form `guard <Teil>: …`:
`trial boot counted` / `boot counted` (Start gezählt), `boot confirmed (stayed up)` (bestätigt), `too many boots in a row that did not stay up: breaker tripped, every part off` (ausgelöst),
`breaker tripped earlier: every part stays off`, `no usable journal: …` (Journal nicht brauchbar), `not the program this part is made for (child process): pass-through`.
Ab beta.25 steht an der Stelle von `too many boots in a row …` und `breaker tripped earlier …` die Zeile `PROTECTION TRIPPED: …` (einmal je Prozess und Start, siehe „Das Auslösen sehen"); die alten Wortlaute gibt es nicht mehr.
Neu sind außerdem `boot confirm failed, trying again every 10 s (at most 12 attempts)`, `boot confirm worked after an earlier failed attempt` und `boot confirm gave up after N attempts …` (die wiederholte Bestätigung; im Videoteil zusätzlich die Zähler `boot_confirm_tries` und `boot_confirm_state` in `hook_mst2-eu-stage-gate.txt`, im HMI-Bündel `boot_confirm_tries` und `boot_confirm_gave_up`).
Der Dauer-Logger kopiert außerdem das Journal selbst als `journal_boot.txt` in den Lauf-Ordner.

## Grenzen und was nicht geprüft ist

- **Im Fahrzeug belegt (Läufe beta.18 bis beta.24):** `/persistence` ist zur Laufzeit beschreibbar, das Boot-Journal wird geschrieben und steht nach der Bestätigung auf `O 00`, die Bestätigung lief (Zähler `boot_confirmed=1` im HMI-Bündel in allen Läufen, in beta.19, 22, 23 und 24 dazu die Zeile `guard boot: boot confirmed (stayed up)` des nativen Teils;
  welcher der beiden Wege zuerst schrieb, lässt sich daraus nicht lesen), und die Prüfung „eigener Prozess" antwortet (Kindprozesse laufen mit den Durchreich-Zeilen vorbei).
- **Nie im Radio gesehen oder gemessen:** das **Auslösen** (Phase `T`) und das Wiederscharfschalten mit der Karte; die **Dauer von `fsync`** im Ladevorgang und in den Hook-Fäden (es gibt keine Zeitgrenze für den Aufruf und keine Messung); das Verhalten bei
  **Stromausfall** mitten im Schreiben (ein beschädigtes Journal wird nach dem Code abgelehnt und der Schutz beginnt wieder mit einem Probelauf; im Radio nicht beobachtet); dass das Journal einen Reset übersteht, ist nicht gezielt geprüft; freier Platz, Größe und Verschleiß von `/persistence`.
  Jede dieser Annahmen kann falsch sein.
- **Ein Fehler vor dem ersten Journalschreiben** (im Lader, bevor unser Code läuft) wird **nicht** erkannt. Dagegen hilft nur die Deinstallationskarte. Dazu zählt auch eine Hook-Bibliothek, die fehlt oder nicht ladbar ist (der Lader bricht den Prozess dann vor
  `main()` ab; der Prozess startet bei `-r` in `procman_core.cfg` sofort wieder), und **die Zeile in `procman_core.cfg` verweist dann ins Leere**. Das entsteht im geplanten Ablauf des Installers nicht (er kopiert die Bibliotheken **vor** der Zeile in `procman_core.cfg`
  und nimmt sie beim Rückbau erst danach weg), wäre aber denkbar nach einem **Teil-Update des Radios** (siehe unten).
- **Hinweis für Updates des Radios [Vermutung, nicht geprüft]:** **vor jedem Radio-Update die Deinstallationskarte laufen lassen.** Die Vermutung: ein Update, das nur die Apps-Partition (`/extbin/apps`) ersetzt und `/etc/procman_core.cfg` auf der anderen Seite stehen lässt,
  würde die Zeilen auf Bibliotheken zeigen lassen, die dann fehlen. Ob es solche Teil-Updates gibt, ist nicht belegt; die Deinstallationskarte schadet auch ohne Update nicht.
- **Falsche Auslösung ist möglich:** mehrere kurze Starts hintereinander (jeweils unter 2 Minuten: Zündung ein und gleich wieder aus) zählen als nicht bestätigt. Im Probelauf lösen schon
  drei davon aus (nach einer Bestätigung vier). Dann läuft das Radio wie ohne das Projekt (sicher, aber ohne Funktion), und zwar **still und dauerhaft** bis zur Neuinstallation oder `mst2-eu-rearm`; ab beta.25 ist es wenigstens sichtbar (siehe oben). Das ist gewollt:
  lieber einmal zu früh aus als eine Schleife. **Vorgabe für den Fahrer:** nach der Installation nicht mehr als **zwei** kurze Starts (unter 2 Minuten) hintereinander; vor dem nächsten Start das Radio mindestens 2 Minuten laufen lassen. Die Schwellen sind absichtlich nicht geändert worden.
- **Das funktionierende Delphi-System** arbeitet nach unserer Analyse der Skripte (am Programm selbst **nicht** geprüft) ebenfalls mit dauerhaften Dateien (kleine Ein-Ziffer-Zähler unter `/persistence`) und mit einem dauerhaften Aus-Schalter `/persistence/mst2-eu-off`. Es ist also nicht „nur Arbeitsspeicher";
  der Unterschied ist, dass nach unserer Analyse dort nichts davon von allein dauerhaft abschaltet, während bei uns Phase `T` und Stufe `X` bis zur Neuinstallation oder `mst2-eu-rearm` bleiben. Das ist unsere bewusste Vorsicht; für Fahrer ohne Telnet-Zugang und ohne Karte ist es zugleich die größte Schwäche.
- **Startet weder der HMI-Teil noch der Videoteil** (zum Beispiel weil das Java-Bundle nicht geladen wird), wird nie bestätigt und das Projekt schaltet sich nach 3 Starts ab. Auch das ist gewollt und im Protokoll zu sehen.
- Der Schutz verhindert keinen Fehler, er **begrenzt die Folgen**: höchstens 2 (Probelauf) beziehungsweise 3 (bestätigt) fehlgeschlagene Starts.
- Ob der Schutz bei dem früheren Ausfall (Radio fiel mit angeschlossenem iPhone nach einigen Minuten aus) hilft, ist offen: dort lief das Radio ja zuerst mehr als 2 Minuten und wäre bestätigt gewesen.

## Geprüft (nur Rechner)

- `native/delphi-qnx/test/boot_host.c` (über 50 Prüfungen mit nachgebautem Dateisystem, auch Fehlerfälle; ab beta.25 zusätzlich die Wiederholung der Bestätigung: Fälligkeit ab 120 s Betriebszeit, Pause von 10 s auch über den Überlauf der 32-Bit-Uhr, 12 Versuche und dann Aufgeben genau einmal gemeldet, „nichts zu bestätigen" endet nach einem Blick,
  und die Zeilen `PROTECTION TRIPPED` je Prozess mit ihrem ganzen Wortlaut), `ap_host.c` (zusätzlich: Wortlaut und Einmaligkeit der Zeile beim Fallen auf Stufe X, kein Auslösen bei Stufe 0 bis 3, die Reserve von 400 Byte bei vollem Protokoll), `guard_host.c` (vier Kill-Pfade),
  Java-Test `hmi/test/…/Check.java` mit denselben Prüfwert-Vektoren wie die C-Seite (ab beta.25 zusätzlich: vier Kill-Dateien, Entscheidung eines Bestätigungsversuchs, Takt „erster Versuch bei 480, dann alle 40 Durchläufe, höchstens 12", Zeile bei Phase `T`). Die Zahl der Prüfungen ist hier nicht neu gezählt. **Nichts davon ist in einem Radio gelaufen.**
- Probelauf `tools/rehearse-install.sh` (mksh und dash, drei Umgebungen): altes Journal wird entfernt, fehlender oder schreibgeschützter Speicher bricht vor jeder Änderung ab, `schutz-optional.txt` lässt
  mit Warnung weitermachen, Deinstallation entfernt das Journal, Gerät danach byteidentisch wie vorher.
