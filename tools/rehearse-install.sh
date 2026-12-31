#!/bin/sh
# Probelauf des Installers auf einem NACHBAU des Dateibaums (kein Fahrzeug, keine echte Firmware im Repo).
# Rehearsal of the installer on a MOCK file tree (no vehicle, no firmware in this repository).
#
# Aufruf / Usage (im Linux-Container, als root / inside the Linux container, as root):
#   sh tools/rehearse-install.sh <stage-dir> <stock-apps.tmp> <stock-procman_core.cfg> [<community-runHMI.sh> [<read-only-dir>]]
#
# <stage-dir>               Ergebnis von tools/build-stage.cjs / output of tools/build-stage.cjs
# <stock-apps.tmp>          entpackte Original-Firmware (nur cfg/iap2.cfg, hmi/HMI/runHMI.sh,
#                           hmi/HMI/config/bundles.properties werden gelesen) / unpacked stock firmware
# <stock-procman_core.cfg>  Original-Prozesskonfiguration / stock process configuration
# <community-runHMI.sh>     optional: runHMI.sh einer Community-Variante (z. B. NavIgnore) / optional community variant
# <read-only-dir>           optional: ein schreibgeschuetzt eingehaengter Ordner (docker -v ...:ro), simuliert eine
#                           nicht beschreibbare SD-Karte / optional: a read-only mounted directory (docker -v ...:ro),
#                           simulates a non-writable SD card
set -u
STAGE="${1:?stage-dir}"; STOCK="${2:?stock apps.tmp}"; PROCMAN="${3:?procman_core.cfg}"; COMMUNITY="${4:-}"; RODIR="${5:-}"
SHELLS="${SHELLS:-mksh dash}"
# LIMITED=1: das Radio hat beim Start nur wenige Programme (Erkenntnis aus dem ersten Test im Radio). Alle Laeufe bekommen einen
# PATH, der NUR die zwingend benoetigten Programme enthaelt, und tools.sh haengt keine weiteren Ordner an.
# LIMITED=1: the radio has very few programs at boot (finding of the first test in a radio). All runs get a PATH that
# contains ONLY the essential programs, and tools.sh adds no further folders.
LIMITED="${LIMITED:-0}"
LIMBIN=/tmp/limbin.$$
if [ "$LIMITED" != "0" ]; then
  rm -rf "$LIMBIN"; mkdir -p "$LIMBIN"
  # LIMITED=1: genau die Programme, die das echte Radio beim Start hat (gemessen im zweiten Test); LIMITED=2: die zwingenden plus mv und sleep
  # LIMITED=1: exactly the programs the real radio has at boot (measured in the second test); LIMITED=2: the essential ones plus mv and sleep
  if [ "$LIMITED" = "2" ]; then SET="cp rm mkdir chmod ls mount grep mv sleep"; else SET="cp rm mkdir chmod ls mount grep awk touch date sync mv sleep cat ln uname find df pwd env"; fi
  for t in $SET; do ln -s "$(command -v $t)" "$LIMBIN/$t"; done
  echo "EINGESCHRAENKTE UMGEBUNG / LIMITED ENVIRONMENT: PATH=$LIMBIN ($(ls "$LIMBIN" | tr '\n' ' '))"
