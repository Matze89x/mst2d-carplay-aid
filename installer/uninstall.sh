#!/bin/ksh

# Stellt die Originaldateien wieder her und entfernt danach ALLES von diesem Projekt vom Geraet (Nutzlast UND die Sicherung auf
# dem Geraet) - oder benennt es nur um (UNINSTALL_MODE=rename, nichts geht verloren). Die Sicherung auf der SD-Karte bleibt erhalten.
# Quelle fuer jede Originaldatei, in dieser Reihenfolge: 1. die Sicherung von install.sh (auf dem Geraet oder BACKUP_DIR_OVERRIDE),
# 2. eine eigene Kopie der Originale im Ordner stock/ neben diesem Skript (nur im SD-Paket, nie im oeffentlichen Repo; fuer runHMI.sh
# runHMI.sh bzw. runHMI.navignore.sh, je nach Variante). Ein Rueckbau des Jars ist nicht mehr moeglich: die geaenderte Datei hat dieselbe
# Laenge und CRC32 wie das Original (CRC-Vertrag), sie ist nicht mehr durch Streichen einer Zeile umkehrbar. Jede Quelle wird vorher geprueft
# (Groesse laut stage.conf); fehlt fuer eine Datei eine gueltige Quelle, wird VOR jeder Aenderung abgebrochen.
# Restores the stock files and then removes EVERYTHING of this project from the unit (payload AND the backup on the unit) - or only
# renames it (UNINSTALL_MODE=rename, nothing is lost). The backup on the SD card is kept.
# Source of every stock file, in this order: 1. the backup made by install.sh (on the unit or BACKUP_DIR_OVERRIDE), 2. an own copy of the
# stock files in stock/ next to this script (SD package only, never in the public repository; for runHMI.sh runHMI.sh or
# runHMI.navignore.sh, by variant). Removing the jar is no longer possible: the changed file has the same length and CRC32 as the original
# (CRC contract) and cannot be reversed by deleting a line. Every source is checked first (size from stage.conf); if a file has no
# valid source the script aborts BEFORE any change.
# Seit beta.25 / since beta.25: Die Originale werden erst als <Ziel>.new im selben Ordner geschrieben, geprueft und dann mit mv an die Stelle gesetzt (ohne mv oder
# bei einem Fehler: direkt kopiert); Optionsdateien des Besitzers im eigenen Ordner (cards.mode, eta.mode, speedlimit.mode, layout.mode, carplay.cluster) und alles
# andere, was dort liegt, werden mit entfernt (vorher best effort auf die Karte kopiert), damit "nichts bleibt zurueck" stimmt. / The stock files are first written as
# <target>.new in the same folder, verified and then moved into place with mv (without mv or on an error: copied directly); the owner's option files in the own folder
# (cards.mode, eta.mode, speedlimit.mode, layout.mode, carplay.cluster) and anything else lying there are removed too (copied to the card first, best effort), so that
# "nothing is left behind" is true.
# Jede Meldung steht zuerst auf Deutsch, darunter auf Englisch. / Every message is German first, English below.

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
# APP_ROOT, ETC_DIR, SD_BACKUP_DIR und BACKUP_DIR_OVERRIDE lassen sich fuer Tests/Notfaelle umbiegen
# can be redirected for tests/emergencies. BACKUP_DIR_OVERRIDE: Kopie der Sicherung, z. B. von der SD-Karte / copy of the backup, e.g. from the SD card
APP_ROOT=${APP_ROOT:-/extbin/apps}
ETC_DIR=${ETC_DIR:-/etc}
PERSIST_DIR=${PERSIST_DIR:-/persistence}
JOURNAL=$PERSIST_DIR/mst2-eu-boot.dat   # Journal des Boot-Schleifen-Schutzes (beta.14) / journal of the boot-loop breaker (beta.14)
# Stufen-Journal und Protokoll der CarPlay-Haken (beta.18): nur diese drei eigenen Dateien / level journal and log of the CarPlay hooks (beta.18): only these three own files
AP_JOURNAL=$PERSIST_DIR/mst2-eu-ap.dat
AP_LOG=$PERSIST_DIR/mst2-eu-ap.log
AP_LOG_OLD=$PERSIST_DIR/mst2-eu-ap.log.1
INSTALL_DIR=$APP_ROOT/mst2-eu-carplay-maps
MMI_BACKUP_DIR=$APP_ROOT/mst2-eu-carplay-maps-backup
BACKUP_DIR=${BACKUP_DIR_OVERRIDE:-$MMI_BACKUP_DIR}
SD_BACKUP_DIR=${SD_BACKUP_DIR:-}
BACKUP_FILES="iap2.cfg runHMI.sh bundles.properties procman_core.cfg"
# Optionsdateien des Besitzers im eigenen Ordner (Namen wie in dcc_mapurl.h / airplay_hook.c) / the owner's option files in the own folder (names as in dcc_mapurl.h / airplay_hook.c)
OPTION_FILES="cards.mode eta.mode speedlimit.mode layout.mode carplay.cluster"
LIVE_FILES="$APP_ROOT/cfg/iap2.cfg $APP_ROOT/hmi/HMI/runHMI.sh $APP_ROOT/hmi/HMI/config/bundles.properties $ETC_DIR/procman_core.cfg"
PAYLOAD_FILES="libmst2_eu_ipod.so libmst2_eu_launch.so libmst2_eu_video_gate.so libmst2_eu_airplay.so mst2-eu-rgi-hmi.jar mst2-eu-decoder"
STOCK_DIR=${STOCK_DIR:-$SELF_DIR/stock}
UNINSTALL_MODE=${UNINSTALL_MODE:-delete}        # delete | rename
UNINSTALL_SUFFIX=${UNINSTALL_SUFFIX:-$$}
JAR_REF=/extbin/apps/mst2-eu-carplay-maps/mst2-eu-rgi-hmi.jar
HMI_LIVE=$APP_ROOT/hmi/HMI/runHMI.sh

