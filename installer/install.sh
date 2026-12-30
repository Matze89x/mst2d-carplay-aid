#!/bin/ksh

# MST2 CarPlay Maps - Installer (Beta). Gesteuert von stage.conf / driven by stage.conf.
# NUR fuer MST2_EU_VW_P0879D (EU) (Radio 3Q0 035 864, Index leer/A/B/C) mit Kombi AID 1 5NA 920 791 (Index leer/A/B) (12,3 Zoll, 1440x540). Nicht fuer US/Nordamerika, nicht fuer andere Zuege, nicht fuer AID 2.
# ONLY for MST2_EU_VW_P0879D (EU) (radio 3Q0 035 864, index none/A/B/C) with cluster AID 1 5NA 920 791 (index none/A/B) (12.3 inch, 1440x540). Not for US/North America, not for other trains, not for AID 2.
# Not for US/North America and not for other trains. Jedes abweichende Geraet wird abgelehnt. / Any other unit is refused.
# Aufruf / Usage:  ksh install.sh --check   (nur pruefen, nichts am Geraet aendern / verify only, change nothing on the unit)
#                  ksh install.sh           (installieren / install)
# Jede Meldung steht zuerst auf Deutsch, darunter auf Englisch. / Every message is German first, English below.
#
# Sicherungen / Backups: Jede Datei, die geaendert oder ueberschrieben wird, wird VOR der Installation
# 1. auf dem Geraet gesichert (/extbin/apps/mst2-eu-carplay-maps-backup) UND
# 2. zusaetzlich auf der SD-Karte (SD_BACKUP_DIR, Standard: sd-backup/backup-<n> neben diesem Installer).
# Ist die SD-Karte nicht beschreibbar, wird VOR jeder Aenderung abgebrochen.
# Every file that is modified or overwritten is backed up BEFORE installation 1. on the unit and 2. additionally on
# the SD card. If the SD card is not writable, the installer aborts BEFORE any change.
#
# Seit beta.25 / since beta.25: (1) Jede Datei wird erst unter dem Namen <Ziel>.new im selben Ordner fertig geschrieben und geprueft und dann mit mv
# an ihre Stelle gesetzt (ein Abbruch mitten im Kopieren laesst die alte Datei ganz; ohne mv oder bei einem Fehler von mv: wie bisher direkt kopieren).
# (2) Vor jeder Aenderung werden Groesse (und SHA-256, wenn das Radio sha256sum hat) ALLER mitgelieferten Dateien gegen stage.conf geprueft, nicht nur
# die der vorbereiteten runHMI.sh und procman_core.cfg. (3) Ein Ordner mst2-eu-carplay-maps, den es schon gibt (z. B. mit Optionsdateien des Besitzers),
# bleibt mit seinem Inhalt stehen. / (1) Every file is first written completely as <target>.new in the same folder and verified, then moved into place
# with mv (an abort in the middle of copying leaves the old file whole; without mv, or if mv fails: copied directly as before). (2) Before any change the
# size (and SHA-256 when the radio has sha256sum) of ALL shipped files is checked against stage.conf, not only of the prepared runHMI.sh and procman_core.cfg.
# (3) A folder mst2-eu-carplay-maps that already exists (e.g. with the owner's option files) stays with its content.

set -u

