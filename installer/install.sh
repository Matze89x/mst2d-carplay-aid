#!/bin/ksh

# MST2 CarPlay AID - Installer (Beta). Gesteuert von stage.conf / driven by stage.conf.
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

# 0.5.0: die geaenderten Dateien werden auf dem Radio aus den Dateien des Radios gebaut (prepare_files) und liegen bis zum Ende dieses Laufs im RAM.
# 0.5.0: the changed files are made on the radio from the files of the radio (prepare_files) and stay in RAM until this run ends.
PREP=${MST2_WORK:-/dev/shmem}/mst2-eu-prep.$$
prep_clean() {
    rm -f "$PREP.iap2" "$PREP.bundles" "$PREP.procman" "$PREP.hmi"
    [ "${T_LOADED:-0}" = "1" ] && t_pkgtool_done
    return 0
}
trap prep_clean 0

fail() {
    prep_clean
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

# inst_is DATEI "GROESSE SHA256": hat die Datei auf dem Radio genau diese Groesse und diesen SHA-256? (ohne Abbruch)
# inst_is FILE "SIZE SHA256": does the file on the radio have exactly this size and SHA-256? (no abort)
inst_is() {
    [ -f "$1" ] && [ -n "$2" ] || return 1
    [ "$(t_size "$1")" = "${2%% *}" ] || return 1
    [ "$(t_sha "$1")" = "${2##* }" ]
}

# prepare_one REZEPT QUELLE ZIEL NAME: baut ZIEL aus QUELLE. Das Programm prueft selbst: QUELLE ist genau das Original, fuer das das Rezept gemacht
# wurde (SHA-256), und ZIEL ist genau die Datei, die beim Bau des Pakets herauskam (SHA-256). Sonst wird nichts geschrieben.
# prepare_one RECIPE SOURCE TARGET NAME: makes TARGET from SOURCE. The program checks by itself that SOURCE is exactly the stock file the recipe was
# made for and that TARGET is exactly the file that came out when the package was built (both by SHA-256). Otherwise nothing is written.
prepare_one() {
    [ -f "$1" ] || fail "im Paket fehlt das Rezept $1 - es wurde nichts geaendert" "the recipe $1 is missing in the package - nothing was changed"
    rm -f "$3"
    "$T_PKGTOOL" apply "$1" "$2" "$3" > /dev/null 2>&1
    _rc=$?
    case $_rc in
        0) return 0 ;;
        3) fail "$4 auf dem Radio ist nicht das Original von $TARGET_TRAIN - es wurde nichts geaendert" "$4 on the radio is not the stock file of $TARGET_TRAIN - nothing was changed" ;;
        4) fail "das Rezept fuer $4 ist beschaedigt; die Karte wurde fehlerhaft kopiert - es wurde nichts geaendert" "the recipe for $4 is damaged; the card was copied with errors - nothing was changed" ;;
        *) fail "$4 konnte nicht vorbereitet werden (Programm meldet $_rc) - es wurde nichts geaendert" "$4 could not be prepared (program returned $_rc) - nothing was changed" ;;
    esac
}
# prepare_files ORDNER-ODER-LEER: Quellen sind die Dateien des Radios (leer) oder die Sicherung der Originale auf dem Radio (beim Update)
# prepare_files FOLDER-OR-EMPTY: the sources are the files of the radio (empty) or the backup of the stock files on the radio (for an update)
prepare_files() {
    if [ -n "$1" ]; then
        _pi=$1/iap2.cfg; _pb=$1/bundles.properties; _pp=$1/procman_core.cfg; _ph=$1/runHMI.sh
    else
        _pi=$APP_ROOT/cfg/iap2.cfg; _pb=$APP_ROOT/hmi/HMI/config/bundles.properties; _pp=$ETC_DIR/procman_core.cfg; _ph=$APP_ROOT/hmi/HMI/runHMI.sh
    fi
    case $HMI_VARIANT in
        STOCK) _hr=$SELF_DIR/delta/hmi.stock.fwd ;;
        NAVIGNORE) _hr=$SELF_DIR/delta/hmi.navignore.fwd ;;
        *) fail "das Paket hat kein Rezept fuer die Variante $HMI_VARIANT von runHMI.sh - es wurde nichts geaendert" "the package has no recipe for variant $HMI_VARIANT of runHMI.sh - nothing was changed" ;;
    esac
    [ -f "$_hr" ] || fail "das Paket enthaelt keine vorbereitete runHMI.sh fuer die Variante $HMI_VARIANT - es wurde nichts geaendert" "the package has no prepared runHMI.sh for variant $HMI_VARIANT - nothing was changed"
    prepare_one "$SELF_DIR/delta/iap2.fwd" "$_pi" "$PREP.iap2" iap2.cfg
    prepare_one "$SELF_DIR/delta/bundles.fwd" "$_pb" "$PREP.bundles" bundles.properties
    prepare_one "$SELF_DIR/delta/procman.fwd" "$_pp" "$PREP.procman" procman_core.cfg
    prepare_one "$_hr" "$_ph" "$PREP.hmi" "runHMI.sh ($HMI_VARIANT)"
    HMI_PREPARED=$PREP.hmi
    echo "Geaenderte Dateien aus den Dateien des Radios gebaut und geprueft (SHA-256). / Changed files made from the files of the radio and verified (SHA-256)."
}