fail() {
    [ "${T_LOADED:-0}" = "1" ] && rebuild_clean 2>/dev/null
    echo "FEHLER: $1"
    echo "  ERROR: $2"
    exit 1
}

restore() {  # restore QUELLE ZIEL RECHTE
    # beta.25: erst als <Ziel>.new schreiben, pruefen, mit mv an die Stelle setzen; klappt das nicht (oder fehlt mv), direkt kopieren wie bisher
    # beta.25: write <target>.new first, verify, move it into place with mv; if that fails (or mv is missing), copy directly as before
    if [ "$H_mv" = "1" ]; then
        rm -f "${2:?}.new"
        if cp "$1" "$2.new" && chmod "$3" "$2.new" && t_same "$1" "$2.new" && t_mv "$2.new" "$2" && t_same "$1" "$2"; then
            return 0
        fi
        rm -f "${2:?}.new"
        echo "Hinweis: $2 ging nicht ueber <Ziel>.new und mv; es wird direkt kopiert."
        echo "  Note: $2 did not go via <target>.new and mv; copying it directly."
    fi
    cp "$1" "$2" || fail "$2 nicht wiederherstellbar" "could not restore $2"
    chmod "$3" "$2" || fail "Rechte von $2 nicht setzbar" "could not restore permissions for $2"
    t_same "$1" "$2" || fail "Pruefung von $2 fehlgeschlagen" "verification failed for $2"
}

# Reste von <Ziel>.new entfernen / remove leftovers of <target>.new
remove_new_leftovers() {
    for _lf in $LIVE_FILES; do
        rm -f "${_lf:?}.new"
    done
    for _lf in $PAYLOAD_FILES; do
        rm -f "${INSTALL_DIR:?}/${_lf:?}.new"
    done
}