# Eigener Ordner ohne dirname (fehlt auf dem Radio) / own folder without dirname (missing on the radio)
case $0 in
    */*)
        _sd=${0%/*}
        [ -n "$_sd" ] || _sd=/
        ;;
    *) _sd=. ;;
esac
SELF_DIR=$(cd "$_sd" && pwd)
# APP_ROOT, ETC_DIR und SD_BACKUP_DIR lassen sich fuer Tests/Notfaelle umbiegen / can be redirected for tests/emergencies
APP_ROOT=${APP_ROOT:-/extbin/apps}
ETC_DIR=${ETC_DIR:-/etc}
SD_BACKUP_DIR=${SD_BACKUP_DIR:-}
# Journal des Boot-Schleifen-Schutzes (beta.14, docs/SCHUTZ.md): liegt auf dem Persistenz-Speicher, damit er einen Neustart des Radios ueberlebt
# Journal of the boot-loop breaker (beta.14, docs/SCHUTZ.md): on the persistence partition so that it survives a reset of the radio
PERSIST_DIR=${PERSIST_DIR:-/persistence}
JOURNAL=$PERSIST_DIR/mst2-eu-boot.dat
AP_JOURNAL=$PERSIST_DIR/mst2-eu-ap.dat   # Stufen-Journal der CarPlay-Haken (beta.18) / level journal of the CarPlay hooks (beta.18)
INSTALL_DIR=$APP_ROOT/mst2-eu-carplay-maps
BACKUP_DIR=$APP_ROOT/mst2-eu-carplay-maps-backup
MARKER=$INSTALL_DIR/.installed
JAR_FILE=$INSTALL_DIR/mst2-eu-rgi-hmi.jar
# Pfad, der in runHMI.sh eingetragen wird: immer der echte Pfad auf dem Geraet, auch im Testlauf
# Path written into runHMI.sh: always the real path on the unit, also in rehearsals
JAR_REF=/extbin/apps/mst2-eu-carplay-maps/mst2-eu-rgi-hmi.jar
CHECK_ONLY=0
[ "${1:-}" = "--check" ] && CHECK_ONLY=1
SD_CREATED=0
BACKUP_FILES="iap2.cfg runHMI.sh bundles.properties procman_core.cfg"
# Die vier Dateien des Radios, die ersetzt werden, und die Nutzlast im eigenen Ordner / the four radio files that get replaced, and the payload in the own folder
LIVE_FILES="$APP_ROOT/cfg/iap2.cfg $APP_ROOT/hmi/HMI/runHMI.sh $APP_ROOT/hmi/HMI/config/bundles.properties $ETC_DIR/procman_core.cfg"
PAYLOAD_FILES="libmst2_eu_ipod.so libmst2_eu_launch.so libmst2_eu_video_gate.so libmst2_eu_airplay.so mst2-eu-rgi-hmi.jar mst2-eu-decoder"
COPY_ATOMIC=0     # Dateien, die ueber <Ziel>.new und mv an ihre Stelle kamen / files put in place via <target>.new and mv
COPY_DIRECT=0     # Dateien, die direkt kopiert wurden (kein mv oder Fehlschlag dieses Wegs) / files copied directly (no mv, or that way failed)

fail() {
    echo "FEHLER: $1"
    echo "  ERROR: $2"
    echo "WICHTIG: Bitte nichts loeschen - wir brauchen die Protokolle (Logs) und die Sicherungen, um den Fehler zu finden."
    echo "  IMPORTANT: Please do not delete anything - we need the logs and the backups to find the error."
    exit 1
}

bytes() {
    t_size "$1"
}

# expect_pair DATEI "GROESSE SHA256" NAME: Groesse immer, SHA-256 wenn sha256sum vorhanden ist
# expect_pair FILE "SIZE SHA256" NAME: size always, SHA-256 when sha256sum is available
expect_pair() {
    [ -f "$1" ] || fail "Datei fehlt: $1" "missing file: $1"
    WANT_SIZE=${2%% *}
    WANT_HASH=${2##* }
    ACTUAL=$(bytes "$1")
    [ "$ACTUAL" = "$WANT_SIZE" ] || fail "$3: unerwartete Groesse ($ACTUAL, erwartet $WANT_SIZE); das ist nicht $TARGET_TRAIN" "$3: unexpected size ($ACTUAL, expected $WANT_SIZE); this is not $TARGET_TRAIN"
    if [ "$H_sha256sum" = "1" ]; then
        ACTUAL_HASH=$(t_sha "$1")
        [ "$ACTUAL_HASH" = "$WANT_HASH" ] || fail "$3: unerwarteter SHA-256; das ist nicht $TARGET_TRAIN" "$3: unexpected SHA-256; this is not $TARGET_TRAIN"
    else
        echo "Hinweis: sha256sum fehlt, geprueft wird nur die Groesse ($3)."
        echo "  Note: sha256sum is missing, only the size is checked ($3)."
    fi
}

# package_pair DATEI STAGE-VARIABLE NAME: eine mitgelieferte Datei gegen stage.conf pruefen (Groesse immer, SHA-256 wenn sha256sum da ist)
# package_pair FILE STAGE-VARIABLE NAME: check a shipped file against stage.conf (size always, SHA-256 when sha256sum is available)
package_pair() {
    [ -f "$1" ] || fail "Datei fehlt im Paket: $1 - es wurde nichts geaendert" "missing file in the package: $1 - nothing was changed"
    eval "PP_WANT=\${$2:-}"
    [ -n "$PP_WANT" ] || fail "stage.conf kennt $2 nicht: das Paket passt nicht zusammen - es wurde nichts geaendert" "stage.conf does not know $2: the package does not fit together - nothing was changed"
    PP_SIZE=$(bytes "$1")
    [ "$PP_SIZE" = "${PP_WANT%% *}" ] || fail "$3: Groesse im Paket stimmt nicht ($PP_SIZE, erwartet ${PP_WANT%% *}); die Karte wurde unvollstaendig oder fehlerhaft kopiert - es wurde nichts geaendert" "$3: size in the package is wrong ($PP_SIZE, expected ${PP_WANT%% *}); the card was copied incompletely or with errors - nothing was changed"
    if [ "$H_sha256sum" = "1" ]; then
        [ "$(t_sha "$1")" = "${PP_WANT##* }" ] || fail "$3: SHA-256 im Paket stimmt nicht; die Karte wurde fehlerhaft kopiert - es wurde nichts geaendert" "$3: SHA-256 in the package is wrong; the card was copied with errors - nothing was changed"
    fi
}

# Eine Datei sicher an ihre Stelle bringen (beta.25): zuerst unter <Ziel>.new im selben Ordner schreiben, Rechte setzen, gegen die Quelle pruefen, dann mit mv
# an die Stelle setzen (Umbenennen im selben Ordner) und noch einmal pruefen. Klappt das nicht (oder fehlt mv), wird wie bisher direkt kopiert.
# Put a file in place safely (beta.25): write <target>.new in the same folder first, set the permissions, verify against the source, then move it into place
# with mv (a rename within one folder) and verify again. If that fails (or mv is missing), copy directly as before.
copy_checked() {
    SOURCE=$1
    DESTINATION=$2
    MODE=$3
    if [ "$H_mv" = "1" ]; then
        TMP_DEST=$DESTINATION.new
        rm -f "${TMP_DEST:?}"
        if cp "$SOURCE" "$TMP_DEST" && chmod "$MODE" "$TMP_DEST" && t_same "$SOURCE" "$TMP_DEST" && t_mv "$TMP_DEST" "$DESTINATION" && t_same "$SOURCE" "$DESTINATION"; then
            COPY_ATOMIC=$((COPY_ATOMIC + 1))
            return 0
        fi
        rm -f "${TMP_DEST:?}"
        echo "Hinweis: $DESTINATION ging nicht ueber <Ziel>.new und mv; es wird direkt kopiert."
        echo "  Note: $DESTINATION did not go via <target>.new and mv; copying it directly."
    fi
    COPY_DIRECT=$((COPY_DIRECT + 1))
    cp "$SOURCE" "$DESTINATION" || return 1
    chmod "$MODE" "$DESTINATION" || return 1
    t_same "$SOURCE" "$DESTINATION" || return 1
    return 0
}

# Reste von <Ziel>.new entfernen (nach einem Abbruch oder vor der Installation) / remove leftovers of <target>.new (after an abort or before the install)
remove_new_leftovers() {
    for _lf in $LIVE_FILES; do
        rm -f "${_lf:?}.new"
    done
    for _lf in $PAYLOAD_FILES; do
        rm -f "${INSTALL_DIR:?}/${_lf:?}.new"
    done
}

# Ist das Ziel auf der SD-Karte beschreibbar? Prueft den naechsten vorhandenen Ordner (legt NICHTS an).
# Is the SD target writable? Checks the nearest existing directory (creates NOTHING).
sd_writable() {
    D=$1
    while [ ! -d "$D" ]; do
        [ -e "$D" ] && return 1
        P=$(t_dirname "$D")
        [ "$P" = "$D" ] && return 1
        D=$P
    done
    mount -uw "$D" >/dev/null 2>&1
    t_writetest "$D" || return 1
    return 0
}

remove_sd_partial() {
    [ "$SD_CREATED" = "1" ] || return 0
    for f in $BACKUP_FILES runHMI.variant MANIFEST.txt LIESMICH.txt; do
        rm -f "${SD_BACKUP_DIR:?}/${f:?}"
    done
    t_rmdir "$SD_BACKUP_DIR"
}

discard_incomplete_backup() {
    for f in $BACKUP_FILES runHMI.variant; do
        rm -f "${BACKUP_DIR:?}/${f:?}"
    done
    t_rmdir "$BACKUP_DIR"
    remove_sd_partial
    fail "$1; es wurde keine Live-Datei geaendert" "$1; no live files were changed"
}

rollback() {
    echo "Installation fehlgeschlagen; Originaldateien werden wiederhergestellt..."
    echo "  Install failed; restoring stock files..."
    [ -f "$BACKUP_DIR/iap2.cfg" ] && cp "$BACKUP_DIR/iap2.cfg" "$APP_ROOT/cfg/iap2.cfg"
    [ -f "$BACKUP_DIR/runHMI.sh" ] && cp "$BACKUP_DIR/runHMI.sh" "$APP_ROOT/hmi/HMI/runHMI.sh"
    [ -f "$BACKUP_DIR/bundles.properties" ] && cp "$BACKUP_DIR/bundles.properties" "$APP_ROOT/hmi/HMI/config/bundles.properties"
    [ -f "$BACKUP_DIR/procman_core.cfg" ] && cp "$BACKUP_DIR/procman_core.cfg" "$ETC_DIR/procman_core.cfg"
    chmod 644 "$APP_ROOT/cfg/iap2.cfg" "$APP_ROOT/hmi/HMI/config/bundles.properties" "$ETC_DIR/procman_core.cfg" 2>/dev/null
    chmod 755 "$APP_ROOT/hmi/HMI/runHMI.sh" 2>/dev/null
    rm -f "${INSTALL_DIR:?}/libmst2_eu_ipod.so" "${INSTALL_DIR:?}/libmst2_eu_launch.so"
    rm -f "${INSTALL_DIR:?}/libmst2_eu_video_gate.so" "${INSTALL_DIR:?}/libmst2_eu_airplay.so"
    rm -f "${INSTALL_DIR:?}/mst2-eu-rgi-hmi.jar" "${MARKER:?}"
    rm -f "${INSTALL_DIR:?}/mst2-eu-decoder"
    remove_new_leftovers
    # der eigene Ordner geht nur weg, wenn er leer ist (Optionsdateien des Besitzers bleiben) / the own folder goes only when empty (the owner's option files stay)
    t_rmdir "$INSTALL_DIR"
    t_sync
    echo "Originaldateien wiederhergestellt. NICHT neu starten, bevor die Fehler oben verstanden sind."
    echo "  Stock files restored. Do not reboot until the errors above are understood."
    echo "Die Sicherungen bleiben erhalten: $BACKUP_DIR und $SD_BACKUP_DIR"
    echo "  The backups are kept: $BACKUP_DIR and $SD_BACKUP_DIR"
    exit 1
}

# grep ohne Zeichensatz-Probleme (Dateien koennen Fuellbytes enthalten) / grep without locale trouble (files may contain filler bytes)
g() {
    LC_ALL=C grep "$@"
}

# CRC-Vertrag / CRC contract: Die SystemManager des Radios prueft Laenge und CRC32 von /etc/procman_core.cfg und runHMI.sh. Darum werden
# die geaenderten Dateien NICHT auf dem Radio erzeugt, sondern fertig mitgeliefert (patched/): gleiche Laenge und gleiche CRC32 wie das Original,
# beim Bau mit tools/crc-neutral.cjs hergestellt und geprueft. Auf dem Radio gibt es kein cksum zum Nachrechnen.
# The SystemManager of the radio checks length and CRC32 of /etc/procman_core.cfg and runHMI.sh. The changed files are therefore NOT made on
# the radio but shipped ready-made (patched/): same length and same CRC32 as the original, produced and verified at build time.

[ -f "$SELF_DIR/tools.sh" ] || fail "tools.sh fehlt in $SELF_DIR" "tools.sh is missing in $SELF_DIR"
. "$SELF_DIR/tools.sh" || fail "tools.sh nicht lesbar" "tools.sh is unreadable"
[ -f "$SELF_DIR/stage.conf" ] || fail "stage.conf fehlt in $SELF_DIR" "stage.conf is missing in $SELF_DIR"
. "$SELF_DIR/stage.conf" || fail "stage.conf nicht lesbar" "stage.conf is unreadable"

if [ -z "$SD_BACKUP_DIR" ]; then
    SDN=1
    while [ -e "$SELF_DIR/sd-backup/backup-$SDN" ]; do SDN=$((SDN + 1)); done
    SD_BACKUP_DIR=$SELF_DIR/sd-backup/backup-$SDN
fi

echo "MST2 CarPlay Maps - Installer (Beta)"
echo "Ziel / Target: $TARGET_TRAIN (MU $TARGET_MU), Kennung / id: $TARGET_ID"
echo "Paketversion / package version: ${STAGE_VERSION:-unbekannt / unknown}"
echo "Startpfad / start path: ${STARTPATH:-kette}"
echo "Sicherung auf der SD-Karte / SD backup: $SD_BACKUP_DIR"
echo "Vorgesehene Hardware / intended hardware: Radio 3Q0 035 864 (ohne Index/A/B/C), Kombi AID 1 5NA 920 791 (ohne Index/A/B) / radio 3Q0 035 864 (no index/A/B/C), cluster AID 1 5NA 920 791 (no index/A/B)"
echo "Kombi / cluster: nur AID 1 (12,3 Zoll, 1440x540), NICHT AID 2 (10,25 Zoll, 1280x480); der Installer kann das nicht pruefen. / only AID 1 (12.3 inch, 1440x540), NOT AID 2 (10.25 inch, 1280x480); the installer cannot check this."
echo

t_report
t_isroot || fail "als root starten (Root-Shell)" "run this script from a root shell"
MISSING=$(t_missing_essential)
[ -z "$MISSING" ] || fail "auf diesem Radio fehlen zwingend benoetigte Programme:$MISSING - es wurde nichts geaendert" "essential programs are missing on this radio:$MISSING - nothing was changed"
if [ "$(t_same_method)" = "groesse-size" ]; then
    echo "Hinweis: Das Radio hat weder cmp, diff, sha256sum noch cksum; kopierte Dateien werden nur ueber ihre Groesse geprueft."
    echo "  Note: the radio has no cmp, diff, sha256sum or cksum; copied files are verified by size only."
fi
[ -d "$SELF_DIR/payload" ] || fail "Ordner payload fehlt" "payload directory is missing"
[ -d "$SELF_DIR/patched" ] || fail "Ordner patched fehlt" "patched directory is missing"
[ ! -e "$MARKER" ] || fail "bereits installiert; zuerst uninstall.sh ausfuehren" "already installed; run uninstall.sh first"
[ ! -e "$BACKUP_DIR" ] || fail "Sicherungsordner existiert schon; bitte aufbewahren und die frühere Installation pruefen" "backup directory already exists; preserve it and inspect the previous install"

# Zuerst die SD-Karte: nicht beschreibbar = Abbruch, bevor irgendetwas geprueft oder geaendert wird
# SD card first: not writable = abort before anything is checked or changed
sd_writable "$SD_BACKUP_DIR" || fail "SD-Karte nicht beschreibbar (oder Sicherungsziel unbrauchbar): $SD_BACKUP_DIR - Abbruch, am Geraet wurde nichts geaendert" "SD card is not writable (or the backup target is unusable): $SD_BACKUP_DIR - aborting, nothing was changed on the unit"
[ ! -e "$SD_BACKUP_DIR" ] || fail "SD-Sicherungsordner existiert schon: $SD_BACKUP_DIR" "SD backup directory already exists: $SD_BACKUP_DIR"
echo "SD-Karte beschreibbar. / SD card is writable."

expect_pair "$APP_ROOT/cfg/iap2.cfg" "$EXPECT_IAP2" iap2.cfg
expect_pair "$APP_ROOT/hmi/HMI/config/bundles.properties" "$EXPECT_BUNDLES" bundles.properties
expect_pair "$ETC_DIR/procman_core.cfg" "$EXPECT_PROCMAN" procman_core.cfg

# runHMI.sh: Original oder bekannte Community-Variante (z. B. NavIgnore) / stock or known community variant (e.g. NavIgnore)
HMI_LIVE=$APP_ROOT/hmi/HMI/runHMI.sh
[ -f "$HMI_LIVE" ] || fail "Datei fehlt: $HMI_LIVE" "missing file: $HMI_LIVE"
HMI_VARIANT=STOCK
g -q 'NavActiveIgnore.jar' "$HMI_LIVE" && HMI_VARIANT=NAVIGNORE
case " $HMI_VARIANTS " in
    *" $HMI_VARIANT "*) ;;
    *) fail "runHMI.sh ist eine unbekannte Variante ($HMI_VARIANT)" "runHMI.sh is an unknown variant ($HMI_VARIANT)" ;;
esac
eval "HMI_EXPECT=\$EXPECT_HMI_$HMI_VARIANT"
expect_pair "$HMI_LIVE" "$HMI_EXPECT" "runHMI.sh ($HMI_VARIANT)"
echo "runHMI.sh-Variante / variant: $HMI_VARIANT"
g -q "$JAR_REF" "$HMI_LIVE" && fail "runHMI.sh enthaelt das Jar schon" "runHMI.sh already contains the jar"

grep -q 'CarPlay.*-c15' "$ETC_DIR/procman_core.cfg" || fail "CarPlay-Dienst nicht gefunden" "CarPlay service was not found"
grep -q 'NavigationServer.*NavServer.cfg' "$ETC_DIR/procman_core.cfg" || fail "NavigationServer-Dienst nicht gefunden" "NavigationServer service was not found"
grep -q 'LD_PRELOAD=.*/mst2-eu-carplay-maps' "$ETC_DIR/procman_core.cfg" && fail "Prozesskonfiguration ist schon veraendert" "procman configuration is already modified"