# ---- Update (beta.42) -------------------------------------------------------------------------------------------------------------------
# Eine vorhandene Installation ab beta.41 wird an Ort und Stelle auf diesen Stand gebracht. Regeln:
#   - nur von einem Stand, den stage.conf in UPDATE_FROM nennt (jeder genannte Sprung ist am Rechner geprobt); sonst: erst deinstallieren
#   - die Sicherung der Originale auf dem Radio muss vollstaendig sein und zum Softwarestand passen; sie wird NICHT angefasst
#   - die vier Systemdateien muessen die vorbereiteten Dateien dieses Pakets sein oder deren Laenge haben (dann werden sie ersetzt)
#   - die neue Nutzlast wird erst als <Ziel>.new daneben gelegt und geprueft; erst wenn alles da ist, wird getauscht
#   - waehrend des Tauschs liegt der Aus-Schalter /persistence/mst2-eu-off: faellt der Strom aus, bleiben alle Teile aus (Werkszustand im Betrieb),
#     bis das Update mit derselben Karte zu Ende gelaufen ist (Markierung .updating im eigenen Ordner) oder deinstalliert wurde
#   - die Einstellungen im eigenen Ordner und in /persistence bleiben; nach dem Update gilt wieder der Probelauf des Boot-Schutzes
# An existing installation from beta.41 on is brought to this version in place. Rules:
#   - only from a version that stage.conf names in UPDATE_FROM (every named jump is rehearsed on a computer); otherwise: uninstall first
#   - the backup of the stock files on the radio must be complete and fit the software train; it is NOT touched
#   - the four system files must be the prepared files of this package or have their length (then they are replaced)
#   - the new payload is first put next to the old one as <target>.new and verified; only when everything is there, it is swapped
#   - during the swap the off switch /persistence/mst2-eu-off is set: if the power fails, all parts stay off (factory behaviour) until the update
#     has run to its end with the same card (mark .updating in the own folder) or the mod was uninstalled
#   - the settings in the own folder and in /persistence stay; after the update the trial run of the boot protection applies again
UPDATING=$INSTALL_DIR/.updating
OFF_SWITCH=$PERSIST_DIR/mst2-eu-off

update_stop() {   # nach Beginn des Tauschs / after the swap has begun
    echo "FEHLER: $1"
    echo "  ERROR: $2"
    echo "Das Update ist NICHT fertig. Alle Teile bleiben ausgeschaltet (das Radio laeuft wie ab Werk), bis es fertig ist."
    echo "  The update is NOT complete. All parts stay switched off (the radio runs as from the factory) until it is."
    echo "Karte stecken lassen und das Radio neu starten: das Update wird wiederholt. Hilft das nicht: Deinstallationskarte (Karte 2)."
    echo "  Leave the card in and restart the radio: the update is repeated. If that does not help: uninstall card (card 2)."
    t_sync
    exit 1
}

upd_backup_state() {   # Zustand der Sicherung auf dem Radio als Text: je Datei Groesse und, wenn moeglich, SHA-256 / state of the backup on the radio as text
    for _bf in $BACKUP_FILES; do
        if [ "$H_sha256sum" = "1" ]; then
            echo "$_bf $(t_size "$BACKUP_DIR/$_bf") $(t_sha "$BACKUP_DIR/$_bf")"
        else
            echo "$_bf $(t_size "$BACKUP_DIR/$_bf")"
        fi
    done
}

upd_pair() {   # Nummer -> _src (vorbereitete Datei), _dst (Datei auf dem Radio), _m (Rechte) / number -> prepared file, file on the radio, mode
    case $1 in
        1) _src=$PREP.iap2; _dst=$APP_ROOT/cfg/iap2.cfg; _m=644 ;;
        2) _src=$HMI_PREPARED; _dst=$HMI_LIVE; _m=755 ;;
        3) _src=$PREP.bundles; _dst=$APP_ROOT/hmi/HMI/config/bundles.properties; _m=644 ;;
        4) _src=$PREP.procman; _dst=$ETC_DIR/procman_core.cfg; _m=644 ;;
    esac
}