[ -f "$SELF_DIR/tools.sh" ] || fail "tools.sh fehlt in $SELF_DIR" "tools.sh is missing in $SELF_DIR"
. "$SELF_DIR/tools.sh" || fail "tools.sh nicht lesbar" "tools.sh is unreadable"

echo "MST2 CarPlay AID - Deinstallation (Beta)"
echo "  uninstaller"
t_report
t_isroot || fail "als root starten (Root-Shell)" "run this script from a root shell"
MISSING=$(t_missing_essential)
[ -z "$MISSING" ] || fail "auf diesem Radio fehlen zwingend benoetigte Programme:$MISSING - es wurde nichts geaendert" "essential programs are missing on this radio:$MISSING - nothing was changed"
[ -f "$SELF_DIR/stage.conf" ] && . "$SELF_DIR/stage.conf"
# 0.5.0: das Programm des Pakets rechnet SHA-256 und kann ein Original aus der geaenderten Datei des Radios zurueckbauen (Rezept delta/*.rev).
# Laeuft es nicht, bleibt als Quelle die Sicherung auf dem Radio (nur ueber die Groesse geprueft, wie bis beta.51 ohne sha256sum).
# 0.5.0: the program of the package computes SHA-256 and can make a stock file back from the changed file of the radio (recipe delta/*.rev).
# If it does not run, the backup on the radio stays as the source (checked by size only, as up to beta.51 without sha256sum).
REBUILD=${MST2_WORK:-/dev/shmem}/mst2-eu-stock.$$
rebuild_clean() {
    rm -f "$REBUILD.iap2.cfg" "$REBUILD.bundles.properties" "$REBUILD.procman_core.cfg" "$REBUILD.runHMI.sh"
    t_pkgtool_done
    return 0
}
trap rebuild_clean 0
if t_use_pkgtool "$SELF_DIR/mst2-eu-pkgtool" "${EXPECT_TOOL:-}"; then
    echo "Programm des Pakets laeuft; alle Pruefungen mit SHA-256. / The program of the package runs; all checks use SHA-256."
else
    echo "Hinweis: Das Programm des Pakets (mst2-eu-pkgtool) laeuft hier nicht; Quelle der Originale ist nur die Sicherung auf dem Radio."
    echo "  Note: the program of the package (mst2-eu-pkgtool) does not run here; the only source of the stock files is the backup on the radio."
fi
# rebuild NAME: Original aus der geaenderten Datei des Radios zurueckbauen; 0 = $REBUILD.NAME ist das Original (vom Programm per SHA-256 geprueft)
# rebuild NAME: make the stock file back from the changed file of the radio; 0 = $REBUILD.NAME is the stock file (checked by the program, SHA-256)
rebuild() {
    [ -n "$T_PKGTOOL" ] || return 1
    case $1 in
        iap2.cfg) _rr=iap2.rev; _rl=$APP_ROOT/cfg/iap2.cfg ;;
        bundles.properties) _rr=bundles.rev; _rl=$APP_ROOT/hmi/HMI/config/bundles.properties ;;
        procman_core.cfg) _rr=procman.rev; _rl=$ETC_DIR/procman_core.cfg ;;
        runHMI.sh) _rr=hmi.stock.rev; LC_ALL=C grep -q 'NavActiveIgnore.jar' "$HMI_LIVE" && _rr=hmi.navignore.rev; _rl=$HMI_LIVE ;;
        *) return 1 ;;
    esac
    [ -f "$SELF_DIR/delta/$_rr" ] && [ -f "$_rl" ] || return 1
    rm -f "$REBUILD.$1"
    "$T_PKGTOOL" apply "$SELF_DIR/delta/$_rr" "$_rl" "$REBUILD.$1" > /dev/null 2>&1
}

