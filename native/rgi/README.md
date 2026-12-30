# Routenführungs-Kern / Route-guidance core

**English first – die deutsche Fassung steht weiter unten: [Deutsch](#deutsch).**

Portable C99 parsing and session logic for CarPlay Route Guidance Information (RGI). It validates frames and TLVs,
maintains atomic route state, decides by time whether the guidance is shown, and prepares the iAP2 Identify declarations used by the Delphi
hook.

**Origin:** up to beta.24 `dcc_route.c`, `dcc_log.c`, `dcc_rgi.c`, `dcc_identify.c` and the headers were byte-identical to two MIT forks; in beta.25 `dcc_route.c`/`.h`, `relay.c` and the tests are partly substantially rewritten, and files of our own were added (`dcc_hold.*`, `dcc_switch.h`, `dcc_trace.h`, `rgi_start.c`). Exact statements and copyright lines: [`../../NOTICE`](../../NOTICE); overview of the whole path: [`../../docs/PFEILE.md`](../../docs/PFEILE.md).

```sh
cmake -S native/rgi -B build/rgi
cmake --build build/rgi
ctest --test-dir build/rgi --output-on-failure
```

## Parts

| File | Job |
|---|---|
| `src/dcc_rgi.c` | validate frames and TLVs (0x5200..0x5204), find fields, `dcc_field_known` |
| `src/dcc_route.c` | route model, atomic (an error changes nothing), snapshot for the state file |
| `src/dcc_log.c` | reader of the iAP2 driver log: `CTRL[...]` frames and two text marks, the same in every split |
| `src/dcc_hold.c` | time logic as pure functions with an injected clock (32 bit, wrap-safe) and the guard (`DccGuide`) |
| `include/dcc_switch.h` | decision for the arrow switch (when to read, what a character means), pure, no file access |
| `include/dcc_trace.h` | line format of the numbers-only trace, pure, no libc |
| `../delphi-qnx/src/relay.c` | loop in the radio: reads the log, calls the guard, writes state file, markers, counters, trace; reads the switch |
| `../delphi-qnx/src/rgi_start.c` | sender of the 0x5200 request (in the CarPlay process); reads the switch |

## State file `/dev/shmem/mst2-eu-rgi.state` [host tests only, UNPROVEN in the radio]

`key=value` lines in this order, written in place (no rename):
`active, state(0..6), type, angle, lht, roads, dist, step, street, after, rtt, dest, eta, mstate, junction, lanes=N, lane0..laneN-1`.
While `active=0` only `active=0` and `state=N` are in it (no churn for the reader). Values outside what the HMI reader accepts (an angle
beyond +-1000, an ETA above 99999999999) are skipped as a field in the relay already.

| Value | Meaning |
|---|---|
| `rtt` | remaining time in s; -1 unknown. 0 counts as unknown when the SAME message carries no remaining distance above 0 (the phone sends 0 before it has a route; the distance of an older message does not count). 0 with a remaining distance above 0 in the same message is a real 0 |
| `eta` | arrival (epoch, s); only valid when `rtt>0` and the distance is known, else -1 |

On the `rtt` rule [read from files, recording of the first drive]: the first message with state 1 carries `rtt` 0, an arrival time equal to the
phone clock's "now", and no remaining distance; the next message carries `rtt` and distance, and its arrival time minus `rtt` is exactly the "now"
of the first. The rule therefore holds whether or not an arrival time comes with it (it is a superset of that pattern). The HMI reader
(`Snapshot.timeKnown`) expects the same: known is `rtt>0` or (`rtt==0` and distance known); with the rule in the relay no false 0 arrives there.
Only rebuilt synthetically, UNPROVEN in the radio: the test `beta19_test` (message 11 gives -1, message 12 gives 1020).
| `after` | street after the current maneuver (0x5202, field 4 of the CURRENT maneuver) |
| `mstate` | maneuver state 0..255, -1 unknown; `junction` -1/0/1 |

### When is `active=1`? (pure functions in `dcc_hold.h`, the clock is injected)

`active=1` exactly when the route is known AND (state 1, OR state 5 and at most `DCC_REROUTE_HOLD_MS` since the last state 1, OR state 2
and at most `DCC_ARRIVE_SHOW_MS` since the arrival) AND at most `DCC_HIDE_MS` since the last 0x5201. State 0 is not dropped at once
(`DCC_END_HOLD_MS`) and only forgotten after `DCC_END_FORGET_MS`. States 3/4/6: not shown, route and cache stay.
The constants are in the table above; limits are inclusive (45000 ms: still shown, 45001: hidden). The clock may wrap (49.7 days), a step
back counts as "no time passed", after a very long silence the verdict stays "hidden" (the ages saturate, no revival).
**Silence never clears the route or the cache**, it only hides. They are cleared only on: a new session / log restart,
`DCC_END_FORGET_MS` in state 0, or a recognisably new route (state 0 -> other, the first non-empty list names index 0, and before the pause the
drive was at an index > 0: the maneuvers stored BEFORE the pause go; a flicker of state 0 inside a drive changes nothing). The new-route
rule is the relay's reading of the contract text [assumption].

Why: the phone sends 0x5202 once per index and 0x5201 only about every 5 s while the car stands (5.0 to 5.25 s, with one gap of 9.5 s; delta clock of the recording of the first drive). The old idle loop in the
relay cleared the whole route after about 5 s without a 0x5201, so arrow and angle were gone [read from files: recording of the first drive;
the sequence is a SYNTHETIC rebuild in `tests/fixture_beta19.h`, no measurement data is in the repository].

## Markers and counters

Markers (`/dev/shmem/`, a small text each): `mst2-eu-rgi-seen` (`1` from the first valid 0x52xx message of the session, else `0`),
`mst2-eu-rgi-loc` (`1` once `[FFFB] LocationInformation` appeared in the iAP2 log in this session, else `0`),
`mst2-eu-rgi-session` (running session number, decimal, from 1).

The markers are written IN PLACE (no truncation first): no reader sees an empty file in between. Only when the new text is shorter than the old one
(the session number after the wrap) the file is truncated and written again. On a new session the order is `loc`, `session`, `seen`: the sender
notices the new number only when `loc` and `seen` are already reset. If a write fails (file can not be opened or written) the relay counts it
(`marker_write_failed`), remembers the marker and tries again in the idle pass about every 0.8 s until it works; an old value stays until then. A
session number that is already in the file when the relay starts (mm-ipod was restarted in the same boot) is continued (old + 1; with a missing or
empty file, no digit at the start, 0, 999999999 or more, or more than 9 digits: 1), so that the sender notices the change reliably.

**Session boundary** (decision of the relay, [read from files] in six recorded logs, UNPROVEN in the radio with this build):
`[1D00] StartIdentification` appears exactly once in each of the six logs, long before the first `[FFFB] LocationInformation`, as the first iAP2
message of the link (each log holds exactly one link); the first one after the start of the relay or of the log belongs to the session that is
already running, every further one starts a new session. The relay reads the log from byte 0, so this assumption also holds when it starts later
than the driver. A second `StartIdentification` in the same log (re-identification, replug) appears in none of the logs: UNPROVEN. A new session
also starts when the log gets shorter (mm-ipod restarted) or has to be opened again (also UNPROVEN: logs up to 0.8 MB are never cut; if the driver
cuts a running log, route and cache are lost). Limit: if the log is cut AND grows beyond the old read position before the next idle check, this is not noticed.

Counters in `/dev/shmem/mst2-eu-stage-rgi.txt` (stage `rgi`, `dcc_stage.h`; uint32 values): see the German list above (the names are the contract; new:
`switch_off_active`, `switch_changes`, `marker_write_failed`, `trace_clears`).
`route_messages_not_applied` counts only 0x5201, 0x5202 and 0x5204 that the decoder accepted and the route model refused anyway (also a component that
is not ours). Own 0x5200 (`own_5200_seen`) and 0x5203 (`rx_5203`) count neither as applied nor as not applied. Always
`rx_5201 + rx_5202 + rx_5204 == route_messages_applied + route_messages_not_applied` (the host tests check it in every run). `route_active` is what
is shown (switch and time logic together), not the state of the model. The sender counts `switch_off_active` and `switch_changes` as well, in its own
file `/dev/shmem/mst2-eu-stage-rgisend.txt` (stage `rgisend`).
`state_seq` is the last up to 8 changes of RouteGuidanceState (newest last) as ONE number: a leading 1, then one digit per change
(`103603161` = 0 3 6 0 3 1 6 1; the 1 keeps a leading 0). At most `166666666`.

The counter file is written at most every 1.6 s while something counted, and every 12.8 s for the byte counter alone; events (file
`mst2-eu-stage-events.log`) are rare: log opened, first location report of the radio, first applied message, new session.

## Arrow chain switch `/dev/shmem/mst2-eu-feat-arrows` [host tests only, UNPROVEN in the radio]

A small RAM file. When its FIRST character is `0` the arrow chain is OFF; any other file, an empty file and a missing file mean ON (decision in
`include/dcc_switch.h`). Relay and sender read it at most once per second (the clock of the respective process, 32 bit, wrap-safe; a clock that
steps back reads at once), without blocking (`open`, a 1-byte `read`, `close`).

| Part | Effect when OFF |
|---|---|
| Relay | Publishes `active=0` (the state file holds only `active=0` and `state=N`). Route, cache and time logic stay untouched, the relay keeps reading and decoding; after ON the arrow is back at once with the cache from before. Counter `switch_off_active=1`, `route_active=0` |
| Sender (`rgi_start.c`) | Sends no 0x5200, like `nosend`; counter `switch_off_active=1`. After ON it asks again (the session and the waiting state keep running, an old `loc=1` counts) |

Both count every change (`switch_changes`; a file that already says `0` at the first read is a change). The shared event log gets lines for at most
the first 6 (relay) and 4 (sender) changes; every change is in the relay's trace.

Limits: if `open` fails (for example too many open files) this can not be told from "file missing" without `errno`: a short ON is then possible
[assumption]. If only the `read` fails, the last verdict stays. Who writes the file is not part of this core.

## Numbers-only trace `/dev/shmem/mst2-eu-rgi.trace` [host tests only, UNPROVEN in the radio]

One line per event, NUMBERS ONLY (no text, no coordinates, no street names: of a text only its length is in it; the test `trace_test` feeds texts
with digits, separators and control characters and checks that no byte of them reaches the line).

```
t=<ms since relay start> m=<5201|5202|5204|E> s= i= ty= an= d= st= r= D= ln= tl=<street>,<after> a=<0|1>[ e=<code> v=<number>]
```

| Field | Meaning |
|---|---|
| `m` | message 5201, 5202, 5204; `E` for an event line |
| `s i ty an d st r D ln` | state, current index, type of the current maneuver, angle, distance, step, remaining time, remaining distance, lane count (unknown: -1, angle 1000) |
| `tl` | length of the street and of the street after it in bytes (never the text) |
| `a` | 1 when shown (switch and time logic together), else 0 |
| `e`, `v` | only with `m=E`: event and number (with `5` the session number, else 0) |

Event codes: `1` hide (silence), `2` state 0 ends the guidance, `3` cache forgotten, `4` new route, `5` new session, `6` first location report of the session,
`7` switch OFF, `8` switch ON. A line is written for every applied 0x5202 and 0x5204, for every 0x5201 with a new state, new index or new type, for the first
0x5201 of a session, and as a sign of life for every 10th 0x5201 (by `rx_5201`).

The file holds at most 16 KiB (`DCC_TRACE_LIMIT`). When a line would pass that, the same file is EMPTIED (no rename: that did not work in the radio) and starts
again with a line `R t=<ms> k=1 n=<number of clears since the relay started> c=<radio clock ms>`; counter `trace_clears`. At the start of the relay `R t=0 k=0 n=0 c=<radio clock ms>`
is APPENDED (not truncated): the trace survives a restart of mm-ipod, `k=0` marks it. Writing the trace file may fail without touching anything else
(state file, markers and counters stay the same).

Loss on a clear: 16 KiB are about 170 to 230 lines [assumption from the line format, not measured]. How many minutes that is depends on the message rate and has not been measured: the sign of life comes after every 10th 0x5201, so about every 50 s when standing (a 0x5201 about every 5 s), about every 10 s at one 0x5201 per second; lines for every 0x5202 and 0x5204 and for every change of state, index or type come on top. The SD logger
(template `delphi_aktion.sh.vorlage` of the SD installer) copies every `/dev/shmem/mst2-eu-*` as `hook_*` every 5 to 15 s and overwrites the same file doing so: the
history from before a clear is NOT on the card afterwards [read from files, the loop in that template].

## Tolerance

A value out of range (type above 53, state above 6, lane status above 2, angle beyond +-1000, unknown field id) skips ONLY that field and counts
`fields_ignored`. Frame and length errors (and a wrong field width or invalid UTF-8) reject the whole message, which then changes nothing.
A repeated field id 0 (addressing) is evaluated. The maneuver cache holds 16 entries (ring; the current maneuver and the current lane window are never pushed out).

## Tests (all on the host, no proof for the radio)

`core_test`, `identify_test`, `log_test` (marks in every split, order, near misses), `route_test` (model, tolerance, lanes also before the
0x5201, caches, 40000 damaged frames), `hold_test` (every limit on both sides, wrap, step back, guard), `beta19_test` (SYNTHETIC rebuild of the
first drive, 32 messages, a 9.2 s gap on the time axis of the rebuild (the real delta clock shows 9.5 s); `rtt` 0 without a distance in the same message gives -1), `trace_test` (exact lines, numbers at their limits, buffer
overflow gives 0, text does not get through), `switch_test` (when to read, what a character means, clock wrap and step) and, in
`native/delphi-qnx/host_test.sh`, `relay_host` (the real loop with a fake file system and clock: state file, markers in order and in place, a failing
write, continuing session number, the switch in every form and once per second, trace with its limit and clearing, counter invariant, clock wrap) and
`rgi_start_host` (sender: nothing sent while OFF, at once after ON, read at most once per second, counters).

Sanitizer run (host only; the files and the clock of the host tests are fakes, so they are renamed with `-DSAN_BUILD` and the test runs as an ordinary
program): `clang -std=gnu99 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-builtin -DSAN_BUILD -I... -c
native/delphi-qnx/test/relay_host.c` (likewise `rgi_start_host.c` and the tests of this folder with `src/*.c`), then link without `-fsanitize` against
GCC's runtime (`-L/usr/lib/gcc/<target>/12 -lasan -lubsan`), because the clang of the build image has no runtime of its own.

---

<a id="deutsch"></a>

Portable C99-Auswertung und Sitzungslogik für CarPlay Route Guidance Information (RGI). Prüft Rahmen und TLVs, führt einen
atomaren Routenzustand, entscheidet nach Zeit, ob die Führung gezeigt wird, und bereitet die iAP2-Identify-Angaben für den
Delphi-Hook vor.

**Herkunft:** bis beta.24 stimmten `dcc_route.c`, `dcc_log.c`, `dcc_rgi.c`, `dcc_identify.c` und die Köpfe byteweise mit zwei MIT-Forks überein; in beta.25 sind `dcc_route.c`/`.h`, `relay.c` und die Tests zum Teil wesentlich neu geschrieben, dazu kamen eigene Dateien (`dcc_hold.*`, `dcc_switch.h`, `dcc_trace.h`, `rgi_start.c`). Genaue Angaben und Urheberrechtszeilen: [`../../NOTICE`](../../NOTICE); Überblick des ganzen Weges: [`../../docs/PFEILE.md`](../../docs/PFEILE.md).

```sh
cmake -S native/rgi -B build/rgi
cmake --build build/rgi
ctest --test-dir build/rgi --output-on-failure
```

## Bausteine

| Datei | Aufgabe |
|---|---|
| `src/dcc_rgi.c` | Rahmen und TLVs prüfen (0x5200..0x5204), Felder finden, `dcc_field_known` |
| `src/dcc_route.c` | Routenmodell, atomar (ein Fehler ändert nichts), Schnappschuss für die Zustandsdatei |
| `src/dcc_log.c` | Leser des iAP2-Treiberlogs: `CTRL[...]`-Rahmen und zwei Textmarken, in jedem Split gleich |
| `src/dcc_hold.c` | Zeitlogik als reine Funktionen mit eingespeister Uhr (32 Bit, Überlauf-fest) und der Wächter (`DccGuide`) |
| `include/dcc_switch.h` | Entscheidung über den Pfeil-Abschalter (wann lesen, was ein gelesenes Zeichen heißt), rein, ohne Dateizugriff |
| `include/dcc_trace.h` | Zeilenformat der Zahlen-Spur (nur Zahlen), rein, ohne libc |
| `../delphi-qnx/src/relay.c` | Schleife im Radio: liest das Log, ruft den Wächter, schreibt Zustandsdatei, Marker, Zähler, Spur; liest den Abschalter |
| `../delphi-qnx/src/rgi_start.c` | Sender der 0x5200-Anfrage (im CarPlay-Prozess); liest den Abschalter |

## Zustandsdatei `/dev/shmem/mst2-eu-rgi.state` [nur Host-Tests, im Radio UNBELEGT]

`key=value`-Zeilen in dieser Reihenfolge, an Ort und Stelle geschrieben (kein Umbenennen):
`active, state(0..6), type, angle, lht, roads, dist, step, street, after, rtt, dest, eta, mstate, junction, lanes=N, lane0..laneN-1`.
Ist `active=0`, stehen nur `active=0` und `state=N` darin (kein Rauschen für den Leser). Werte außerhalb dessen, was der
HMI-Leser annimmt (zum Beispiel Winkel über +-1000, ETA über 99999999999), werden schon im Relay als Feld übersprungen.

| Wert | Bedeutung |
|---|---|
| `rtt` | Restzeit in s; -1 unbekannt. 0 gilt als unbekannt, wenn DIESELBE Nachricht keine Restdistanz größer 0 trägt (das Telefon sendet vor der Berechnung 0; die Restdistanz einer älteren Nachricht zählt dafür nicht). 0 mit Restdistanz größer 0 in derselben Nachricht ist eine echte 0 |
| `eta` | Ankunft (Epoche, s); nur gültig, wenn `rtt>0` und die Distanz bekannt ist, sonst -1 |

Zur `rtt`-Regel [aus Datei gelesen, Aufzeichnung der ersten Fahrt]: Die erste Nachricht mit Zustand 1 trägt `rtt` 0, eine Ankunftszeit, die
der Telefon-Uhr "jetzt" entspricht, und keine Restdistanz; die nächste Nachricht trägt `rtt` und Distanz, und ihre Ankunftszeit minus `rtt`
ist genau die "jetzt"-Zeit der ersten. Die Regel gilt deshalb unabhängig davon, ob eine Ankunftszeit mitkommt (sie ist eine Obermenge dieses
Musters). Der HMI-Leser (`Snapshot.timeKnown`) erwartet dasselbe: bekannt ist `rtt>0` oder (`rtt==0` und Distanz bekannt); mit der
Regel im Relay kommt dort keine falsche 0 an. Mit der Fahrt nur nachgebaut, im Radio UNBELEGT: der Test `beta19_test` (Nachricht 11 gibt -1,
Nachricht 12 gibt 1020).
| `after` | Straße nach dem aktuellen Manöver (0x5202, Feld 4 des AKTUELLEN Manövers) |
| `mstate` | Manöverzustand 0..255, -1 unbekannt; `junction` -1/0/1 |

### Wann ist `active=1`? (reine Funktionen in `dcc_hold.h`, Uhr wird eingespeist)

`active=1` genau dann, wenn die Route bekannt ist UND (Zustand 1, ODER Zustand 5 und höchstens `DCC_REROUTE_HOLD_MS` seit dem
letzten Zustand 1, ODER Zustand 2 und höchstens `DCC_ARRIVE_SHOW_MS` seit der Ankunft) UND höchstens `DCC_HIDE_MS` seit der
letzten 0x5201. Zustand 0 wird nicht sofort fallen gelassen (`DCC_END_HOLD_MS`), vergessen wird er erst nach `DCC_END_FORGET_MS`.
Zustände 3/4/6: nicht gezeigt, Route und Cache bleiben.

| Konstante | ms |
|---|---|
| `DCC_HIDE_MS` | 45000 |
| `DCC_END_HOLD_MS` | 3000 |
| `DCC_END_FORGET_MS` | 30000 |
| `DCC_REROUTE_HOLD_MS` | 20000 |
| `DCC_ARRIVE_SHOW_MS` | 5000 |
| `DCC_EMPTY_LIST_MS` | 3000 (leere ManeuverCurrentList: das aktuelle Manöver wird einmal verworfen) |

Grenzen sind einschließlich (45000 ms: noch gezeigt, 45001: versteckt). Die Uhr darf überlaufen (49,7 Tage), ein Sprung zurück
zählt als "keine Zeit vergangen", nach sehr langer Stille bleibt der Zustand "versteckt" (die Alter sättigen, keine Wiederbelebung).
**Stille löscht nie Route oder Cache**, sie versteckt nur. Gelöscht wird nur bei: neuer Sitzung / Neustart des Logs,
`DCC_END_FORGET_MS` im Zustand 0 oder einer erkennbar neuen Route (Zustand 0 -> anderer, die erste nicht leere Liste nennt
Index 0, vorher stand die Fahrt bei Index > 0: dann fallen die Manöver, die VOR der Pause gespeichert wurden; ein Flackern von
Zustand 0 in der Fahrt ändert nichts). Die Regel für die neue Route ist die Auslegung des Vertragstexts durch das Relay [Vermutung].

Warum: Das iPhone sendet 0x5202 nur einmal je Index und 0x5201 im Stand nur etwa alle 5 s (5,0 bis 5,25 s, mit einer Lücke von 9,5 s; Deltauhr der Aufzeichnung der ersten Fahrt). Der alte Leerlauf
im Relay räumte nach etwa 5 s ohne 0x5201 die ganze Route weg, dann fehlten Pfeil und Winkel [aus Datei gelesen: Aufzeichnung
der ersten Fahrt; Verlauf als SYNTHETISCHER Nachbau in `tests/fixture_beta19.h`, keine Messdaten im Repository].

## Marker und Zähler

Marker (`/dev/shmem/`, je ein kleiner Text):

| Datei | Inhalt |
|---|---|
| `mst2-eu-rgi-seen` | `1` ab der ersten gültigen 0x52xx-Nachricht der Sitzung, sonst `0` |
| `mst2-eu-rgi-loc` | `1`, sobald in der Sitzung `[FFFB] LocationInformation` im iAP2-Log stand, sonst `0` |
| `mst2-eu-rgi-session` | laufende Sitzungsnummer, dezimal, ab 1 |

Die Marker werden AN ORT UND STELLE geschrieben (ohne vorheriges Kürzen): kein Leser sieht eine leere Datei dazwischen. Nur wenn der neue Text
kürzer ist als der alte (die Sitzungsnummer nach dem Überlauf), wird gekürzt und neu geschrieben. Bei einer neuen Sitzung ist die Reihenfolge
`loc`, `session`, `seen`: Der Sender erkennt die neue Nummer erst, wenn `loc` und `seen` schon zurückgesetzt sind. Scheitert ein Schreiben (Datei
nicht zu öffnen oder zu schreiben), zählt das Relay es (`marker_write_failed`), merkt sich den Marker und versucht es im Leerlauf etwa alle 0,8 s
neu, bis es klappt; ein alter Wert bleibt bis dahin stehen. Eine Sitzungsnummer, die beim Start des Relays schon in der Datei steht (mm-ipod wurde im
selben Boot neu gestartet), wird fortgesetzt (alt + 1; bei fehlender oder leerer Datei, ohne Ziffer am Anfang, bei 0, bei 999999999 oder mehr oder mit mehr
als 9 Ziffern: 1), damit der Sender den Wechsel sicher bemerkt.

**Sitzungsgrenze** (Entscheidung des Relays, [aus Datei gelesen] in sechs aufgezeichneten Logs, im Radio mit diesem Stand UNBELEGT):
`[1D00] StartIdentification` steht in jedem der sechs Logs genau einmal, weit vor der ersten `[FFFB] LocationInformation`, als erste
iAP2-Nachricht der Verbindung (jedes Log hat genau eine Verbindung); das erste Vorkommen nach Start des Relays oder des Logs gehört zu
der Sitzung, die schon läuft, jedes weitere beginnt eine neue. Das Relay liest das Log ab Byte 0, deshalb gilt diese Annahme auch, wenn es
später als der Treiber startet. Ein zweites `StartIdentification` im selben Log (erneutes Anmelden, Wiedereinstecken) kommt in keinem der
Logs vor: UNBELEGT. Ebenso beginnt eine neue Sitzung, wenn das Log kürzer wird (mm-ipod hat neu gestartet) oder neu geöffnet werden muss
(auch UNBELEGT: in den Logs bis 0,8 MB wird nie gekürzt; kürzt der Treiber ein laufendes Log, gehen Route und Cache verloren).
Grenze: Wird das Log gekürzt UND wächst bis zur nächsten Leerlaufprüfung wieder über die alte Lesestelle, fällt das nicht auf.

Zähler in `/dev/shmem/mst2-eu-stage-rgi.txt` (Stage `rgi`, `dcc_stage.h`; Werte uint32):

`iap2_log_opened, iap2_log_open_failed, iap2_log_bytes_read, route_messages_applied, route_messages_not_applied (ohne eigene 0x5200 und 0x5203),
last_message_id, route_active, iap2_log_restarts, rx_5201, rx_5202, rx_5203, rx_5204, rx_52_other, own_5200_seen, last_state, loc_seen,
session_no, hidden_by_silence, ended_by_state0, forgotten_cache, new_route_detected, max_gap_5201_ms, fields_ignored,
first_rx_after_loc_ms (0 solange keiner), state_seq, switch_off_active, switch_changes, marker_write_failed, trace_clears`.

`route_messages_not_applied` zählt nur 0x5201, 0x5202 und 0x5204, die der Dekoder annahm und das Routenmodell trotzdem ablehnte (auch eine
Komponente, die nicht die unsere ist). Eigene 0x5200 (`own_5200_seen`) und 0x5203 (`rx_5203`) zählen weder als angewendet noch als nicht
angewendet. Es gilt immer `rx_5201 + rx_5202 + rx_5204 == route_messages_applied + route_messages_not_applied` (die Host-Tests prüfen das in
jedem Lauf). `route_active` ist, was gezeigt wird (Abschalter und Zeitlogik zusammen), nicht der Zustand des Modells. Der Sender zählt in seiner
Datei `/dev/shmem/mst2-eu-stage-rgisend.txt` (Stage `rgisend`) zusätzlich `switch_off_active` und `switch_changes`.

`state_seq`: die letzten bis zu 8 Wechsel des RouteGuidanceState, der neueste zuletzt, als EINE Zahl: eine führende 1, dann je Wechsel
eine Ziffer (`103603161` = 0 3 6 0 3 1 6 1; die 1 vorn hält eine führende 0). Höchstens `166666666`.

Geschrieben wird die Zähler-Datei höchstens alle 1,6 s, solange etwas gezählt hat, und alle 12,8 s allein für den Byte-Zähler; Ereignisse
(Datei `mst2-eu-stage-events.log`) gibt es nur selten: Log geöffnet, erste Ortsmeldung des Radios, erste angewendete Nachricht, neue Sitzung.

## Abschalter der Pfeilkette `/dev/shmem/mst2-eu-feat-arrows` [nur Host-Tests, im Radio UNBELEGT]

Eine kleine RAM-Datei. Ist ihr ERSTES Zeichen `0`, ist die Pfeilkette AUS; jede andere Datei, eine leere Datei und eine fehlende Datei
heißen EIN (Entscheidung in `include/dcc_switch.h`). Relay und Sender lesen sie höchstens einmal je Sekunde (Uhr des jeweiligen
Prozesses, 32 Bit, Überlauf-fest; eine zurückspringende Uhr liest sofort), ohne zu blockieren (`open`, 1 Byte `read`, `close`).

| Teil | Wirkung bei AUS |
|---|---|
| Relay | Veröffentlicht `active=0` (die Zustandsdatei enthält nur `active=0` und `state=N`). Route, Cache und Zeitlogik bleiben unberührt, das Relay liest und wertet weiter aus; nach EIN ist der Pfeil mit dem Cache von vorher sofort wieder da. Zähler `switch_off_active=1`, `route_active=0` |
| Sender (`rgi_start.c`) | Sendet keine 0x5200, wie bei `nosend`; Zähler `switch_off_active=1`. Nach EIN fragt er wieder (die Sitzung und der Wartezustand laufen weiter, ein altes `loc=1` zählt) |

Beide zählen jeden Wechsel (`switch_changes`; steht die Datei schon beim ersten Lesen auf `0`, ist das ein Wechsel). Ereignisse im
gemeinsamen Ereignislog gibt es für höchstens die ersten 6 (Relay) beziehungsweise 4 (Sender) Wechsel; jeder Wechsel steht in der Spur des Relays.

Grenzen: Scheitert das `open` (zum Beispiel zu viele offene Dateien), ist das ohne `errno` nicht von "Datei fehlt" zu unterscheiden:
ein kurzes EIN ist dann möglich [Vermutung]. Scheitert nur das `read`, bleibt das letzte Urteil stehen. Wer die Datei schreibt, ist nicht
Teil dieses Kerns.

## Zahlen-Spur `/dev/shmem/mst2-eu-rgi.trace` [nur Host-Tests, im Radio UNBELEGT]

Eine Zeile je Ereignis, NUR ZAHLEN (kein Text, keine Koordinaten, keine Straßennamen: von einem Text steht nur seine Länge darin; der Test
`trace_test` füttert Texte mit Ziffern, Trennzeichen und Steuerzeichen und prüft, dass kein Byte davon in der Zeile landet).

```
t=<ms seit Relaystart> m=<5201|5202|5204|E> s= i= ty= an= d= st= r= D= ln= tl=<Straße>,<danach> a=<0|1>[ e=<Code> v=<Zahl>]
```

| Feld | Bedeutung |
|---|---|
| `m` | Nachricht 5201, 5202, 5204; `E` für eine Ereigniszeile |
| `s i ty an d st r D ln` | Zustand, aktueller Index, Typ des aktuellen Manövers, Winkel, Abstand, Schritt, Restzeit, Restweg, Spurenzahl (unbekannt: -1, Winkel 1000) |
| `tl` | Länge der Straße und der Straße danach in Bytes (nie der Text) |
| `a` | 1, wenn gezeigt wird (Abschalter und Zeitlogik zusammen), sonst 0 |
| `e`, `v` | nur bei `m=E`: Ereignis und Zahl (bei `5` die Sitzungsnummer, sonst 0) |

Ereigniscodes: `1` verstecken (Stille), `2` Zustand 0 beendet die Führung, `3` Cache vergessen, `4` neue Route, `5` neue Sitzung, `6` erste Ortsmeldung der
Sitzung, `7` Abschalter AUS, `8` Abschalter EIN. Geschrieben wird eine Zeile für jede angewendete 0x5202 und 0x5204, für jede 0x5201 mit neuem Zustand, neuem
Index oder neuem Typ, für die erste 0x5201 einer Sitzung und als Lebenszeichen für jede 10. 0x5201 (nach `rx_5201`).

Die Datei hat höchstens 16 KiB (`DCC_TRACE_LIMIT`). Käme eine Zeile darüber hinaus, wird dieselbe Datei GELEERT (kein Umbenennen: das ging im Radio nicht)
und beginnt wieder mit einer Zeile `R t=<ms> k=1 n=<Anzahl Leerungen seit dem Start des Relays> c=<Radiouhr ms>`; Zähler `trace_clears`. Beim Start des Relays wird `R t=0 k=0 n=0 c=<Radiouhr ms>`
ANGEHÄNGT (nicht gekürzt): so überlebt die Spur einen Neustart von mm-ipod, `k=0` zeigt ihn an. Die Spur-Datei zu schreiben kann scheitern, ohne dass
etwas anderes davon betroffen ist (Zustandsdatei, Marker und Zähler bleiben gleich).

Verlust bei einer Leerung: 16 KiB sind etwa 170 bis 230 Zeilen [Vermutung aus dem Zeilenformat, nicht gemessen]. Wie viele Minuten das sind, hängt von der Meldungsrate ab und ist nicht gemessen: das Lebenszeichen kommt nach jeder 10. 0x5201, im Stand (0x5201 etwa alle 5 s) also etwa alle 50 s, bei einer 0x5201 je Sekunde etwa alle 10 s; dazu kommen die Zeilen für jede 0x5202 und 0x5204 und für jeden Wechsel von Zustand, Index oder Typ. Der SD-Logger
(Vorlage `delphi_aktion.sh.vorlage` des SD-Installers) kopiert jede `/dev/shmem/mst2-eu-*` als `hook_*` im Takt von 5 bis 15 s und überschreibt dabei
dieselbe Datei: Der Verlauf von vor einer Leerung steht danach NICHT mehr auf der Karte [aus Datei gelesen, Schleife in dieser Vorlage].

## Toleranz

Ein Wert außerhalb des Bereichs (Typ über 53, Zustand über 6, Spurstatus über 2, Winkel über +-1000, unbekannte Feld-ID) überspringt
NUR das Feld und zählt `fields_ignored`. Rahmen- und Längenfehler (und eine falsche Feldbreite oder ungültiges UTF-8) lehnen die
ganze Nachricht ab; sie ändert dann nichts. Eine wiederholte Feld-ID 0 (Adressierung) wird ausgewertet.
Der Manöver-Cache hält 16 Einträge (Ring; das aktuelle Manöver und das aktuelle Spurfenster werden nie verdrängt).

## Tests (alle auf dem Host, kein Nachweis für das Radio)

`core_test`, `identify_test`, `log_test` (Marken in jedem Split, Reihenfolge, Fast-Treffer), `route_test` (Modell, Toleranz, Spuren
auch vor der 0x5201, Caches, 40000 beschädigte Rahmen), `hold_test` (jede Grenze beider Seiten, Überlauf, Sprung zurück, Wächter),
`beta19_test` (synthetischer Nachbau der ersten Fahrt, 32 Nachrichten, Lücke 9,2 s auf der Zeitachse des Nachbaus (die echte Deltauhr zeigt 9,5 s); `rtt` 0 ohne Distanz in derselben Nachricht gibt -1),
`trace_test` (genaue Zeilen, Zahlen an den Grenzen, Pufferüberlauf gibt 0, Text kommt nicht durch), `switch_test` (wann lesen, was ein Zeichen heißt,
Überlauf und Sprung der Uhr) und, im Lauf von `native/delphi-qnx/host_test.sh`, `relay_host` (die echte Schleife mit künstlichem Dateisystem und Uhr:
Zustandsdatei, Marker in Reihenfolge und an Ort und Stelle, ein scheiterndes Schreiben, fortlaufende Sitzungsnummer, Abschalter in jeder Form und
einmal je Sekunde, Spur mit Grenze und Leerung, Zähler-Invariante, Überlauf der Uhr) und `rgi_start_host` (Sender: nichts gesendet bei AUS, danach
sofort wieder, höchstens einmal je Sekunde gelesen, Zähler).

Sanitizer-Lauf (nur Host; die Dateien und die Uhr der Hosttests sind Fälschungen, deshalb werden sie mit `-DSAN_BUILD` umbenannt und der Test
läuft als normales Programm): `clang -std=gnu99 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-builtin -DSAN_BUILD -I... -c
native/delphi-qnx/test/relay_host.c` (ebenso `rgi_start_host.c` und die Tests dieses Ordners samt `src/*.c`), dann linken ohne `-fsanitize` gegen die
Laufzeit von GCC (`-L/usr/lib/gcc/<ziel>/12 -lasan -lubsan`), weil dem clang des Build-Images die eigene Laufzeit fehlt.
