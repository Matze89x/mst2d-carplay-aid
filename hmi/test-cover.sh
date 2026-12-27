#!/bin/sh
# AID2 build: checks CoverBridge against the interfaces of the radio and the numbers in the radio's own start list.
# Usage:  sh hmi/test-cover.sh <MIBHMI.jar> <configurationmanager.res> <python> [<JDK 8 directory>]
set -eu
MIBHMI="${1:?MIBHMI.jar missing}"; RES="${2:?configurationmanager.res missing}"; PY="${3:?python missing}"; JDK="${4:-${JAVA_HOME:?}}"
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd); OUT="$HERE/build/test-cover"
ID=$("$PY" "$HERE/../tools/target-id.py" "$RES" PictureServerController)
rm -rf "$OUT"; mkdir -p "$OUT"
"$JDK/bin/javac" -source 1.3 -target 1.3 -nowarn -encoding UTF-8 -cp "$MIBHMI" -d "$OUT" $(find "$HERE/test-cover" -name '*.java') "$HERE/src/mst2/eu/cluster/CoverBridge.java"
CP="$OUT:$MIBHMI"
if command -v cygpath >/dev/null 2>&1; then CP="$(cygpath -m "$OUT");$(cygpath -m "$MIBHMI")"; fi      # Git Bash on Windows
"$JDK/bin/java" -noverify -cp "$CP" mst2.eu.cluster.CoverCheck "$ID"
"$JDK/bin/java" -noverify -cp "$CP" mst2.eu.cluster.CoverCheck "$ID" off