# Erwartete Groesse bzw. SHA-256 einer Originaldatei laut stage.conf (leer = unbekannt) / expected size or SHA-256 per stage.conf
expect_of() {
    case $1 in
        iap2.cfg) echo "${EXPECT_IAP2:-}" ;;
        bundles.properties) echo "${EXPECT_BUNDLES:-}" ;;
        procman_core.cfg) echo "${EXPECT_PROCMAN:-}" ;;
        runHMI.sh) echo "${EXPECT_HMI_STOCK:-}" ;;
    esac
}
# Ist DATEI eine gueltige Kopie des Originals NAME? Groesse immer (wenn bekannt), SHA-256 wenn das Radio sha256sum hat
# Is FILE a valid copy of the original NAME? Size always (if known), SHA-256 when the radio has sha256sum
ok_copy() {
    [ -f "$1" ] || return 1
    _e=$(expect_of "$2")
    [ -n "$_e" ] || return 0
    [ "$(t_size "$1")" = "${_e%% *}" ] || return 1
    if [ "$H_sha256sum" = "1" ]; then
        _h=$(t_sha "$1")
        if [ "$2" = "runHMI.sh" ]; then
            [ "$_h" = "${_e##* }" ] || [ "$_h" = "${EXPECT_HMI_NAVIGNORE##* }" ] || return 1
        else
            [ "$_h" = "${_e##* }" ] || return 1
        fi
    fi
    return 0
}

# Quelle fuer NAME waehlen: setzt PICK (Pfad) und PICK_HOW / choose the source for NAME: sets PICK (path) and PICK_HOW
pick() {
    PICK=""
    PICK_HOW=""
    if ok_copy "$BACKUP_DIR/$1" "$1"; then
        PICK=$BACKUP_DIR/$1
        PICK_HOW="Sicherung von install.sh / backup from install.sh ($BACKUP_DIR)"
        return 0
    fi
    if rebuild "$1" && ok_copy "$REBUILD.$1" "$1"; then
        PICK=$REBUILD.$1
        PICK_HOW="aus der geaenderten Datei des Radios zurueckgebaut und geprueft / made back from the changed file of the radio and verified"
        return 0
    fi
    # 0.5.0: Die Datei des Radios IST schon das Original (halber Zustand: nur ein Teil der Dateien ist geaendert, oder es liegen nur noch Reste).
    # Dann ist sie ihre eigene Quelle. Nur mit dem Programm des Pakets (SHA-256): die Groesse allein beweist nichts, zwei der geaenderten Dateien
    # sind genauso lang wie ihr Original. / The file of the radio IS the stock file already (half state). Then it is its own source. Only with the
    # package's program (SHA-256): size alone proves nothing, two of the changed files are as long as their stock file.
    if [ -n "$T_PKGTOOL" ] && [ -n "$(expect_of "$1")" ]; then
        case $1 in
            iap2.cfg) _pl=$APP_ROOT/cfg/iap2.cfg ;;
            bundles.properties) _pl=$APP_ROOT/hmi/HMI/config/bundles.properties ;;
            procman_core.cfg) _pl=$ETC_DIR/procman_core.cfg ;;
            *) _pl=$HMI_LIVE ;;
        esac
        if ok_copy "$_pl" "$1"; then
            rm -f "$REBUILD.$1"
            if cp "$_pl" "$REBUILD.$1" 2>/dev/null && ok_copy "$REBUILD.$1" "$1"; then
                PICK=$REBUILD.$1
                PICK_HOW="die Datei des Radios ist schon das Original (geprueft) / the file of the radio is the stock file already (verified)"
                return 0
            fi
        fi
    fi
    # runHMI.sh: die Variante (Original oder NavIgnore) steht an der NavIgnore-Zeile der aktuellen, vorbereiteten Datei
    # runHMI.sh: the variant (stock or NavIgnore) is shown by the NavIgnore line of the current, prepared file
    if [ "$1" = "runHMI.sh" ]; then
        _hmi_src=$STOCK_DIR/runHMI.sh
        LC_ALL=C grep -q 'NavActiveIgnore.jar' "$HMI_LIVE" && _hmi_src=$STOCK_DIR/runHMI.navignore.sh
        if ok_copy "$_hmi_src" "$1"; then
            PICK=$_hmi_src
            PICK_HOW="eigene Kopie der Originale / built-in copy of the stock files ($_hmi_src)"
            return 0
        fi
        return 1
    fi
    if ok_copy "$STOCK_DIR/$1" "$1"; then
        PICK=$STOCK_DIR/$1
        PICK_HOW="eigene Kopie der Originale / built-in copy of the stock files ($STOCK_DIR)"
        return 0
    fi
    return 1
}