# Vorbereitete Dateien waehlen und pruefen (noch ohne etwas zu aendern) / choose and verify the prepared files (nothing changed yet)
case $HMI_VARIANT in
    STOCK) HMI_PREPARED=$SELF_DIR/patched/hmi/HMI/runHMI.sh ;;
    NAVIGNORE) HMI_PREPARED=$SELF_DIR/patched/hmi/HMI/runHMI.navignore.sh ;;
    *) HMI_PREPARED="" ;;
esac
[ -n "$HMI_PREPARED" ] && [ -f "$HMI_PREPARED" ] || fail "das Paket enthaelt keine vorbereitete runHMI.sh fuer die Variante $HMI_VARIANT - es wurde nichts geaendert" "the package has no prepared runHMI.sh for variant $HMI_VARIANT - nothing was changed"
eval "HMI_PREPARED_EXPECT=\$EXPECT_PATCHED_HMI_$HMI_VARIANT"
expect_pair "$HMI_PREPARED" "$HMI_PREPARED_EXPECT" "vorbereitete runHMI.sh / prepared runHMI.sh ($HMI_VARIANT)"
expect_pair "$SELF_DIR/patched/etc/procman_core.cfg" "$EXPECT_PATCHED_PROCMAN" "vorbereitete procman_core.cfg / prepared procman_core.cfg"
# Alle uebrigen mitgelieferten Dateien (beta.25): Groesse bzw. SHA-256 laut stage.conf, damit eine halb kopierte oder beschaedigte Karte VOR jeder Aenderung auffaellt
# All other shipped files (beta.25): size or SHA-256 per stage.conf, so that a half-copied or damaged card is noticed BEFORE any change
package_pair "$SELF_DIR/payload/libmst2_eu_ipod.so" EXPECT_PAYLOAD_IPOD "libmst2_eu_ipod.so"
package_pair "$SELF_DIR/payload/libmst2_eu_launch.so" EXPECT_PAYLOAD_LAUNCH "libmst2_eu_launch.so"
package_pair "$SELF_DIR/payload/libmst2_eu_video_gate.so" EXPECT_PAYLOAD_GATE "libmst2_eu_video_gate.so"
package_pair "$SELF_DIR/payload/libmst2_eu_airplay.so" EXPECT_PAYLOAD_AIRPLAY "libmst2_eu_airplay.so"
package_pair "$SELF_DIR/payload/mst2-eu-rgi-hmi.jar" EXPECT_PAYLOAD_JAR "mst2-eu-rgi-hmi.jar"
# Das Decoder-Programm (ab beta.34) gehoert zum Paket, wenn stage.conf es nennt oder die Datei da ist; dann wird es wie die anderen geprueft.
# The decoder program (from beta.34) belongs to the package when stage.conf names it or the file is there; then it is checked like the others.
if [ -n "${EXPECT_PAYLOAD_DECODER:-}" ] || [ -f "$SELF_DIR/payload/mst2-eu-decoder" ]; then
    package_pair "$SELF_DIR/payload/mst2-eu-decoder" EXPECT_PAYLOAD_DECODER "mst2-eu-decoder"