do_update() {
    INST_TRAIN=""; INST_VERSION=""
    read -r INST_TRAIN INST_VERSION _rest < "$MARKER" 2>/dev/null
    echo "Installiert / installed: ${INST_TRAIN:-?} ${INST_VERSION:-?}   Paket / package: $TARGET_TRAIN ${STAGE_VERSION:-?}"
    [ -n "${STAGE_VERSION:-}" ] || fail "dieses Paket nennt keine Version: kein Update moeglich; zuerst deinstallieren" "this package names no version: no update possible; uninstall first"
    [ "$INST_TRAIN" = "$TARGET_TRAIN" ] || fail "installiert ist ein Paket fuer einen anderen Softwarestand (${INST_TRAIN:-unbekannt}); zuerst deinstallieren - es wurde nichts geaendert" "the installed package is for another software train (${INST_TRAIN:-unknown}); uninstall first - nothing was changed"
    if [ "$INST_VERSION" = "$STAGE_VERSION" ] && [ ! -e "$UPDATING" ]; then
        # 0.5.0: dieselbe Version ist schon da. Uebersprungen wird nur, wenn es wirklich UNSER Paket ist und vollstaendig: jede Datei auf dem Radio
        # hat Groesse und SHA-256 dieses Pakets. Sonst: Abbruch ohne Aenderung, zuerst deinstallieren.
        # 0.5.0: the same version is already there. It is skipped only when it really is OUR package and complete: every file on the radio has the
        # size and SHA-256 of this package. Otherwise: stop without a change, uninstall first.
        _bad=""
        inst_is "$INSTALL_DIR/libmst2_eu_ipod.so" "${EXPECT_PAYLOAD_IPOD:-}" || _bad="$_bad libmst2_eu_ipod.so"
        inst_is "$INSTALL_DIR/libmst2_eu_launch.so" "${EXPECT_PAYLOAD_LAUNCH:-}" || _bad="$_bad libmst2_eu_launch.so"
        inst_is "$INSTALL_DIR/libmst2_eu_video_gate.so" "${EXPECT_PAYLOAD_GATE:-}" || _bad="$_bad libmst2_eu_video_gate.so"
        inst_is "$INSTALL_DIR/libmst2_eu_airplay.so" "${EXPECT_PAYLOAD_AIRPLAY:-}" || _bad="$_bad libmst2_eu_airplay.so"
        inst_is "$INSTALL_DIR/mst2-eu-rgi-hmi.jar" "${EXPECT_PAYLOAD_JAR:-}" || _bad="$_bad mst2-eu-rgi-hmi.jar"
        if [ -n "${EXPECT_PAYLOAD_DECODER:-}" ]; then inst_is "$INSTALL_DIR/mst2-eu-decoder" "$EXPECT_PAYLOAD_DECODER" || _bad="$_bad mst2-eu-decoder"; fi
        inst_is "$APP_ROOT/cfg/iap2.cfg" "${EXPECT_PATCHED_IAP2:-}" || _bad="$_bad iap2.cfg"
        inst_is "$APP_ROOT/hmi/HMI/config/bundles.properties" "${EXPECT_PATCHED_BUNDLES:-}" || _bad="$_bad bundles.properties"
        inst_is "$ETC_DIR/procman_core.cfg" "${EXPECT_PATCHED_PROCMAN:-}" || _bad="$_bad procman_core.cfg"
        inst_is "$APP_ROOT/hmi/HMI/runHMI.sh" "${EXPECT_PATCHED_HMI_STOCK:-}" || inst_is "$APP_ROOT/hmi/HMI/runHMI.sh" "${EXPECT_PATCHED_HMI_NAVIGNORE:-}" || _bad="$_bad runHMI.sh"
        [ -z "$_bad" ] || fail "das Radio nennt Version $INST_VERSION als installiert, aber diese Dateien sind nicht die dieses Pakets:$_bad - zuerst deinstallieren; es wurde nichts geaendert" "the radio names version $INST_VERSION as installed, but these files are not the ones of this package:$_bad - uninstall first; nothing was changed"
        prep_clean
        echo "Version $INST_VERSION ist bereits installiert und vollstaendig (jede Datei geprueft). Nichts zu tun, nichts wurde geaendert."
        echo "  Version $INST_VERSION is already installed and complete (every file checked). Nothing to do, nothing was changed."
        exit 0
    fi
    if [ "$INST_VERSION" != "$STAGE_VERSION" ]; then
        case " ${UPDATE_FROM:-} " in
            *" $INST_VERSION "*) ;;
            *) fail "von Version ${INST_VERSION:-unbekannt} gibt es kein Update auf $STAGE_VERSION (moeglich von: ${UPDATE_FROM:-keiner}); zuerst mit der Deinstallationskarte deinstallieren - es wurde nichts geaendert" "there is no update from version ${INST_VERSION:-unknown} to $STAGE_VERSION (possible from: ${UPDATE_FROM:-none}); uninstall with the uninstall card first - nothing was changed" ;;
        esac
    fi
    [ -e "$UPDATING" ] && echo "Ein frueheres Update wurde unterbrochen; es wird jetzt zu Ende gefuehrt. / An earlier update was interrupted; it is completed now."

    # Sicherung der Originale auf dem Radio: vollstaendig und vom richtigen Softwarestand / backup of the stock files on the radio: complete and of the right train
    [ -d "$BACKUP_DIR" ] || fail "die Sicherung der Originale fehlt auf dem Radio ($BACKUP_DIR); zuerst deinstallieren - es wurde nichts geaendert" "the backup of the stock files is missing on the radio ($BACKUP_DIR); uninstall first - nothing was changed"
    HMI_LIVE=$APP_ROOT/hmi/HMI/runHMI.sh
    HMI_VARIANT=STOCK
    [ -f "$BACKUP_DIR/runHMI.variant" ] && read -r HMI_VARIANT < "$BACKUP_DIR/runHMI.variant"
    case " $HMI_VARIANTS " in
        *" $HMI_VARIANT "*) ;;
        *) fail "die Sicherung nennt eine unbekannte Variante von runHMI.sh ($HMI_VARIANT)" "the backup names an unknown variant of runHMI.sh ($HMI_VARIANT)" ;;
    esac
    expect_pair "$BACKUP_DIR/iap2.cfg" "$EXPECT_IAP2" "Sicherung / backup iap2.cfg"
    expect_pair "$BACKUP_DIR/bundles.properties" "$EXPECT_BUNDLES" "Sicherung / backup bundles.properties"
    expect_pair "$BACKUP_DIR/procman_core.cfg" "$EXPECT_PROCMAN" "Sicherung / backup procman_core.cfg"
    eval "HMI_EXPECT=\$EXPECT_HMI_$HMI_VARIANT"
    expect_pair "$BACKUP_DIR/runHMI.sh" "$HMI_EXPECT" "Sicherung / backup runHMI.sh ($HMI_VARIANT)"
    if [ -n "${EXPECT_HMI_VERSION:-}" ]; then      # wie bei der Installation, hier an der gesicherten Datei / as at install time, here on the saved file
        HMI_VERSION_OK=0
        _n=0
        while IFS= read -r _l && [ "$_n" -lt 40 ]; do
            _n=$((_n + 1))
            case "$_l" in "VERSION=$EXPECT_HMI_VERSION") HMI_VERSION_OK=1; break ;; esac
        done < "$BACKUP_DIR/runHMI.sh"
        [ "$HMI_VERSION_OK" = "1" ] || fail "das Radio hat einen anderen Softwarestand als dieses Paket (erwartet: Oberflaeche $EXPECT_HMI_VERSION, $TARGET_TRAIN) - es wurde nichts geaendert" "the radio has another software version than this package (expected: interface $EXPECT_HMI_VERSION, $TARGET_TRAIN) - nothing was changed"
    fi

    # Paket pruefen wie bei der Installation / check the package as at install time
    prepare_files "$BACKUP_DIR"
    [ -n "$HMI_PREPARED" ] && [ -f "$HMI_PREPARED" ] || fail "das Paket enthaelt keine vorbereitete runHMI.sh fuer die Variante $HMI_VARIANT - es wurde nichts geaendert" "the package has no prepared runHMI.sh for variant $HMI_VARIANT - nothing was changed"
    eval "HMI_PREPARED_EXPECT=\$EXPECT_PATCHED_HMI_$HMI_VARIANT"
    expect_pair "$HMI_PREPARED" "$HMI_PREPARED_EXPECT" "vorbereitete runHMI.sh / prepared runHMI.sh ($HMI_VARIANT)"
    expect_pair "$PREP.procman" "$EXPECT_PATCHED_PROCMAN" "vorbereitete procman_core.cfg / prepared procman_core.cfg"
    package_pair "$SELF_DIR/payload/libmst2_eu_ipod.so" EXPECT_PAYLOAD_IPOD "libmst2_eu_ipod.so"
    package_pair "$SELF_DIR/payload/libmst2_eu_launch.so" EXPECT_PAYLOAD_LAUNCH "libmst2_eu_launch.so"
    package_pair "$SELF_DIR/payload/libmst2_eu_video_gate.so" EXPECT_PAYLOAD_GATE "libmst2_eu_video_gate.so"
    package_pair "$SELF_DIR/payload/libmst2_eu_airplay.so" EXPECT_PAYLOAD_AIRPLAY "libmst2_eu_airplay.so"
    package_pair "$SELF_DIR/payload/mst2-eu-rgi-hmi.jar" EXPECT_PAYLOAD_JAR "mst2-eu-rgi-hmi.jar"
    if [ -n "${EXPECT_PAYLOAD_DECODER:-}" ] || [ -f "$SELF_DIR/payload/mst2-eu-decoder" ]; then
        package_pair "$SELF_DIR/payload/mst2-eu-decoder" EXPECT_PAYLOAD_DECODER "mst2-eu-decoder"
    fi
    package_pair "$PREP.iap2" EXPECT_PATCHED_IAP2 "patched/cfg/iap2.cfg"
    package_pair "$PREP.bundles" EXPECT_PATCHED_BUNDLES "patched/hmi/HMI/config/bundles.properties"
    [ "$(g -c "$JAR_REF" "$HMI_PREPARED")" = "1" ] || fail "Pruefung der vorbereiteten runHMI.sh fehlgeschlagen (Jar-Zahl)" "prepared runHMI.sh check failed (jar count)"

    # Zustand der vier Systemdateien: die vorbereitete Datei dieses Pakets (bleibt) oder gleiche Laenge (wird ersetzt); alles andere ist unklar
    # state of the four system files: the prepared file of this package (stays) or the same length (is replaced); anything else is unclear
    [ -f "$HMI_LIVE" ] || fail "Datei fehlt: $HMI_LIVE" "missing file: $HMI_LIVE"
    g -q "$JAR_REF" "$HMI_LIVE" || fail "runHMI.sh auf dem Radio traegt unser Jar nicht: der Zustand ist unklar; zuerst deinstallieren - es wurde nichts geaendert" "runHMI.sh on the radio does not carry our jar: the state is unclear; uninstall first - nothing was changed"
    UPD_SYS=""
    for _p in 1 2 3 4; do
        upd_pair "$_p"
        [ -f "$_dst" ] || fail "Datei fehlt: $_dst" "missing file: $_dst"
        if t_same "$_src" "$_dst"; then
            continue
        fi
        [ "$(t_size "$_src")" = "$(t_size "$_dst")" ] || fail "$_dst ist weder die Datei dieses Pakets noch hat sie deren Laenge: der Zustand ist unklar; zuerst deinstallieren - es wurde nichts geaendert" "$_dst is neither the file of this package nor has it its length: the state is unclear; uninstall first - nothing was changed"
        UPD_SYS="$UPD_SYS $_p"
    done

    # Die Sicherung der Originale wird beim Update NIE geschrieben. Zur Kontrolle wird ihr Zustand jetzt festgehalten und am Ende verglichen.
    # The backup of the stock files is NEVER written during an update. As a check its state is recorded now and compared at the end.
    BK_BEFORE=$(upd_backup_state)

    if [ "$CHECK_ONLY" = "1" ]; then
        echo
        echo "Pruefung bestanden: Update von $INST_VERSION auf $STAGE_VERSION ist moeglich. Am Geraet wurde NICHTS geaendert."
        echo "  Check passed: the update from $INST_VERSION to $STAGE_VERSION is possible. NOTHING was changed on the unit."
        exit 0
    fi

    # Zweite Kopie der Originale auf DIESE Karte (sie kann eine andere sein als die der ersten Installation). Es wird nur gelesen, was auf dem
    # Radio liegt; klappt die Kopie nicht, geht das Update trotzdem weiter (die Sicherung auf dem Radio ist geprueft und bleibt).
    # A second copy of the stock files onto THIS card (it may be another one than the card of the first installation). The backup on the radio
    # is only read; if the copy fails, the update goes on anyway (the backup on the radio is verified and stays).
    SD_COPY=0
    if [ ! -e "$SD_BACKUP_DIR" ] && sd_writable "$SD_BACKUP_DIR" && mkdir -p "$SD_BACKUP_DIR" 2>/dev/null; then
        SD_COPY=1
        for _f in $BACKUP_FILES; do
            cp "$BACKUP_DIR/$_f" "$SD_BACKUP_DIR/$_f" 2>/dev/null && t_same "$BACKUP_DIR/$_f" "$SD_BACKUP_DIR/$_f" || SD_COPY=0
        done
        echo "$HMI_VARIANT" > "$SD_BACKUP_DIR/runHMI.variant" 2>/dev/null || SD_COPY=0
        echo "Kopie der Originaldateien vom Radio, angelegt vor dem Update $INST_VERSION -> $STAGE_VERSION ($TARGET_TRAIN). Aufheben. / Copy of the stock files from the radio, made before the update. Keep it." > "$SD_BACKUP_DIR/LIESMICH.txt" 2>/dev/null || SD_COPY=0
    fi
    if [ "$SD_COPY" = "1" ]; then
        echo "Kopie der Originale auf der Karte / copy of the stock files on the card: $SD_BACKUP_DIR"
    else
        echo "Hinweis: Die Originale konnten nicht zusaetzlich auf die Karte kopiert werden; die Sicherung auf dem Radio ist geprueft und bleibt."
        echo "  Note: the stock files could not be copied to the card as well; the backup on the radio is verified and stays."
    fi

    mount -uw / >/dev/null 2>&1
    mount -uw "$APP_ROOT" >/dev/null 2>&1
    t_writetest "$APP_ROOT" || fail "$APP_ROOT ist nicht beschreibbar; nichts wurde geaendert" "$APP_ROOT is not writable; nothing was changed"
    [ -z "$UPD_SYS" ] || t_writetest "$ETC_DIR" || fail "$ETC_DIR ist nicht beschreibbar; nichts wurde geaendert" "$ETC_DIR is not writable; nothing was changed"
    t_writetest "$PERSIST_DIR" || fail "$PERSIST_DIR ist nicht beschreibbar: ohne Aus-Schalter und Boot-Schutz wird nicht aktualisiert; nichts wurde geaendert" "$PERSIST_DIR is not writable: no update without the off switch and the boot protection; nothing was changed"

    # 1. neue Nutzlast daneben legen und pruefen (aendert noch nichts, was laeuft) / put the new payload next to the old one and verify (changes nothing that runs)
    remove_new_leftovers
    for _f in $PAYLOAD_FILES; do
        [ -f "$SELF_DIR/payload/$_f" ] || continue
        _m=755; [ "$_f" = "mst2-eu-rgi-hmi.jar" ] && _m=644
        if cp "$SELF_DIR/payload/$_f" "$INSTALL_DIR/$_f.new" && chmod "$_m" "$INSTALL_DIR/$_f.new" && t_same "$SELF_DIR/payload/$_f" "$INSTALL_DIR/$_f.new"; then
            :
        else
            remove_new_leftovers
            t_sync
            fail "$_f liess sich nicht neben die alte Datei legen (Platz? Karte?); die installierte Version ist unveraendert" "$_f could not be put next to the old file (space? card?); the installed version is unchanged"
        fi
    done

    # 2. Markierung und Aus-Schalter, dann erst tauschen / mark and off switch first, then swap
    OFF_OURS=1
    if [ -e "$UPDATING" ]; then
        g -q 'off=owner' "$UPDATING" && OFF_OURS=0
    else
        [ -e "$OFF_SWITCH" ] && OFF_OURS=0
        if [ "$OFF_OURS" = "1" ]; then _o=ours; else _o=owner; fi
        echo "$INST_VERSION -> $STAGE_VERSION off=$_o" > "$UPDATING" || { remove_new_leftovers; fail "Markierung .updating nicht schreibbar; die installierte Version ist unveraendert" "the mark .updating cannot be written; the installed version is unchanged"; }
    fi
    if [ "$OFF_OURS" = "1" ] && [ ! -e "$OFF_SWITCH" ]; then
        echo update > "$OFF_SWITCH" || { rm -f "${UPDATING:?}"; remove_new_leftovers; fail "Aus-Schalter nicht schreibbar; die installierte Version ist unveraendert" "the off switch cannot be written; the installed version is unchanged"; }
    fi
    t_sync
    t_have MountPathSync && MountPathSync "$PERSIST_DIR" >/dev/null 2>&1

    # 3. tauschen / swap
    for _f in $PAYLOAD_FILES; do
        _m=755; [ "$_f" = "mst2-eu-rgi-hmi.jar" ] && _m=644
        if [ ! -f "$SELF_DIR/payload/$_f" ]; then
            rm -f "${INSTALL_DIR:?}/${_f:?}"      # ein Paket ohne diese Datei laesst keine alte stehen / a package without this file leaves no old one behind
            continue
        fi
        if [ "$H_mv" = "1" ] && t_mv "$INSTALL_DIR/$_f.new" "$INSTALL_DIR/$_f" && t_same "$SELF_DIR/payload/$_f" "$INSTALL_DIR/$_f"; then
            COPY_ATOMIC=$((COPY_ATOMIC + 1))
        else
            rm -f "${INSTALL_DIR:?}/${_f:?}.new"
            copy_checked "$SELF_DIR/payload/$_f" "$INSTALL_DIR/$_f" "$_m" || update_stop "$_f liess sich nicht ersetzen" "$_f could not be replaced"
        fi
    done
    for _p in $UPD_SYS; do
        upd_pair "$_p"
        copy_checked "$_src" "$_dst" "$_m" || update_stop "$_dst liess sich nicht ersetzen" "$_dst could not be replaced"
    done

    # 4. frische Journale (Probelauf), neue Markierung, Aus-Schalter weg / fresh journals (trial run), new marker, off switch away
    rm -f "${JOURNAL:?}" "${AP_JOURNAL:?}"
    [ ! -e "$JOURNAL" ] && [ ! -e "$AP_JOURNAL" ] || update_stop "die Journale liessen sich nicht entfernen" "the journals could not be removed"
    echo "$TARGET_TRAIN $STAGE_VERSION" > "$MARKER" || update_stop "die Markierung liess sich nicht schreiben" "the marker could not be written"
    read -r _t _v _rest < "$MARKER" 2>/dev/null
    [ "$_v" = "$STAGE_VERSION" ] || update_stop "die Markierung traegt nicht die neue Version" "the marker does not carry the new version"
    # Kontrolle VOR dem Wiedereinschalten: die Sicherung der Originale ist noch genau die von vorhin / check BEFORE switching on again: the backup is still exactly the one from before
    [ "$(upd_backup_state)" = "$BK_BEFORE" ] || update_stop "die Sicherung der Originale auf dem Radio hat sich waehrend des Updates veraendert" "the backup of the stock files on the radio changed during the update"
    if [ "$OFF_OURS" = "1" ]; then
        rm -f "${OFF_SWITCH:?}"
        [ ! -e "$OFF_SWITCH" ] || update_stop "der Aus-Schalter liess sich nicht entfernen" "the off switch could not be removed"
    else
        echo "Hinweis: Der Aus-Schalter $OFF_SWITCH lag schon vor dem Update dort; er bleibt (die Teile bleiben aus, bis er entfernt wird)."
        echo "  Note: the off switch $OFF_SWITCH was there before the update; it stays (the parts stay off until it is removed)."
    fi
    rm -f "${UPDATING:?}"
    remove_new_leftovers
    t_sync
    t_have MountPathSync && MountPathSync "$APP_ROOT"
    t_have MountPathSync && MountPathSync "$PERSIST_DIR" >/dev/null 2>&1

    echo "Dateien: $COPY_ATOMIC ueber <Ziel>.new und mv ersetzt, $COPY_DIRECT direkt kopiert. / files: $COPY_ATOMIC replaced via <target>.new and mv, $COPY_DIRECT copied directly."
    echo
    echo "Update erfolgreich abgeschlossen: $INST_VERSION -> $STAGE_VERSION"
    echo "  Update completed successfully: $INST_VERSION -> $STAGE_VERSION"
    echo "Die Sicherung der Originale auf dem Radio ist unveraendert (vor und nach dem Update verglichen): $BACKUP_DIR"
    echo "  The backup of the stock files on the radio is unchanged (compared before and after the update): $BACKUP_DIR"
    echo "Die Einstellungen sind geblieben. Der naechste Start ist wieder ein Probelauf des Boot-Schutzes."
    echo "  The settings were kept. The next boot is a trial run of the boot protection again."
    echo "Das Geraet von Hand neu starten. / Reboot the unit manually."
    exit 0
}