if [ "$UNINSTALL_MODE" = "rename" ] && [ "$H_mv" != "1" ]; then
    echo "Hinweis: Dieses Radio hat kein mv; es kann nicht umbenannt werden, es wird stattdessen geloescht (Modus delete)."
    echo "  Note: this radio has no mv; renaming is not possible, deleting instead (mode delete)."
    UNINSTALL_MODE=delete
fi
echo "Modus / mode: $UNINSTALL_MODE (rename = umbenennen statt loeschen / rename instead of delete)"
# ALLE Quellen waehlen und pruefen, bevor irgendetwas geaendert wird / choose and check ALL sources before anything is changed
pick iap2.cfg || fail "keine gueltige Quelle fuer iap2.cfg (weder Sicherung noch eigene Kopie) - nichts wurde geaendert" "no valid source for iap2.cfg (neither backup nor own copy) - nothing was changed"
S_IAP2=$PICK; echo "iap2.cfg <- $PICK_HOW"
pick runHMI.sh || fail "keine gueltige Quelle fuer runHMI.sh (weder Sicherung noch eigene Kopie der passenden Variante) - nichts wurde geaendert" "no valid source for runHMI.sh (neither backup nor a built-in copy of the matching variant) - nothing was changed"
S_HMI=$PICK; echo "runHMI.sh <- $PICK_HOW"
pick bundles.properties || fail "keine gueltige Quelle fuer bundles.properties - nichts wurde geaendert" "no valid source for bundles.properties - nothing was changed"
S_BUNDLES=$PICK; echo "bundles.properties <- $PICK_HOW"
pick procman_core.cfg || fail "keine gueltige Quelle fuer procman_core.cfg - nichts wurde geaendert" "no valid source for procman_core.cfg - nothing was changed"
S_PROCMAN=$PICK; echo "procman_core.cfg <- $PICK_HOW"

mount -uw / >/dev/null 2>&1
mount -uw "$APP_ROOT" >/dev/null 2>&1
t_writetest "$APP_ROOT" || fail "$APP_ROOT ist nicht beschreibbar" "$APP_ROOT is not writable"
t_writetest "$ETC_DIR" || fail "$ETC_DIR ist nicht beschreibbar" "$ETC_DIR is not writable"

# 1. Originale zurueck und einzeln pruefen / put the originals back and verify each one
restore "$S_IAP2" "$APP_ROOT/cfg/iap2.cfg" 644
restore "$S_HMI" "$HMI_LIVE" 755
restore "$S_BUNDLES" "$APP_ROOT/hmi/HMI/config/bundles.properties" 644
restore "$S_PROCMAN" "$ETC_DIR/procman_core.cfg" 644
echo "Originaldateien wiederhergestellt und geprueft."
echo "  Stock files restored and verified."