fi
package_pair "$SELF_DIR/patched/cfg/iap2.cfg" EXPECT_PATCHED_IAP2 "patched/cfg/iap2.cfg"
package_pair "$SELF_DIR/patched/hmi/HMI/config/bundles.properties" EXPECT_PATCHED_BUNDLES "patched/hmi/HMI/config/bundles.properties"
[ "$(g -c "$JAR_REF" "$HMI_PREPARED")" = "1" ] || fail "Pruefung der vorbereiteten runHMI.sh fehlgeschlagen (Jar-Zahl)" "prepared runHMI.sh check failed (jar count)"
# beta.40: Stand der Oberflaeche. Zwei Softwarestaende (P0879D, P0883D) haben gleich grosse Dateien; ohne sha256sum auf dem Radio saehe die
# Groessenpruefung keinen Unterschied. Darum wird die Zeile VERSION=... der runHMI.sh des Radios gelesen (nur Shell, erste 40 Zeilen).
# beta.40: interface version. Two software trains (P0879D, P0883D) have files of the same size; without sha256sum on the radio the size check
# sees no difference. So the line VERSION=... of the radio's runHMI.sh is read (shell only, first 40 lines).
if [ -n "${EXPECT_HMI_VERSION:-}" ]; then
    HMI_VERSION_OK=0
    _n=0
    while IFS= read -r _l && [ "$_n" -lt 40 ]; do
        _n=$((_n + 1))
        case "$_l" in "VERSION=$EXPECT_HMI_VERSION") HMI_VERSION_OK=1; break ;; esac
    done < "$HMI_LIVE"
    [ "$HMI_VERSION_OK" = "1" ] || fail "das Radio hat einen anderen Softwarestand als dieses Paket (erwartet: Oberflaeche $EXPECT_HMI_VERSION, $TARGET_TRAIN) - es wurde nichts geaendert" "the radio has another software version than this package (expected: interface $EXPECT_HMI_VERSION, $TARGET_TRAIN) - nothing was changed"