fi
FAILS=0
# 0.5.0: Das Paket bringt keine Datei des Radios mehr mit; das Programm mst2-eu-pkgtool baut die geaenderten Dateien aus denen des Radios. Im Paket ist
# es fuer das Radio gebaut (ARM, QNX) und laeuft auf diesem Rechner nicht. Die Probe arbeitet darum mit einer Kopie des Pakets, in der dasselbe Programm
# aus demselben Quelltext fuer diesen Rechner gebaut ist. Geprobt werden also die Skripte und die Rezepte, NICHT die ARM-Datei selbst.
# 0.5.0: the package holds no file of the radio; the program mst2-eu-pkgtool makes the changed files from those of the radio. In the package it is built
# for the radio (ARM, QNX) and does not run on this computer. The rehearsal therefore works on a copy of the package in which the same program is built
# from the same source for this computer. Rehearsed are the scripts and the recipes, NOT the ARM file itself.
TOOLSRC="${TOOLSRC:-$(cd "$(dirname "$0")/.." && pwd)/native/delphi-qnx/tool/pkg_tool.c}"
STAGE_ORIG="$STAGE"; STAGE=/tmp/stage-run.$$; rm -rf "$STAGE"; cp -R "$STAGE_ORIG" "$STAGE"
[ ! -d "$STAGE/patched" ] && [ ! -d "$STAGE/stock" ] || { echo "FEHLER das Paket enthaelt Dateien des Radios (patched/ oder stock/)"; exit 1; }
cc -O1 -o "$STAGE/mst2-eu-pkgtool" "$TOOLSRC" || { echo "FEHLER mst2-eu-pkgtool laesst sich fuer diesen Rechner nicht bauen"; exit 1; }
TOOLPAIR="$(wc -c < "$STAGE/mst2-eu-pkgtool" | tr -d ' ') $(sha256sum "$STAGE/mst2-eu-pkgtool" | cut -d' ' -f1)"
grep -v '^EXPECT_TOOL=' "$STAGE_ORIG/stage.conf" > "$STAGE/stage.conf"; echo "EXPECT_TOOL='$TOOLPAIR'" >> "$STAGE/stage.conf"
RAM=/tmp/ram.$$; rm -rf "$RAM"; mkdir -p "$RAM"            # steht fuer /dev/shmem / stands for /dev/shmem
# Die Dateien, die auf dem Radio herauskommen muessen: am Rechner aus den Originalen und den Rezepten gebaut / the files that must come out on the radio
REF=/tmp/ref.$$; rm -rf "$REF"; mkdir -p "$REF/cfg" "$REF/etc" "$REF/hmi/HMI/config"
"$STAGE/mst2-eu-pkgtool" apply "$STAGE/delta/iap2.fwd" "$STOCK/cfg/iap2.cfg" "$REF/cfg/iap2.cfg" > /dev/null || { echo "FEHLER Rezept iap2"; exit 1; }
"$STAGE/mst2-eu-pkgtool" apply "$STAGE/delta/bundles.fwd" "$STOCK/hmi/HMI/config/bundles.properties" "$REF/hmi/HMI/config/bundles.properties" > /dev/null || { echo "FEHLER Rezept bundles"; exit 1; }
"$STAGE/mst2-eu-pkgtool" apply "$STAGE/delta/procman.fwd" "$PROCMAN" "$REF/etc/procman_core.cfg" > /dev/null || { echo "FEHLER Rezept procman"; exit 1; }
"$STAGE/mst2-eu-pkgtool" apply "$STAGE/delta/hmi.stock.fwd" "$STOCK/hmi/HMI/runHMI.sh" "$REF/hmi/HMI/runHMI.sh" > /dev/null || { echo "FEHLER Rezept hmi"; exit 1; }
if [ -n "$COMMUNITY" ] && [ -f "$STAGE/delta/hmi.navignore.fwd" ]; then "$STAGE/mst2-eu-pkgtool" apply "$STAGE/delta/hmi.navignore.fwd" "$COMMUNITY" "$REF/hmi/HMI/runHMI.navignore.sh" > /dev/null || { echo "FEHLER Rezept hmi navignore"; exit 1; }; fi
# CRC32 (wie zlib) ueber gzip-Anhang / CRC32 like zlib via the gzip trailer
crc_of() { gzip -c "$1" | tail -c 8 | head -c 4 | od -An -tx4 | tr -d ' '; }
ok()   { echo "  OK     $*"; }
bad()  { echo "  FEHLER $*"; FAILS=$((FAILS + 1)); }

lim() {  # lim VAR=WERT... SHELL SKRIPT [ARGS]: im eingeschraenkten Modus mit leerem PATH starten / run with the limited PATH in limited mode
  if [ "$LIMITED" != "0" ]; then
    _e=""; while case "$1" in *=*) true;; *) false;; esac; do _e="$_e $1"; shift; done
    _sh=$(command -v "$1"); shift
    env -i PATH="$LIMBIN" MST2_NO_EXTRA_PATH=1 MST2_WORK="$RAM" MST2_FORCE_EMIT="${MST2_FORCE_EMIT:-}" $_e "$_sh" "$@"
  else
    env MST2_WORK="$RAM" "$@"
  fi
}
mock() {  # mock <wurzel>: Nachbau von /extbin/apps, /etc und /persistence / mock of /extbin/apps, /etc and /persistence
  R="$1"; rm -rf "$R"; mkdir -p "$R/apps/cfg" "$R/apps/hmi/HMI/config" "$R/etc" "$R/persist"
  cp "$STOCK/cfg/iap2.cfg" "$R/apps/cfg/"
  cp "$STOCK/hmi/HMI/runHMI.sh" "$R/apps/hmi/HMI/runHMI.sh"
  cp "$STOCK/hmi/HMI/config/bundles.properties" "$R/apps/hmi/HMI/config/"
  cp "$PROCMAN" "$R/etc/procman_core.cfg"
}
snapshot() { ( cd "$1" && find . -type f -not -path '*.entfernt-*' | sort | xargs sha256sum ) ; }   # STRENG: alles zaehlt / STRICT: everything counts
run() {  # run <shell> <root> <sd-backup-dir> <args...>
  SH="$1"; R="$2"; SDB="$3"; shift 3
  lim APP_ROOT="$R/apps" ETC_DIR="$R/etc" PERSIST_DIR="${PERSIST_OVERRIDE:-$R/persist}" SD_BACKUP_DIR="$SDB" "$SH" "${STAGE_OVERRIDE:-$STAGE}/install.sh" "$@" 2>&1
}
runun() {  # runun <shell> <root> <sd-copy-dir> [<override>]
  SH="$1"; R="$2"; SDC="$3"; OV="${4:-}"
  if [ -n "$OV" ]; then lim APP_ROOT="$R/apps" ETC_DIR="$R/etc" PERSIST_DIR="$R/persist" SD_BACKUP_DIR="$SDC" BACKUP_DIR_OVERRIDE="$OV" "$SH" "$STAGE/uninstall.sh" 2>&1
  else lim APP_ROOT="$R/apps" ETC_DIR="$R/etc" PERSIST_DIR="$R/persist" SD_BACKUP_DIR="$SDC" "$SH" "$STAGE/uninstall.sh" 2>&1; fi
}
sdbackup_ok() {  # <dir> <wurzel>: alle vier Originale auf der SD-Karte, byteidentisch zum Auslieferungszustand
  D="$1"; ST="$2"; good=1
  [ -f "$D/runHMI.variant" ] || good=0
  cmp -s "$D/iap2.cfg" "$ST/cfg/iap2.cfg" || good=0
  cmp -s "$D/runHMI.sh" "$ST/hmi/HMI/runHMI.sh" || good=0
  cmp -s "$D/bundles.properties" "$ST/hmi/HMI/config/bundles.properties" || good=0
  cmp -s "$D/procman_core.cfg" "$PROCMAN" || good=0
  [ "$good" = "1" ]
}