# 2. Kopie der Geraete-Sicherung auf die SD-Karte (zur Analyse), nur wenn die Sicherung vom Geraet stammt
# 2. copy of the on-unit backup to the SD card (for analysis), only if the backup comes from the unit
if [ "$BACKUP_DIR" = "$MMI_BACKUP_DIR" ] && [ -d "$MMI_BACKUP_DIR" ]; then
    if [ -z "$SD_BACKUP_DIR" ]; then
        SDN=1
        while [ -e "$SELF_DIR/sd-backup/vor-deinstallation-$SDN" ]; do SDN=$((SDN + 1)); done
        SD_BACKUP_DIR=$SELF_DIR/sd-backup/vor-deinstallation-$SDN
    fi
    SD_OK=1
    mkdir -p "$SD_BACKUP_DIR" 2>/dev/null || SD_OK=0
    if [ "$SD_OK" = "1" ]; then
        for f in $BACKUP_FILES runHMI.variant; do
            [ -f "$BACKUP_DIR/$f" ] || continue
            cp "$BACKUP_DIR/$f" "$SD_BACKUP_DIR/$f" 2>/dev/null && t_same "$BACKUP_DIR/$f" "$SD_BACKUP_DIR/$f" || SD_OK=0
        done
    fi
    if [ "$SD_OK" = "1" ]; then
        echo "Kopie der Sicherung auf der SD-Karte: $SD_BACKUP_DIR"
        echo "  Copy of the backup on the SD card: $SD_BACKUP_DIR"
    else
        echo "WARNUNG: Die Sicherung konnte nicht auf die SD-Karte kopiert werden. Sie wird trotzdem vom Geraet entfernt, weil die Originale zurueck sind."
        echo "  WARNING: the backup could not be copied to the SD card. It is removed from the unit anyway because the originals are back."
    fi
elif [ "$BACKUP_DIR" != "$MMI_BACKUP_DIR" ]; then
    echo "Sicherung stammt aus einer Kopie (BACKUP_DIR_OVERRIDE); sie wird nicht veraendert."
    echo "  The backup comes from a copy (BACKUP_DIR_OVERRIDE); it is left untouched."
else
    echo "Auf dem Geraet gibt es keine Sicherung; die Originale kamen aus der eigenen Kopie."
    echo "  There is no backup on the unit; the originals came from the own copy."
fi

# 2b. Alles im eigenen Ordner, was nicht zur Nutzlast gehoert (Optionsdateien des Besitzers), vor dem Entfernen auf die Karte kopieren (best effort, kein Abbruch)
# 2b. copy everything in the own folder that is not payload (the owner's option files) to the card before removing it (best effort, never aborts)
if [ "$UNINSTALL_MODE" != "rename" ] && [ -n "$SD_BACKUP_DIR" ] && [ -d "$INSTALL_DIR" ]; then
    for f in "$INSTALL_DIR"/* "$INSTALL_DIR"/.[!.]*; do
        [ -f "$f" ] || continue
        case ${f##*/} in
            libmst2_eu_*.so|mst2-eu-rgi-hmi.jar|.installed|*.new) continue ;;
        esac
        mkdir -p "$SD_BACKUP_DIR/eigener-ordner" 2>/dev/null && cp "$f" "$SD_BACKUP_DIR/eigener-ordner/${f##*/}" 2>/dev/null && echo "Kopie auf der Karte: ${f##*/} -> $SD_BACKUP_DIR/eigener-ordner" || echo "Hinweis: ${f##*/} konnte nicht auf die Karte kopiert werden."
    done
fi

# 3. ALLES von diesem Projekt vom Geraet entfernen (delete) oder umbenennen (rename) / remove (delete) or rename (rename) EVERYTHING of this project
rename_away() {  # Ordner umbenennen, nichts loeschen / rename a folder, delete nothing
    [ -e "$1" ] || return 0
    _n=$1.entfernt-$UNINSTALL_SUFFIX
    _i=1
    while [ -e "$_n" ]; do _n=$1.entfernt-$UNINSTALL_SUFFIX-$_i; _i=$((_i + 1)); done
    t_mv "$1" "$_n" || fail "$1 nicht umbenennbar" "could not rename $1"
    echo "Umbenannt (nicht geloescht) / renamed (not deleted): $1 -> $_n"
}
if [ "$UNINSTALL_MODE" = "rename" ]; then
    rename_away "$INSTALL_DIR"
    rename_away "$MMI_BACKUP_DIR"