fi
# CRC-Vertrag: gleiche Laenge wie die Datei auf dem Radio / CRC contract: same length as the file on the radio
[ "$(t_size "$HMI_PREPARED")" = "$(t_size "$HMI_LIVE")" ] || fail "vorbereitete runHMI.sh hat nicht die Laenge der Datei auf dem Radio (CRC-Vertrag)" "prepared runHMI.sh does not have the length of the file on the radio (CRC contract)"
[ "$(t_size "$SELF_DIR/patched/etc/procman_core.cfg")" = "$(t_size "$ETC_DIR/procman_core.cfg")" ] || fail "vorbereitete procman_core.cfg hat nicht die Laenge der Datei auf dem Radio (CRC-Vertrag)" "prepared procman_core.cfg does not have the length of the file on the radio (CRC contract)"
if [ "$HMI_VARIANT" = "NAVIGNORE" ]; then
    g -q 'NavActiveIgnore.jar' "$HMI_PREPARED" || fail "NavIgnore-Zeile fehlt in der vorbereiteten runHMI.sh" "the NavIgnore line is missing in the prepared runHMI.sh"
fi

if [ -d "$PERSIST_DIR" ]; then
    echo "Boot-Schleifen-Schutz: Speicher $PERSIST_DIR ist vorhanden (die Schreibprobe folgt erst bei der Installation, vor jeder Aenderung)."
    echo "  Boot-loop breaker: storage $PERSIST_DIR exists (the write test follows at install time, before any change)."