# CRC-Vertrag / CRC contract: Die SystemManager des Radios prueft Laenge und CRC32 von /etc/procman_core.cfg und runHMI.sh. Die geaenderten Dateien
# haben darum dieselbe Laenge und dieselbe CRC32 wie das Original (beim Bau mit tools/crc-neutral.cjs hergestellt und geprueft). Bis beta.51 lagen sie
# fertig im Paket (patched/). Ab 0.5.0 liegt keine Datei des Radios mehr im Paket: das Paket bringt je Datei ein Rezept mit (delta/, nur unsere eigenen
# Bytes und die Stellen, an die sie gehoeren), und das Programm mst2-eu-pkgtool baut daraus auf dem Radio genau die Datei, die beim Bau herauskam
# (Original und Ergebnis per SHA-256 geprueft). Es wird also weiterhin nichts auf dem Radio "ausgerechnet", was nicht am Rechner geprueft wurde.
# The SystemManager of the radio checks length and CRC32 of /etc/procman_core.cfg and runHMI.sh. The changed files therefore have the same length and
# the same CRC32 as the original (produced and verified at build time). Up to beta.51 they were shipped ready-made (patched/). From 0.5.0 the package
# holds no file of the radio: it carries one recipe per file (delta/, only our own bytes and the places where they go), and the program
# mst2-eu-pkgtool makes from it, on the radio, exactly the file that came out at build time (stock file and result checked by SHA-256).

