#!/bin/sh
# AID2 build: checks MediaScreen against the classes of the radio.
# Usage:  sh hmi/test-media.sh <MIBHMI.jar> [<JDK 8 directory>]
set -eu
MIBHMI="${1:?MIBHMI.jar missing}"; JDK="${2:-${JAVA_HOME:?}}"
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd); OUT="$HERE/build/test-media"
rm -rf "$OUT"; mkdir -p "$OUT"
"$JDK/bin/javac" -source 1.3 -target 1.3 -nowarn -encoding UTF-8 -cp "$MIBHMI" -d "$OUT" $(find "$HERE/test-media" -name '*.java') "$HERE/src/mst2/eu/cluster/MediaScreen.java" "$HERE/src/mst2/eu/cluster/NowPlaying.java"
CP="$OUT:$MIBHMI"
if command -v cygpath >/dev/null 2>&1; then CP="$(cygpath -m "$OUT");$(cygpath -m "$MIBHMI")"; fi      # Git Bash on Windows
"$JDK/bin/java" -noverify -cp "$CP" mst2.eu.cluster.MediaCheck