else
    [ -f "$SELF_DIR/../schutz-optional.txt" ] || fail "$PERSIST_DIR fehlt: der Boot-Schleifen-Schutz waere unwirksam (Ausnahme: Datei schutz-optional.txt im Ordner mst2d-carplay-aid der Karte)" "$PERSIST_DIR is missing: the boot-loop breaker would not work (exception: file schutz-optional.txt in the card's mst2d-carplay-aid folder)"
    echo "WARNUNG: $PERSIST_DIR fehlt; schutz-optional.txt liegt auf der Karte, deshalb geht es ohne Boot-Schleifen-Schutz weiter."
    echo "  WARNING: $PERSIST_DIR is missing; schutz-optional.txt is on the card, so this goes on without the boot-loop breaker."
fi

if [ "$CHECK_ONLY" = "1" ]; then
    echo
    echo "Pruefung bestanden. Am Geraet wurde NICHTS geaendert."
    echo "  Check passed. NOTHING was changed on the unit."
    exit 0
fi

# QNX akzeptiert mount -uw auf einem bereits eingehaengten Dateisystem. / QNX accepts mount -uw on a mounted filesystem.
mount -uw / >/dev/null 2>&1
mount -uw "$APP_ROOT" >/dev/null 2>&1
t_writetest "$APP_ROOT" || fail "$APP_ROOT ist nicht beschreibbar" "$APP_ROOT is not writable"
t_writetest "$ETC_DIR" || fail "$ETC_DIR ist nicht beschreibbar; nichts wurde geaendert" "$ETC_DIR is not writable; no files were changed"
# Boot-Schleifen-Schutz: ohne beschreibbaren Speicher haette er keine Wirkung (Neustart loescht den RAM), also VOR jeder Aenderung abbrechen
if t_writetest "$PERSIST_DIR"; then
    JOURNAL_OK=1
else
    JOURNAL_OK=0
    [ -f "$SELF_DIR/../schutz-optional.txt" ] || fail "$PERSIST_DIR ist nicht beschreibbar: der Boot-Schleifen-Schutz waere unwirksam; nichts wurde geaendert (Ausnahme: Datei schutz-optional.txt im Ordner mst2d-carplay-aid der Karte)" "$PERSIST_DIR is not writable: the boot-loop breaker would not work; no files were changed (exception: file schutz-optional.txt in the card's mst2d-carplay-aid folder)"
    echo "WARNUNG: $PERSIST_DIR ist nicht beschreibbar; schutz-optional.txt liegt auf der Karte, die Installation geht OHNE Boot-Schleifen-Schutz weiter."
    echo "  WARNING: $PERSIST_DIR is not writable; schutz-optional.txt is on the card, the installation goes on WITHOUT the boot-loop breaker."
fi

# Sicherung 1: auf dem Geraet / backup 1: on the unit
mkdir "$BACKUP_DIR" || fail "Sicherungsordner nicht anlegbar" "could not create backup directory"
cp "$APP_ROOT/cfg/iap2.cfg" "$BACKUP_DIR/iap2.cfg" || discard_incomplete_backup "iap2.cfg nicht sicherbar"
cp "$HMI_LIVE" "$BACKUP_DIR/runHMI.sh" || discard_incomplete_backup "runHMI.sh nicht sicherbar"
cp "$APP_ROOT/hmi/HMI/config/bundles.properties" "$BACKUP_DIR/bundles.properties" || discard_incomplete_backup "bundles.properties nicht sicherbar"
cp "$ETC_DIR/procman_core.cfg" "$BACKUP_DIR/procman_core.cfg" || discard_incomplete_backup "procman_core.cfg nicht sicherbar"
chmod 644 "$BACKUP_DIR/iap2.cfg" "$BACKUP_DIR/bundles.properties" "$BACKUP_DIR/procman_core.cfg" || discard_incomplete_backup "Rechte der Sicherung nicht setzbar"
chmod 755 "$BACKUP_DIR/runHMI.sh" || discard_incomplete_backup "Rechte der Sicherung nicht setzbar"
t_same "$APP_ROOT/cfg/iap2.cfg" "$BACKUP_DIR/iap2.cfg" || discard_incomplete_backup "Pruefung der iap2.cfg-Sicherung fehlgeschlagen"
t_same "$HMI_LIVE" "$BACKUP_DIR/runHMI.sh" || discard_incomplete_backup "Pruefung der runHMI.sh-Sicherung fehlgeschlagen"
t_same "$APP_ROOT/hmi/HMI/config/bundles.properties" "$BACKUP_DIR/bundles.properties" || discard_incomplete_backup "Pruefung der bundles.properties-Sicherung fehlgeschlagen"
t_same "$ETC_DIR/procman_core.cfg" "$BACKUP_DIR/procman_core.cfg" || discard_incomplete_backup "Pruefung der procman_core.cfg-Sicherung fehlgeschlagen"
echo "$HMI_VARIANT" > "$BACKUP_DIR/runHMI.variant"