else
    rm -f "${INSTALL_DIR:?}/libmst2_eu_ipod.so" "${INSTALL_DIR:?}/libmst2_eu_launch.so"
    rm -f "${INSTALL_DIR:?}/libmst2_eu_video_gate.so" "${INSTALL_DIR:?}/libmst2_eu_airplay.so"
    rm -f "${INSTALL_DIR:?}/mst2-eu-rgi-hmi.jar" "${INSTALL_DIR:?}/.installed"
    rm -f "${INSTALL_DIR:?}/mst2-eu-decoder"
    for f in $OPTION_FILES; do
        rm -f "${INSTALL_DIR:?}/${f:?}"
    done
    # Der eigene Ordner gehoert nur diesem Projekt: Dateien, die dort sonst noch liegen, gehen mit (Ordner nicht) / the own folder belongs to this project only:
    # any other files lying there go too (folders do not)
    for f in "$INSTALL_DIR"/* "$INSTALL_DIR"/.[!.]*; do
        [ -f "$f" ] || continue
        rm -f "$f"
        echo "Weitere Datei im eigenen Ordner entfernt: ${f##*/}"
        echo "  Another file in the own folder removed: ${f##*/}"
    done
    t_rmdir "$INSTALL_DIR"
    for f in $BACKUP_FILES runHMI.variant; do
        rm -f "${MMI_BACKUP_DIR:?}/${f:?}"
    done
    t_rmdir "$MMI_BACKUP_DIR"
fi
rm -f "${JOURNAL:?}"
for f in "$PERSIST_DIR/mst2-eu-menu.conf" "$PERSIST_DIR/mst2-eu-aid" "$AP_JOURNAL" "$AP_LOG" "$AP_LOG_OLD" "$PERSIST_DIR/mst2-eu-off" "$PERSIST_DIR/mst2-eu-drive.log" "$PERSIST_DIR/mst2-eu-drive.log.1" "$PERSIST_DIR/mst2-eu-drive.log.tmp"; do   # mst2-eu-off: der persistente Aus-Schalter (beta.25) / the persistent kill file (beta.25)
    rm -f "${f:?}"
done
# beta.42, universell: alles in $PERSIST_DIR, dessen Name mit mst2-eu- beginnt, gehoert diesem Projekt und geht mit - auch Dateien, die erst ein
# spaeterer Stand anlegt und die diese Karte noch nicht beim Namen kennt (nur Dateien, keine Ordner)
# beta.42, universal: everything in $PERSIST_DIR whose name starts with mst2-eu- belongs to this project and goes too - also files that only a
# later version creates and that this card does not know by name yet (files only, no folders)
for f in "$PERSIST_DIR"/mst2-eu-*; do
    [ -f "$f" ] || continue
    rm -f "$f"
done
remove_new_leftovers
t_sync
t_have MountPathSync && MountPathSync "$APP_ROOT"
# Das Entfernen der Journale in /persistence soll auch ankommen (Fehler werden verschluckt) / the removal of the journals in /persistence should arrive too (errors are swallowed)
t_have MountPathSync && [ -d "$PERSIST_DIR" ] && MountPathSync "$PERSIST_DIR" >/dev/null 2>&1

# 4. Kontrolle: nichts darf zurueckbleiben / check: nothing may remain
LEFT=0
if [ -e "$INSTALL_DIR" ]; then
    LEFT=1
    echo "FEHLER: Es sind Reste auf dem Geraet geblieben: $INSTALL_DIR"
    echo "  ERROR: leftovers remain on the unit: $INSTALL_DIR"
    t_lsall "$INSTALL_DIR"
fi
if [ -e "$MMI_BACKUP_DIR" ]; then
    LEFT=1
    echo "FEHLER: Es sind Reste auf dem Geraet geblieben: $MMI_BACKUP_DIR"
    echo "  ERROR: leftovers remain on the unit: $MMI_BACKUP_DIR"
    t_lsall "$MMI_BACKUP_DIR"
