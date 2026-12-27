#!/bin/sh
# CarPlay map for the 10.25" cluster (AID 2), P0879D. Started by the radio from the SD card (delphi.sh activator).
#   first start with the card    installs; green screen = done, take the card out and restart the radio. Red screen = not done, see status/log.txt
#   folder "uninstall" on card   removes everything again and puts the original files back
#   card left in the radio       nothing happens
#   try again after a red screen delete the folder "status" on the card (never the folder "mod": mod/sd-backup is the backup of the radio)
#
# Pierwszy start z karta instaluje. Zielony ekran = gotowe, wyjmij karte i uruchom radio ponownie. Czerwony = nie wyszlo, powod w status/log.txt.
# Folder "uninstall" na karcie odinstalowuje. Nowa proba po czerwonym ekranie: usun folder "status" (nigdy "mod", w nim jest kopia plikow radia).
RELEASE=aid2-1

APP=${APP_ROOT:-/extbin/apps}
PER=${PERSIST_DIR:-/persistence}
MOD=$APP/mst2-eu-carplay-maps
SD=
for d in ${CARD_DIRS:-/sdc1 /sdc2}; do
    if [ -f $d/mod/install.sh ]; then SD=$d; break; fi
done
if [ -z "$SD" ]; then sleep ${WAIT_SECONDS:-40}; exit 1; fi

PK=$SD/mod
L=$SD/status
[ -d $L ] || mkdir $L
echo "ok" > $L/writable.txt
if [ ! -f $L/writable.txt ]; then
    mount -uw $SD/
    [ -d $L ] || mkdir $L
    echo "ok" > $L/writable.txt
fi
if [ ! -f $L/writable.txt ]; then sleep ${WAIT_SECONDS:-40}; exit 1; fi

LOG=$L/log.txt
MENU=$PER/mst2-eu-menu.conf
say() {
    echo "$(date) $1" >> $LOG
    sync
}
run_pk() {      # script of the package, its full output in a file of its own
    ( cd $PK && ksh $PK/$1 $2 ) > $L/$3 2>&1
    RC=$?
    say "$1 $2: exit code $RC"
    return $RC
}

# ----- uninstall -----
for f in $SD/uninstall*; do
    [ -e "$f" ] || continue
    say "===== uninstall"
    if [ -d $MOD ] || [ -d $MOD-backup ]; then
        if run_pk uninstall.sh "" uninstall.txt; then :; else
            say "FAILED: not removed, see uninstall.txt"
            exit 1
        fi
    else
        say "nothing of the mod in the radio"
    fi
    rm -f $L/installed.txt $L/failed.txt
    say "REMOVED: the original files are back. Take the card out and restart the radio"
    exit 0
done

# ----- already done by this card: stay quiet. The end of this script would bring up the green screen at every start -----
HAVE=
[ -f $L/installed.txt ] && read HAVE < $L/installed.txt
if [ "$HAVE" = "$RELEASE" ] && [ -f $MOD/.installed ]; then
    [ -n "${ONE_ROUND:-}" ] && exit 0
    while :; do sleep 3600; done
fi

# ----- install -----
if [ -f $L/failed.txt ]; then
    say "the last try failed, not trying again (delete the folder status for a new try)"
    exit 1
fi
say "===== install $RELEASE, card $SD"
echo "$RELEASE" > $L/failed.txt
sync
if [ -f $MOD/.installed ]; then
    say "an earlier version is installed, it is removed first"
    [ -f $MENU ] && cp $MENU $L/menu-kept.conf      # the settings of the menu stay
    if run_pk uninstall.sh "" uninstall-earlier.txt; then :; else
        say "FAILED: the earlier version was not removed, see uninstall-earlier.txt"
        exit 1
    fi
fi
if run_pk install.sh --check check.txt; then :; else
    say "FAILED: this radio did not pass the check, the mod is not installed, see check.txt"
    exit 1
fi
# is there room? A trial copy of the large files, removed again at once, before anything is changed
mount -uw $APP >/dev/null 2>&1
T=$APP/mst2-eu-trial
ROOM=1
cat $PK/payload/* > $T-1.tmp 2>> $LOG || ROOM=0
rm -f $T-1.tmp
sync
if [ $ROOM -ne 1 ]; then
    say "FAILED: not enough room in the radio (or not writable), the mod is not installed"
    exit 1
fi
if run_pk install.sh "" install.txt; then :; else
    say "FAILED: the installer stopped and put the original files back, see install.txt"
    exit 1
fi
if [ -f $L/menu-kept.conf ]; then
    cp $L/menu-kept.conf $MENU && rm -f $L/menu-kept.conf
fi
echo "$RELEASE" > $L/installed.txt
rm -f $L/failed.txt
say "INSTALLED. Take the card out and restart the radio"
exit 0