# Sicherung 2: zusaetzlich auf der SD-Karte, jede Datei gegen das Original geprueft
# backup 2: additionally on the SD card, every file verified against the original
mkdir -p "$SD_BACKUP_DIR" || discard_incomplete_backup "SD-Sicherungsordner nicht anlegbar"
SD_CREATED=1
sd_copy() {  # Quelle Zielname
    cp "$1" "$SD_BACKUP_DIR/$2" || return 1
    t_same "$1" "$SD_BACKUP_DIR/$2" || return 1
    return 0
}
sd_copy "$APP_ROOT/cfg/iap2.cfg" iap2.cfg || discard_incomplete_backup "iap2.cfg nicht auf die SD-Karte sicherbar"
sd_copy "$HMI_LIVE" runHMI.sh || discard_incomplete_backup "runHMI.sh nicht auf die SD-Karte sicherbar"
sd_copy "$APP_ROOT/hmi/HMI/config/bundles.properties" bundles.properties || discard_incomplete_backup "bundles.properties nicht auf die SD-Karte sicherbar"
sd_copy "$ETC_DIR/procman_core.cfg" procman_core.cfg || discard_incomplete_backup "procman_core.cfg nicht auf die SD-Karte sicherbar"
echo "$HMI_VARIANT" > "$SD_BACKUP_DIR/runHMI.variant" || discard_incomplete_backup "SD-Sicherung nicht vollstaendig"
{
    echo "Ziel / target: $TARGET_TRAIN ($TARGET_ID)"
    echo "Datum / date: $(t_date)"
    echo "Pfade auf dem Geraet / paths on the unit: $APP_ROOT/cfg/iap2.cfg, $HMI_LIVE, $APP_ROOT/hmi/HMI/config/bundles.properties, $ETC_DIR/procman_core.cfg"
    for f in $BACKUP_FILES; do
        if [ "$H_sha256sum" = "1" ]; then
            echo "$(bytes "$SD_BACKUP_DIR/$f") $(t_sha "$SD_BACKUP_DIR/$f") $f"
        else
            echo "$(bytes "$SD_BACKUP_DIR/$f") - $f"
        fi
    done
} > "$SD_BACKUP_DIR/MANIFEST.txt" || discard_incomplete_backup "SD-Sicherung nicht vollstaendig"
{
    echo "Sicherung der Originaldateien vor der Installation von MST2 CarPlay Maps. Zur Analyse aufbewahren."
    echo "  Backup of the original files before installing MST2 CarPlay Maps. Keep for analysis."
} > "$SD_BACKUP_DIR/LIESMICH.txt" || discard_incomplete_backup "SD-Sicherung nicht vollstaendig"
for f in $BACKUP_FILES; do
    t_same "$SD_BACKUP_DIR/$f" "$BACKUP_DIR/$f" || discard_incomplete_backup "SD-Sicherung weicht von der Geraete-Sicherung ab ($f)"
done
echo "Sicherungen angelegt und geprueft: $BACKUP_DIR und $SD_BACKUP_DIR"
echo "  Backups created and verified: $BACKUP_DIR and $SD_BACKUP_DIR"

# Den eigenen Ordner gibt es evtl. schon (z. B. mit Optionsdateien des Besitzers): er bleibt mit seinem Inhalt stehen, die Nutzlast kommt darueber
# The own folder may exist already (e.g. with the owner's option files): it stays with its content, the payload goes over it
if [ -d "$INSTALL_DIR" ]; then
    echo "Hinweis: Der Ordner $INSTALL_DIR existiert schon (ohne Markierung); sein Inhalt bleibt stehen:"
    echo "  Note: the folder $INSTALL_DIR exists already (without marker); its content stays:"
    t_lsall "$INSTALL_DIR"
else
    mkdir "$INSTALL_DIR" || rollback
fi
remove_new_leftovers
copy_checked "$SELF_DIR/payload/libmst2_eu_ipod.so" "$INSTALL_DIR/libmst2_eu_ipod.so" 755 || rollback
copy_checked "$SELF_DIR/payload/libmst2_eu_launch.so" "$INSTALL_DIR/libmst2_eu_launch.so" 755 || rollback
copy_checked "$SELF_DIR/payload/libmst2_eu_video_gate.so" "$INSTALL_DIR/libmst2_eu_video_gate.so" 755 || rollback
copy_checked "$SELF_DIR/payload/libmst2_eu_airplay.so" "$INSTALL_DIR/libmst2_eu_airplay.so" 755 || rollback
copy_checked "$SELF_DIR/payload/mst2-eu-rgi-hmi.jar" "$JAR_FILE" 644 || rollback
if [ -f "$SELF_DIR/payload/mst2-eu-decoder" ]; then
    copy_checked "$SELF_DIR/payload/mst2-eu-decoder" "$INSTALL_DIR/mst2-eu-decoder" 755 || rollback
else
    rm -f "${INSTALL_DIR:?}/mst2-eu-decoder"     # ein Paket ohne das Programm laesst kein altes stehen / a package without the program leaves no old one behind
fi
copy_checked "$SELF_DIR/patched/cfg/iap2.cfg" "$APP_ROOT/cfg/iap2.cfg" 644 || rollback
copy_checked "$HMI_PREPARED" "$HMI_LIVE" 755 || rollback
copy_checked "$SELF_DIR/patched/hmi/HMI/config/bundles.properties" "$APP_ROOT/hmi/HMI/config/bundles.properties" 644 || rollback
copy_checked "$SELF_DIR/patched/etc/procman_core.cfg" "$ETC_DIR/procman_core.cfg" 644 || rollback

