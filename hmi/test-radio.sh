#!/bin/sh
# AID2 build: checks MediaKey, PlayKey, ScreenGate, ViewKey, ClusterView, ContentGate, ScreenDoor and Reconnect against the interfaces of the radio.
# Usage:  sh hmi/test-radio.sh <MIBHMI.jar> [<JDK 8 directory>]
set -eu
MIBHMI="${1:?MIBHMI.jar missing}"; JDK="${2:-${JAVA_HOME:?}}"
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd); OUT="$HERE/build/test-radio"; SRC="$HERE/src/mst2/eu/cluster"
rm -rf "$OUT"; mkdir -p "$OUT"
"$JDK/bin/javac" -source 1.3 -target 1.3 -nowarn -encoding UTF-8 -cp "$MIBHMI" -d "$OUT" $(find "$HERE/test-radio" -name '*.java') "$SRC/MediaKey.java" "$SRC/Reconnect.java" "$SRC/ViewLog.java" "$SRC/ServiceSwap.java" "$SRC/PlayKey.java" "$SRC/ScreenGate.java" "$SRC/ContentGate.java" "$SRC/ScreenDoor.java" "$SRC/ViewKey.java" "$SRC/ClusterView.java" "$SRC/Debug.java" "$SRC/KeyGesture.java"
CP="$OUT:$MIBHMI"
if command -v cygpath >/dev/null 2>&1; then CP="$(cygpath -m "$OUT");$(cygpath -m "$MIBHMI")"; fi      # Git Bash on Windows
"$JDK/bin/java" -noverify -cp "$CP" mst2.eu.cluster.RadioCheck