[ -f "$SELF_DIR/tools.sh" ] || fail "tools.sh fehlt in $SELF_DIR" "tools.sh is missing in $SELF_DIR"
. "$SELF_DIR/tools.sh" || fail "tools.sh nicht lesbar" "tools.sh is unreadable"
[ -f "$SELF_DIR/stage.conf" ] || fail "stage.conf fehlt in $SELF_DIR" "stage.conf is missing in $SELF_DIR"
. "$SELF_DIR/stage.conf" || fail "stage.conf nicht lesbar" "stage.conf is unreadable"

if [ -z "$SD_BACKUP_DIR" ]; then
    SDN=1
    while [ -e "$SELF_DIR/sd-backup/backup-$SDN" ]; do SDN=$((SDN + 1)); done
    SD_BACKUP_DIR=$SELF_DIR/sd-backup/backup-$SDN
fi

echo "MST2 CarPlay AID - Installer (Beta)"
echo "Ziel / Target: $TARGET_TRAIN (MU $TARGET_MU), Kennung / id: $TARGET_ID"
echo "${STAGE_NAME:-MST2 CarPlay AID}"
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
[ -d "$SELF_DIR/delta" ] || fail "Ordner delta (Rezepte) fehlt" "delta directory (recipes) is missing"
# 0.5.0: ohne das eigene Programm geht nichts: es baut und prueft die geaenderten Dateien / nothing works without the own program: it makes and checks the changed files
t_use_pkgtool "$SELF_DIR/mst2-eu-pkgtool" "${EXPECT_TOOL:-}" || fail "das Programm des Pakets (mst2-eu-pkgtool) laeuft auf diesem Radio nicht oder ist beschaedigt - es wurde nichts geaendert" "the program of the package (mst2-eu-pkgtool) does not run on this radio or is damaged - nothing was changed"
echo "Programm des Pakets laeuft; alle Pruefungen mit SHA-256. / The program of the package runs; all checks use SHA-256."
# beta.42: eine vorhandene Installation wird aktualisiert, wenn stage.conf ihren Stand in UPDATE_FROM nennt (do_update endet immer selbst)
# beta.42: an existing installation is updated when stage.conf names its version in UPDATE_FROM (do_update always ends by itself)
[ ! -e "$MARKER" ] || do_update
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
prepare_files ""
[ -n "$HMI_PREPARED" ] && [ -f "$HMI_PREPARED" ] || fail "das Paket enthaelt keine vorbereitete runHMI.sh fuer die Variante $HMI_VARIANT - es wurde nichts geaendert" "the package has no prepared runHMI.sh for variant $HMI_VARIANT - nothing was changed"
eval "HMI_PREPARED_EXPECT=\$EXPECT_PATCHED_HMI_$HMI_VARIANT"
expect_pair "$HMI_PREPARED" "$HMI_PREPARED_EXPECT" "vorbereitete runHMI.sh / prepared runHMI.sh ($HMI_VARIANT)"
expect_pair "$PREP.procman" "$EXPECT_PATCHED_PROCMAN" "vorbereitete procman_core.cfg / prepared procman_core.cfg"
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
package_pair "$PREP.iap2" EXPECT_PATCHED_IAP2 "patched/cfg/iap2.cfg"
package_pair "$PREP.bundles" EXPECT_PATCHED_BUNDLES "patched/hmi/HMI/config/bundles.properties"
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
[ "$(t_size "$PREP.procman")" = "$(t_size "$ETC_DIR/procman_core.cfg")" ] || fail "vorbereitete procman_core.cfg hat nicht die Laenge der Datei auf dem Radio (CRC-Vertrag)" "prepared procman_core.cfg does not have the length of the file on the radio (CRC contract)"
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
    echo "Sicherung der Originaldateien vor der Installation von MST2 CarPlay AID. Zur Analyse aufbewahren."
    echo "  Backup of the original files before installing MST2 CarPlay AID. Keep for analysis."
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
copy_checked "$PREP.iap2" "$APP_ROOT/cfg/iap2.cfg" 644 || rollback
copy_checked "$HMI_PREPARED" "$HMI_LIVE" 755 || rollback
copy_checked "$PREP.bundles" "$APP_ROOT/hmi/HMI/config/bundles.properties" 644 || rollback
copy_checked "$PREP.procman" "$ETC_DIR/procman_core.cfg" 644 || rollback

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