echo "$TARGET_TRAIN ${STAGE_VERSION:-beta}" > "$MARKER" || rollback
# Frisches Journal: der naechste Start ist der Probelauf (ein altes, ausgeloestes Journal darf nicht stehen bleiben)
# Fresh journal: the next boot is the trial run (an old tripped journal must not stay)
rm -f "${JOURNAL:?}"
[ ! -e "$JOURNAL" ] || rollback
# Frische Haken-Stufen (beta.18): die naechste CarPlay-Verbindung beginnt wieder bei der Startstufe (seit beta.22 die oberste, DCC_AP_START_LEVEL; ein altes
# Journal mit gesenkter Obergrenze darf nicht stehen bleiben). Das Protokoll mst2-eu-ap.log bleibt: es belegt, was vorher geschah, und seine Groessengrenze haelt es klein.
# Fresh hook levels (beta.18): the next CarPlay connection starts at the start level again (since beta.22 the top one, DCC_AP_START_LEVEL; an old journal with a lowered cap must not stay). The log
# mst2-eu-ap.log stays: it is the evidence of what happened before, and its size limit keeps it small.
rm -f "${AP_JOURNAL:?}"
[ ! -e "$AP_JOURNAL" ] || rollback
t_sync
t_have MountPathSync && MountPathSync "$APP_ROOT"
# Das Entfernen der Journale in /persistence soll auch ankommen, wenn das Radio gleich danach stromlos wird (Fehler werden verschluckt)
# the removal of the journals in /persistence should also arrive when the radio loses power right afterwards (errors are swallowed)
t_have MountPathSync && [ -d "$PERSIST_DIR" ] && MountPathSync "$PERSIST_DIR" >/dev/null 2>&1

# Voreinstellungen (beta.29), nur wenn der Besitzer keine eigene Datei hat; ein Fehler hier bricht nichts ab.
#   cards.mode = m: das iPhone zeichnet die Karte, das HMI veroeffentlicht die Fuehrungsdaten (Pfeile) selbst.
# Defaults (beta.29), only when the owner has no file of their own; a failure here aborts nothing.
#   cards.mode = m: the iPhone draws the map, the HMI publishes the guidance data (arrows) itself.
if [ ! -f "$INSTALL_DIR/cards.mode" ]; then
    echo m > "$INSTALL_DIR/cards.mode" && echo "Voreinstellung geschrieben / default written: cards.mode = m"
fi
# Karte ohne Ankunftszeit und Tempolimit, Fahrzeug in der Mitte (im Menue umschaltbar) / map without arrival time and speed limit, vehicle in the middle
[ -f "$INSTALL_DIR/eta.mode" ] || echo 0 > "$INSTALL_DIR/eta.mode"
[ -f "$INSTALL_DIR/speedlimit.mode" ] || echo 0 > "$INSTALL_DIR/speedlimit.mode"
[ -f "$INSTALL_DIR/layout.mode" ] || echo t > "$INSTALL_DIR/layout.mode"
# beta.36, beide Kombis in einem Paket: es wird keine display.conf mehr vorbelegt. Ohne Datei waehlt die Erweiterung die Werte nach dem Kombi des
# Fahrzeugs (12,3 Zoll: 800 x 480; 10,25 Zoll: 1010 x 376), erkannt an der Puffergroesse des Werks-Encoders. Eine Datei, die genau einer frueheren
# Voreinstellung entspricht, wird entfernt (sonst wuerde sie die Erkennung ueberstimmen); eine selbst geaenderte Datei bleibt und gilt weiter.
# beta.36, both clusters in one package: no display.conf is written by default any more. Without a file the mod picks the numbers for the cluster of
# the car (12.3 inch: 800 x 480; 10.25 inch: 1010 x 376), recognised by the buffer size of the factory encoder. A file that equals an earlier default
# exactly is removed (it would overrule the recognition); a file the owner changed stays and keeps deciding.
if [ -f "$INSTALL_DIR/display.conf" ]; then
    display_now="$(cat "$INSTALL_DIR/display.conf" 2>/dev/null)"
    for display_known in \
        "width=800 height=480 mm_w=193 mm_h=116 safe_x=127 safe_y=52 safe_w=546 safe_h=346 fps=20" \
        "width=1010 height=376 mm_w=244 mm_h=91 safe_x=0 safe_y=38 safe_w=1010 safe_h=298 fps=10" \
        "width=1010 height=376 mm_w=244 mm_h=91 safe_x=0 safe_y=38 safe_w=1010 safe_h=262 fps=10"; do
        if [ "$display_now" = "$(for v in $display_known; do echo "$v"; done)" ]; then
            rm -f "$INSTALL_DIR/display.conf" && echo "Fruehere Voreinstellung entfernt / earlier default removed: display.conf (die Werte folgen jetzt dem Kombi / the numbers now follow the cluster)"
            break
        fi
    done
fi
t_sync

echo "Dateien: $COPY_ATOMIC ueber <Ziel>.new und mv ersetzt, $COPY_DIRECT direkt kopiert. / files: $COPY_ATOMIC replaced via <target>.new and mv, $COPY_DIRECT copied directly."
echo
echo "Wenn etwas schiefgeht: Logs und Sicherungen aufheben und melden! / If anything goes wrong: keep and report the logs and backups!"
echo "Installation erfolgreich abgeschlossen."
echo "  Installation completed successfully."
if [ "$JOURNAL_OK" = "1" ]; then
    echo "Boot-Schleifen-Schutz aktiv: der naechste Start ist ein Probelauf; bleibt das Radio dabei keine 2 Minuten an, wird es beim 3. Mal ausgeschaltet."
    echo "  Boot-loop breaker active: the next boot is a trial run; if the radio does not stay up for 2 minutes, the mod switches itself off on the 3rd one."
fi
echo "Sicherung auf dem Geraet / backup on the unit: $BACKUP_DIR"
echo "Sicherung auf der SD-Karte / backup on the SD card: $SD_BACKUP_DIR"
echo "SD-Karte entfernen, dann das Geraet von Hand neu starten. / Remove the SD card, then reboot the unit manually."
echo "Telnet- oder serielle Verbindung fuer den ersten Start offen halten. / Keep serial/Telnet access available for the first boot."