fi
for f in "$PERSIST_DIR/mst2-eu-menu.conf" "$PERSIST_DIR/mst2-eu-aid" "$JOURNAL" "$AP_JOURNAL" "$AP_LOG" "$AP_LOG_OLD" "$PERSIST_DIR/mst2-eu-off" "$PERSIST_DIR/mst2-eu-drive.log" "$PERSIST_DIR/mst2-eu-drive.log.1" "$PERSIST_DIR/mst2-eu-drive.log.tmp"; do
    if [ -e "$f" ]; then
        LEFT=1
        echo "FEHLER: Es sind Reste auf dem Geraet geblieben: $f"
        echo "  ERROR: leftovers remain on the unit: $f"
    fi
done
for f in "$PERSIST_DIR"/mst2-eu-*; do
    [ -e "$f" ] || continue
    LEFT=1
    echo "FEHLER: Es sind Reste auf dem Geraet geblieben: $f"
    echo "  ERROR: leftovers remain on the unit: $f"
done
[ "$LEFT" = "0" ] || exit 1

# 5. Nachkontrolle: nichts darf von diesem Projekt vergessen worden sein / final check: nothing of this project may be forgotten
echo "Nachkontrolle / final check:"
BAD=0
for pair in "iap2.cfg:$APP_ROOT/cfg/iap2.cfg" "runHMI.sh:$HMI_LIVE" "bundles.properties:$APP_ROOT/hmi/HMI/config/bundles.properties" "procman_core.cfg:$ETC_DIR/procman_core.cfg"; do
    _n=${pair%%:*}
    _f=${pair#*:}
    if LC_ALL=C grep -q "mst2-eu" "$_f"; then
        BAD=1
        echo "  FEHLER: $_f enthaelt noch einen Verweis auf dieses Projekt (mst2-eu)"
        echo "  ERROR: $_f still refers to this project (mst2-eu)"
    elif ok_copy "$_f" "$_n"; then
        echo "  OK  $_n: Original (Groesse/Pruefsumme stimmt, kein Verweis auf dieses Projekt)"
    else
        BAD=1
        echo "  FEHLER: $_n hat nicht die Groesse bzw. Pruefsumme des Originals"
        echo "  ERROR: $_n does not have the size or checksum of the original"
    fi
done
if [ "$UNINSTALL_MODE" != "rename" ]; then
    LEFTOVER=$(ls "$APP_ROOT" 2>/dev/null | grep "^mst2-eu")
    if [ -n "$LEFTOVER" ]; then
        BAD=1
        echo "  FEHLER: in $APP_ROOT ist noch etwas von diesem Projekt: $LEFTOVER"
        echo "  ERROR: something of this project is still in $APP_ROOT: $LEFTOVER"
    else
        echo "  OK  in $APP_ROOT ist nichts von diesem Projekt (mst2-eu*) mehr"
    fi
fi
[ "$BAD" = "0" ] || exit 1

echo
if [ "$UNINSTALL_MODE" = "rename" ]; then
    echo "Deinstallation abgeschlossen: Unser Ordner und die Sicherung auf dem Geraet wurden UMBENANNT (Endung .entfernt-$UNINSTALL_SUFFIX), nicht geloescht."
    echo "  Uninstall complete: our folder and the backup on the unit were RENAMED (suffix .entfernt-$UNINSTALL_SUFFIX), not deleted."
else
    echo "Deinstallation abgeschlossen: Auf dem Geraet ist nichts von diesem Projekt zurueckgeblieben."
    echo "  Uninstall complete: nothing of this project remains on the unit."
fi
[ -n "$SD_BACKUP_DIR" ] && [ -d "$SD_BACKUP_DIR" ] && echo "Die Sicherung auf der SD-Karte bleibt erhalten: $SD_BACKUP_DIR" && echo "  The backup on the SD card is kept: $SD_BACKUP_DIR"
echo "SD-Karte entfernen, dann das Geraet von Hand neu starten. / Remove the SD card, then reboot the unit manually."
exit 0