for SH in $SHELLS; do
  command -v "$SH" >/dev/null 2>&1 || { echo "Shell $SH nicht vorhanden / not available - uebersprungen / skipped"; continue; }
  echo "=============== Shell: $SH ==============="
  W=/tmp/rehearse.$$; rm -rf "$W"; mkdir -p "$W"; mock "$W/a"; snapshot "$W/a" > "$W/a.before"

  echo "[1] Pruefmodus --check aendert nichts und legt keine Sicherung an / check mode changes nothing and creates no backup"
  OUT=$(run "$SH" "$W/a" "$W/sd/b1" --check); echo "$OUT" | tail -3
  echo "$OUT" | grep -q "NICHTS geaendert" && ok "--check bestanden" || bad "--check"
  echo "$OUT" | grep -q "SD card is writable" && ok "SD-Schreibpruefung im Pruefmodus" || bad "keine SD-Schreibpruefung"
  [ "$(snapshot "$W/a")" = "$(cat "$W/a.before")" ] && ok "Geraet unveraendert" || bad "Geraet veraendert"
  [ ! -e "$W/sd/b1" ] && ok "kein SD-Ordner angelegt" || bad "SD-Ordner im Pruefmodus angelegt"
  echo "$OUT" | grep -q "Boot-loop breaker: storage" && ok "Pruefmodus meldet den Speicher des Boot-Schleifen-Schutzes" || bad "Pruefmodus meldet den Schutz-Speicher nicht"

  echo "[2] Installation: Sicherung auf dem Geraet UND auf der SD-Karte / install: backup on the unit AND on the SD card"
  OUT=$(run "$SH" "$W/a" "$W/sd/b1"); echo "$OUT" | tail -5
  echo "$OUT" | grep -q "erfolgreich" && ok "Installation meldet Erfolg" || bad "Installation"
  grep -q "mst2-eu-rgi-hmi.jar" "$W/a/apps/hmi/HMI/runHMI.sh" && ok "Jar im Boot-Klassenpfad" || bad "Jar fehlt in runHMI.sh"
  cmp -s "$W/a/apps/hmi/HMI/runHMI.sh" "$REF/hmi/HMI/runHMI.sh" && ok "runHMI.sh = vorbereitete Datei" || bad "runHMI.sh weicht ab"
  cmp -s "$W/a/apps/cfg/iap2.cfg" "$REF/cfg/iap2.cfg" && ok "iap2.cfg = vorbereitete Datei" || bad "iap2.cfg weicht ab"
  cmp -s "$W/a/apps/hmi/HMI/config/bundles.properties" "$REF/hmi/HMI/config/bundles.properties" && ok "bundles.properties = vorbereitete Datei" || bad "bundles.properties weicht ab"
  cmp -s "$W/a/etc/procman_core.cfg" "$REF/etc/procman_core.cfg" && ok "procman_core.cfg = vorbereitete Datei" || bad "procman_core.cfg weicht ab"
  # CRC-Vertrag der SystemManager: Laenge UND CRC32 der beiden ueberwachten Dateien bleiben wie im Original / CRC contract: length AND CRC32 unchanged
  [ "$(wc -c < "$W/a/etc/procman_core.cfg")" = "$(wc -c < "$PROCMAN")" ] && [ "$(crc_of "$W/a/etc/procman_core.cfg")" = "$(crc_of "$PROCMAN")" ] && ok "CRC-Vertrag: procman_core.cfg hat Laenge und CRC32 des Originals" || bad "CRC-Vertrag procman_core.cfg verletzt"
  [ "$(wc -c < "$W/a/apps/hmi/HMI/runHMI.sh")" = "$(wc -c < "$STOCK/hmi/HMI/runHMI.sh")" ] && [ "$(crc_of "$W/a/apps/hmi/HMI/runHMI.sh")" = "$(crc_of "$STOCK/hmi/HMI/runHMI.sh")" ] && ok "CRC-Vertrag: runHMI.sh hat Laenge und CRC32 des Originals" || bad "CRC-Vertrag runHMI.sh verletzt"
  [ -f "$W/a/apps/mst2-eu-carplay-maps/.installed" ] && ok "Markierung gesetzt" || bad "Markierung fehlt"
  echo "$OUT" | grep -q "Boot-loop breaker active" && ok "Installation meldet den Probelauf" || bad "Probelauf nicht gemeldet"
  [ ! -e "$W/a/persist/mst2-eu-boot.dat" ] && ok "kein Journal nach der Installation (der naechste Start ist der Probelauf)" || bad "Journal nach der Installation vorhanden"
  sdbackup_ok "$W/a/apps/mst2-eu-carplay-maps-backup" "$STOCK" && ok "Sicherung AUF DEM GERAET vollstaendig und byteidentisch zu den Originalen" || bad "Geraete-Sicherung unvollstaendig"
  if [ -f "$W/sd/b1/iap2.cfg" ] && cmp -s "$W/sd/b1/iap2.cfg" "$STOCK/cfg/iap2.cfg" && cmp -s "$W/sd/b1/runHMI.sh" "$STOCK/hmi/HMI/runHMI.sh" && cmp -s "$W/sd/b1/bundles.properties" "$STOCK/hmi/HMI/config/bundles.properties" && cmp -s "$W/sd/b1/procman_core.cfg" "$PROCMAN" && [ -f "$W/sd/b1/MANIFEST.txt" ] && [ -f "$W/sd/b1/LIESMICH.txt" ]; then ok "Sicherung AUF DER SD-KARTE vollstaendig (4 Dateien + MANIFEST + LIESMICH) und byteidentisch"; else bad "SD-Sicherung unvollstaendig"; fi

  echo "[3] dieselbe Version noch einmal: jede Datei wird geprueft, nichts wird geaendert; weicht eine ab, wird abgelehnt / the same version again: every file is checked, nothing is changed; refused when one differs"
  snapshot "$W/a" > "$W/a.inst"
  OUT=$(run "$SH" "$W/a" "$W/sd/b2"); rc=$?
  [ "$rc" = "0" ] && echo "$OUT" | grep -q "bereits installiert und vollstaendig" && ! echo "$OUT" | grep -q "FEHLER" && ok "meldet: bereits installiert und vollstaendig (Rueckgabe 0)" || bad "doppelte Installation nicht wie erwartet (rc=$rc)"
  [ "$(snapshot "$W/a")" = "$(cat "$W/a.inst")" ] && [ ! -e "$W/sd/b2" ] && ok "dabei nichts geaendert, keine weitere SD-Sicherung angelegt" || bad "zweiter Lauf hat etwas geaendert oder einen SD-Ordner angelegt"
  cp -R "$W/a" "$W/a2"; printf 'x' >> "$W/a2/apps/mst2-eu-carplay-maps/libmst2_eu_launch.so"; snapshot "$W/a2" > "$W/a2.snap"
  OUT=$(run "$SH" "$W/a2" "$W/sd/b3"); rc=$?
  [ "$rc" != "0" ] && echo "$OUT" | grep -q "FEHLER" && [ "$(snapshot "$W/a2")" = "$(cat "$W/a2.snap")" ] && ok "eine installierte Datei weicht ab: abgelehnt, nichts geaendert" || bad "abweichende installierte Datei nicht abgelehnt (rc=$rc)"
  rm -rf "$W/a2"

  echo "[4] Deinstallation: ALLES vom Geraet weg, Originale byteidentisch, SD-Sicherung bleibt / uninstall: everything off the unit, SD backup kept"
  OUT=$(runun "$SH" "$W/a" "$W/sd/u1"); echo "$OUT" | tail -5
  echo "$OUT" | grep -q "nichts von diesem Projekt" && ok "Deinstallation meldet: nichts zurueckgeblieben" || bad "Deinstallation"
  [ "$(snapshot "$W/a")" = "$(cat "$W/a.before")" ] && ok "Geraet exakt wie vor der Installation (auch ohne Sicherungsordner)" || bad "Geraet NICHT wie vorher"
  [ "$(find "$W/a" -name 'mst2-eu*' | wc -l | tr -d ' ')" = "0" ] && ok "kein 'mst2-eu*' mehr auf dem Geraet" || bad "Reste auf dem Geraet"
  [ -f "$W/sd/b1/iap2.cfg" ] && ok "SD-Sicherung aus der Installation bleibt erhalten" || bad "SD-Sicherung weg"
  [ -f "$W/sd/u1/iap2.cfg" ] && [ -f "$W/sd/u1/procman_core.cfg" ] && ok "zusaetzlich Kopie der Geraete-Sicherung auf der SD-Karte" || bad "keine SD-Kopie bei der Deinstallation"

  echo "[5] abweichende Datei (ein Byte mehr) wird abgelehnt, nichts geaendert, keine Sicherung / modified file is refused"
  mock "$W/b"; echo "x" >> "$W/b/apps/hmi/HMI/config/bundles.properties"; snapshot "$W/b" > "$W/b.before"
  OUT=$(run "$SH" "$W/b" "$W/sd/b3"); echo "$OUT" | grep -E "FEHLER" | head -1
  echo "$OUT" | grep -q "FEHLER" && ok "abgelehnt" || bad "veraenderte Datei nicht abgelehnt"
  [ "$(snapshot "$W/b")" = "$(cat "$W/b.before")" ] && ok "nichts geaendert" || bad "Geraet trotz Ablehnung veraendert"
  [ ! -e "$W/sd/b3" ] && ok "keine SD-Sicherung angelegt" || bad "SD-Sicherung bei Ablehnung angelegt"

  echo "[6] fehlende Nutzlast wird VOR jeder Aenderung abgelehnt (beta.25); scheitert das Kopieren trotzdem, stellt das Rueckrollen die Originale her und beide Sicherungen bleiben / missing payload is refused BEFORE any change (beta.25); if copying fails anyway the rollback restores the originals and both backups stay"
  mock "$W/c"; snapshot "$W/c" > "$W/c.before"
  cp -R "$STAGE" "$W/stage-broken"; rm -f "$W/stage-broken/payload/libmst2_eu_airplay.so"
  OUT=$(lim APP_ROOT="$W/c/apps" ETC_DIR="$W/c/etc" PERSIST_DIR="$W/c/persist" SD_BACKUP_DIR="$W/sd/b4" "$SH" "$W/stage-broken/install.sh" 2>&1); echo "$OUT" | tail -3
  echo "$OUT" | grep -q "Datei fehlt im Paket" && ok "fehlende Nutzlast abgelehnt" || bad "fehlende Nutzlast nicht abgelehnt"
  [ "$(snapshot "$W/c")" = "$(cat "$W/c.before")" ] && [ ! -e "$W/sd/b4" ] && ok "dabei nichts geaendert und keine Sicherung angelegt" || bad "trotz Ablehnung Geraet oder SD-Karte veraendert"
  # Rueckrollen: an der Stelle der Bibliothek steht ein Ordner, das Kopieren scheitert also nach den Sicherungen / rollback: a folder stands where the library goes, so copying fails after the backups
  mock "$W/c2"; snapshot "$W/c2" > "$W/c2.before"; mkdir -p "$W/c2/apps/mst2-eu-carplay-maps/libmst2_eu_airplay.so"
  OUT=$(run "$SH" "$W/c2" "$W/sd/b4b"); echo "$OUT" | tail -3
  echo "$OUT" | grep -q "wiederhergestellt" && ok "Rueckrollen gemeldet" || bad "kein Rueckrollen"
  [ -f "$W/c2/apps/mst2-eu-carplay-maps-backup/iap2.cfg" ] && [ -f "$W/sd/b4b/iap2.cfg" ] && ok "beide Sicherungen bleiben nach dem Rueckrollen erhalten" || bad "Sicherungen weg"
  # (mv legt <Ziel>.new in den absichtlich hingestellten Ordner; nur ausserhalb dieses Hindernisses darf nichts liegen bleiben / mv puts <target>.new inside the deliberately placed folder; outside that obstacle nothing may remain)
  [ -z "$(find "$W/c2" -name '*.new' -not -path '*/libmst2_eu_airplay.so/*')" ] && ok "keine <Ziel>.new-Reste nach dem Rueckrollen" || bad "<Ziel>.new-Reste: $(find "$W/c2" -name '*.new')"
  rm -rf "$W/c2/apps/mst2-eu-carplay-maps-backup" "$W/c2/apps/mst2-eu-carplay-maps"
  [ "$(snapshot "$W/c2")" = "$(cat "$W/c2.before")" ] && ok "Originale nach Rueckrollen identisch" || bad "Originale nach Rueckrollen NICHT identisch"

  echo "[7] SD-Sicherungsordner existiert schon -> Abbruch vor jeder Aenderung / SD backup dir already exists -> abort"
  mock "$W/e"; snapshot "$W/e" > "$W/e.before"; mkdir -p "$W/sd/b5"
  OUT=$(run "$SH" "$W/e" "$W/sd/b5"); echo "$OUT" | grep -q "existiert schon" && ok "abgelehnt" || bad "vorhandenen SD-Ordner nicht abgelehnt"
  [ "$(snapshot "$W/e")" = "$(cat "$W/e.before")" ] && ok "Geraet unveraendert" || bad "Geraet veraendert"

  if [ -n "$RODIR" ]; then
    echo "[8] SD-Karte NICHT beschreibbar (schreibgeschuetzter Ordner) -> Abbruch vor jeder Aenderung / SD card NOT writable -> abort"
    mock "$W/f"; snapshot "$W/f" > "$W/f.before"
    OUT=$(run "$SH" "$W/f" "$RODIR/sd-backup"); echo "$OUT" | grep -E "FEHLER|ERROR" | head -2
    echo "$OUT" | grep -q "SD-Karte nicht beschreibbar" && ok "Abbruch wegen nicht beschreibbarer SD-Karte" || bad "kein Abbruch bei schreibgeschuetzter SD-Karte"
    [ "$(snapshot "$W/f")" = "$(cat "$W/f.before")" ] && ok "Geraet unveraendert, keine Sicherung angelegt" || bad "Geraet trotz Abbruch veraendert"
    OUT=$(run "$SH" "$W/f" "$RODIR/sd-backup" --check); echo "$OUT" | grep -q "SD-Karte nicht beschreibbar" && ok "auch der Pruefmodus meldet es" || bad "Pruefmodus meldet nichts"
  fi

  if [ -n "$COMMUNITY" ]; then
    echo "[9] Community-runHMI.sh (z. B. NavIgnore) bleibt erhalten / community variant is preserved"
    mock "$W/d"; cp "$COMMUNITY" "$W/d/apps/hmi/HMI/runHMI.sh"; snapshot "$W/d" > "$W/d.before"
    OUT=$(run "$SH" "$W/d" "$W/sd/b6" --check); echo "$OUT" | grep -E "variant|bestanden|FEHLER" | head -3
    OUT=$(run "$SH" "$W/d" "$W/sd/b6"); echo "$OUT" | tail -2
    grep -q "NavActiveIgnore.jar" "$W/d/apps/hmi/HMI/runHMI.sh" && ok "NavIgnore-Zeile erhalten" || bad "NavIgnore-Zeile verloren"
    grep -q "mst2-eu-rgi-hmi.jar" "$W/d/apps/hmi/HMI/runHMI.sh" && ok "Jar angehaengt" || bad "Jar fehlt"
    cmp -s "$W/sd/b6/runHMI.sh" "$COMMUNITY" && ok "SD-Sicherung enthaelt die Community-Variante byteidentisch" || bad "SD-Sicherung der Community-Variante weicht ab"
    [ "$(wc -c < "$COMMUNITY")" = "$(wc -c < "$W/d/apps/hmi/HMI/runHMI.sh")" ] && [ "$(crc_of "$COMMUNITY")" = "$(crc_of "$W/d/apps/hmi/HMI/runHMI.sh")" ] && ok "CRC-Vertrag: Laenge und CRC32 der Community-Variante unveraendert" || bad "CRC-Vertrag der Community-Variante verletzt"
    runun "$SH" "$W/d" "$W/sd/u2" > /dev/null
    [ "$(snapshot "$W/d")" = "$(cat "$W/d.before")" ] && ok "Deinstallation: Geraet exakt wie vorher (Community-Variante byteidentisch)" || bad "Community-Variante/Geraet NICHT identisch zurueck"
  fi
  echo "[10] Deinstallation ganz ohne Sicherung: eigene Kopie (STOCK_DIR), Modus rename / uninstall without any backup: own copy, rename mode"
  mock "$W/g"; snapshot "$W/g" > "$W/g.before"
  run "$SH" "$W/g" "$W/sd/g1" > /dev/null
  rm -rf "$W/g/apps/mst2-eu-carplay-maps-backup"
  mkdir -p "$W/stockcopy"; cp "$STOCK/cfg/iap2.cfg" "$STOCK/hmi/HMI/config/bundles.properties" "$STOCK/hmi/HMI/runHMI.sh" "$PROCMAN" "$W/stockcopy/"
  OUT=$(lim APP_ROOT="$W/g/apps" ETC_DIR="$W/g/etc" PERSIST_DIR="$W/g/persist" SD_BACKUP_DIR="$W/sd/g2" STOCK_DIR="$W/stockcopy" UNINSTALL_MODE=rename UNINSTALL_SUFFIX=T1 "$SH" "$STAGE/uninstall.sh" 2>&1); echo "$OUT" | tail -3
  echo "$OUT" | grep -q "UMBENANNT" && ok "Deinstallation meldet: umbenannt" || bad "Deinstallation (ohne Sicherung) fehlgeschlagen"
  [ "$(snapshot "$W/g")" = "$(cat "$W/g.before")" ] && ok "Radio exakt wie vor der Installation (ohne Sicherung)" || bad "Radio NICHT wie vorher"
  [ -d "$W/g/apps/mst2-eu-carplay-maps.entfernt-T1" ] && ok "Ordner umbenannt (.entfernt-T1), nichts geloescht" || bad "kein umbenannter Ordner"
  echo "$OUT" | grep -q "zurueckgebaut" && ok "Quellen im Protokoll (aus der geaenderten Datei zurueckgebaut)" || bad "Quellen fehlen im Protokoll"
  mock "$W/h"; snapshot "$W/h" > "$W/h.before"
  run "$SH" "$W/h" "$W/sd/h1" > /dev/null
  rm -rf "$W/h/apps/mst2-eu-carplay-maps-backup" "$W/stockcopy/iap2.cfg"
  printf 'x' >> "$W/h/apps/cfg/iap2.cfg"      # 0.5.0: auch der Rueckbau darf nicht gehen: die Datei des Radios ist nicht mehr die dieses Pakets / the way back must fail too
  OUT=$(lim APP_ROOT="$W/h/apps" ETC_DIR="$W/h/etc" PERSIST_DIR="$W/h/persist" SD_BACKUP_DIR="$W/sd/h2" STOCK_DIR="$W/stockcopy" "$SH" "$STAGE/uninstall.sh" 2>&1)
  echo "$OUT" | grep -q "keine gueltige Quelle fuer iap2.cfg" && ok "fehlende Quelle: Abbruch vor jeder Aenderung" || bad "fehlende Quelle nicht gemeldet"
  [ "$(snapshot "$W/h")" != "$(cat "$W/h.before")" ] && [ -f "$W/h/apps/mst2-eu-carplay-maps/.installed" ] && ok "Radio blieb dabei im installierten Zustand (nichts halb zurueckgebaut)" || bad "halb zurueckgebaut"
  echo "[10b] 0.5.0: halber Zustand ohne Sicherung (nur procman_core.cfg ist die Fassung dieses Pakets, die drei anderen sind Original) -> alles Original / half state without any backup"
  mock "$W/hz"; snapshot "$W/hz" > "$W/hz.before"; cp "$REF/etc/procman_core.cfg" "$W/hz/etc/procman_core.cfg"
  OUT=$(lim APP_ROOT="$W/hz/apps" ETC_DIR="$W/hz/etc" PERSIST_DIR="$W/hz/persist" SD_BACKUP_DIR="$W/sd/hz" "$SH" "$STAGE/uninstall.sh" 2>&1); rc=$?
  [ "$rc" = "0" ] && [ "$(snapshot "$W/hz")" = "$(cat "$W/hz.before")" ] && echo "$OUT" | grep -q "ist schon das Original" && echo "$OUT" | grep -q "zurueckgebaut" && ok "procman_core.cfg zurueckgebaut, die anderen als Original erkannt, Radio Bit fuer Bit Original" || { bad "halber Zustand nicht bereinigt (rc=$rc)"; echo "$OUT" | tail -3; }
  mock "$W/hy"; printf '@#' | dd of="$W/hy/etc/procman_core.cfg" bs=1 seek=100 conv=notrunc 2>/dev/null; snapshot "$W/hy" > "$W/hy.before"
  OUT=$(lim APP_ROOT="$W/hy/apps" ETC_DIR="$W/hy/etc" PERSIST_DIR="$W/hy/persist" SD_BACKUP_DIR="$W/sd/hy" "$SH" "$STAGE/uninstall.sh" 2>&1); rc=$?
  [ "$rc" != "0" ] && [ "$(snapshot "$W/hy")" = "$(cat "$W/hy.before")" ] && ok "gleich lange fremde procman_core.cfg ohne Sicherung: abgelehnt, nichts geaendert" || bad "fremde Datei gleicher Laenge wurde angefasst (rc=$rc)"
  echo "[11] Boot-Schleifen-Schutz: altes (ausgeloestes) Journal wird bei der Installation entfernt, bei der Deinstallation ebenfalls / old tripped journal is removed by install and uninstall"
  mock "$W/j"; snapshot "$W/j" > "$W/j.before"
  printf 'J1 T 04 B 0000\n' > "$W/j/persist/mst2-eu-boot.dat"
  # beta.18: Stufen-Journal der CarPlay-Haken (alt: Haken aus, Obergrenze 1) und deren Protokoll / level journal of the CarPlay hooks (old: hooks off, cap 1) and their log
  printf 'A1 X 1 0 0 07 0000\n' > "$W/j/persist/mst2-eu-ap.dat"
  printf 's07 t=1 L1 alte Zeile\n' > "$W/j/persist/mst2-eu-ap.log"
  OUT=$(run "$SH" "$W/j" "$W/sd/j1"); echo "$OUT" | grep -q "erfolgreich" && ok "Installation trotz altem Journal" || bad "Installation mit altem Journal fehlgeschlagen"
  [ ! -e "$W/j/persist/mst2-eu-boot.dat" ] && ok "altes Journal entfernt (frischer Probelauf)" || bad "altes Journal blieb stehen"
  [ ! -e "$W/j/persist/mst2-eu-ap.dat" ] && ok "altes Stufen-Journal entfernt (die Haken beginnen wieder bei Stufe 0)" || bad "altes Stufen-Journal blieb stehen"
  [ -f "$W/j/persist/mst2-eu-ap.log" ] && ok "Protokoll der Haken bleibt bei der Installation (Beleg des Vorherigen)" || bad "Protokoll der Haken bei der Installation entfernt"
  printf 'J1 O 00 - 0000\n' > "$W/j/persist/mst2-eu-boot.dat"   # so sieht ein laufendes Radio spaeter aus / what a running radio looks like later
  printf 'A1 1 3 0 0 01 0000\n' > "$W/j/persist/mst2-eu-ap.dat"
  printf 's01 t=2 L1 neue Zeile\n' > "$W/j/persist/mst2-eu-ap.log.1"
  OUT=$(runun "$SH" "$W/j" "$W/sd/j2"); echo "$OUT" | grep -q "nichts von diesem Projekt" && ok "Deinstallation meldet: nichts zurueckgeblieben" || bad "Deinstallation mit Journal"
  [ ! -e "$W/j/persist/mst2-eu-boot.dat" ] && ok "Journal bei der Deinstallation entfernt" || bad "Journal nach der Deinstallation vorhanden"
  [ ! -e "$W/j/persist/mst2-eu-ap.dat" ] && [ ! -e "$W/j/persist/mst2-eu-ap.log" ] && [ ! -e "$W/j/persist/mst2-eu-ap.log.1" ] && ok "Stufen-Journal und beide Protokolle der Haken bei der Deinstallation entfernt" || bad "Dateien der Haken nach der Deinstallation vorhanden"
  [ "$(snapshot "$W/j")" = "$(cat "$W/j.before")" ] && ok "Geraet samt Speicher exakt wie vorher" || bad "Geraet/Speicher NICHT wie vorher"

  echo "[12] Speicher fehlt -> Abbruch vor jeder Aenderung; mit schutz-optional.txt geht es mit Warnung weiter / storage missing -> abort; with schutz-optional.txt: warning, goes on"
  mock "$W/k"; snapshot "$W/k" > "$W/k.before"
  PERSIST_OVERRIDE="$W/k/gibt-es-nicht"; OUT=$(run "$SH" "$W/k" "$W/sd/k1"); echo "$OUT" | grep -E "FEHLER" | head -1
  echo "$OUT" | grep -q "FEHLER" && ok "abgelehnt" || bad "fehlender Speicher nicht abgelehnt"
  [ "$(snapshot "$W/k")" = "$(cat "$W/k.before")" ] && ok "nichts geaendert" || bad "Geraet trotz Ablehnung veraendert"
  [ ! -e "$W/sd/k1" ] && ok "keine SD-Sicherung angelegt" || bad "SD-Sicherung bei Ablehnung angelegt"
  OUT=$(run "$SH" "$W/k" "$W/sd/k1" --check); echo "$OUT" | grep -q "FEHLER" && ok "auch der Pruefmodus lehnt ab" || bad "Pruefmodus lehnt nicht ab"
  mkdir -p "$W/opt"; cp -R "$STAGE" "$W/opt/stage"; : > "$W/opt/schutz-optional.txt"
  STAGE_OVERRIDE="$W/opt/stage"; OUT=$(run "$SH" "$W/k" "$W/sd/k2"); echo "$OUT" | grep -E "WARNUNG|erfolgreich" | head -2
  echo "$OUT" | grep -q "WARNUNG" && echo "$OUT" | grep -q "erfolgreich" && ok "mit schutz-optional.txt: Warnung und Installation" || bad "schutz-optional.txt wirkt nicht"
  echo "$OUT" | grep -q "Boot-loop breaker active" && bad "Schutz faelschlich als aktiv gemeldet" || ok "Schutz wird nicht als aktiv gemeldet"
  STAGE_OVERRIDE=""; PERSIST_OVERRIDE=""
  runun "$SH" "$W/k" "$W/sd/k3" > /dev/null
  [ "$(snapshot "$W/k")" = "$(cat "$W/k.before")" ] && ok "Deinstallation: Geraet exakt wie vorher" || bad "Deinstallation nach schutz-optional: NICHT wie vorher"

  if [ -n "$RODIR" ]; then
    echo "[13] Speicher NICHT beschreibbar (schreibgeschuetzter Ordner) -> Abbruch vor jeder Aenderung / storage NOT writable -> abort"
    mock "$W/m"; snapshot "$W/m" > "$W/m.before"
    PERSIST_OVERRIDE="$RODIR"; OUT=$(run "$SH" "$W/m" "$W/sd/m1"); echo "$OUT" | grep -E "FEHLER" | head -1
    echo "$OUT" | grep -q "nicht beschreibbar" && ok "Abbruch wegen nicht beschreibbarem Speicher" || bad "kein Abbruch bei schreibgeschuetztem Speicher"
    [ "$(snapshot "$W/m")" = "$(cat "$W/m.before")" ] && ok "Geraet unveraendert" || bad "Geraet trotz Abbruch veraendert"
    [ ! -e "$W/sd/m1" ] && ok "keine SD-Sicherung angelegt" || bad "SD-Sicherung bei Abbruch angelegt"
    STAGE_OVERRIDE="$W/opt/stage"; OUT=$(run "$SH" "$W/m" "$W/sd/m2"); echo "$OUT" | grep -q "WARNUNG" && echo "$OUT" | grep -q "erfolgreich" && ok "mit schutz-optional.txt: Warnung und Installation" || bad "schutz-optional.txt wirkt bei schreibgeschuetztem Speicher nicht"
    STAGE_OVERRIDE=""; PERSIST_OVERRIDE=""
    runun "$SH" "$W/m" "$W/sd/m3" > /dev/null
  fi
  rm -rf "$W"
done
rm -rf "$LIMBIN"
echo
if [ "$FAILS" = "0" ]; then echo "=== ALLE PROBEN BESTANDEN / ALL REHEARSALS PASSED"; exit 0; fi
echo "=== $FAILS FEHLER / FAILURES"; exit 1
