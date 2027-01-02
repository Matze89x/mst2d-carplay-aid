#!/bin/sh
# Modellpruefung des HMI-Buendels unter Linux/macOS (Gegenstueck zu test.ps1).
# Model checks of the HMI bundle on Linux/macOS (counterpart of test.ps1).
# Aufruf / Usage:  sh hmi/test.sh [<JDK-8-Verzeichnis | JDK 8 directory>]
set -eu
JDK="${1:-${JAVA_HOME:-}}"
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if [ -n "$JDK" ]; then JAVAC="$JDK/bin/javac"; JAVA="$JDK/bin/java"; else JAVAC=javac; JAVA=java; fi
"$JAVAC" -version 2>&1 | grep -q '1\.8\.' || { echo "JDK 8 erforderlich / JDK 8 required"; exit 1; }
OUT="$HERE/build/test-classes"
rm -rf "$OUT"
mkdir -p "$OUT"
"$JAVAC" -source 1.3 -target 1.3 -nowarn -encoding UTF-8 -d "$OUT" \
  "$HERE/test/de/vw/mib/asl/api/navbap/INavLaneGuidanceDataNavBap.java" \
  "$HERE/src/mst2/eu/cluster/Snapshot.java" \
  "$HERE/src/mst2/eu/cluster/LaneData.java" \
  "$HERE/src/mst2/eu/cluster/Maneuver.java" \
  "$HERE/src/mst2/eu/cluster/Guard.java" \
  "$HERE/src/mst2/eu/cluster/Stage.java" \
  "$HERE/src/mst2/eu/cluster/ClusterRules.java" \
  "$HERE/src/mst2/eu/cluster/StreamRecoveryLogic.java" \
  "$HERE/src/mst2/eu/cluster/CarrierState.java" \
  "$HERE/src/mst2/eu/cluster/MapSwitchRules.java" \
  "$HERE/src/mst2/eu/cluster/VideoLease.java" \
  "$HERE/src/mst2/eu/cluster/InstructionsFile.java" \
  "$HERE/src/mst2/eu/cluster/HmiTrace.java" \
  "$HERE/src/mst2/eu/cluster/FlagTrace.java" \
  "$HERE/src/mst2/eu/cluster/WheelZoom.java" \
  "$HERE/src/mst2/eu/cluster/ArrowChain.java" \
  "$HERE/src/mst2/eu/cluster/NowPlaying.java" \
  "$HERE/src/mst2/eu/cluster/TrackClock.java" \
  "$HERE/src/mst2/eu/cluster/ViewLog.java" \
  "$HERE/src/mst2/eu/cluster/PowerOff.java" \
  "$HERE/src/mst2/eu/cluster/LogSaver.java" \
  "$HERE/src/mst2/eu/cluster/DriveLog.java" \
  "$HERE/src/mst2/eu/cluster/CarNight.java" \
  "$HERE/src/mst2/eu/cluster/SettingsRecord.java" \
  "$HERE/src/mst2/eu/cluster/Debug.java" \
  "$HERE/src/mst2/eu/cluster/AutoView.java" \
  "$HERE/../third_party/tetesh-mod-menu/src/mst2/eu/menu/MenuSettings.java" \
  "$HERE/../third_party/tetesh-mod-menu/src/mst2/eu/menu/MenuCatalog.java" \
  "$HERE/../third_party/tetesh-mod-menu/src/mst2/eu/menu/StockMenu.java" \
  "$HERE/../third_party/tetesh-mod-menu/src/mst2/eu/menu/MenuLanguages.java" \
  "$HERE/test/mst2/eu/menu/MenuSettingsCheck.java" \
  "$HERE/test/mst2/eu/cluster/NowPlayingCheck.java" \
  "$HERE/test/mst2/eu/cluster/WheelZoomCheck.java" \
  "$HERE/test/mst2/eu/cluster/DailyCheck.java" \
  "$HERE/test/mst2/eu/cluster/Check.java" \
  "$HERE/test/mst2/eu/cluster/ClusterCheck.java" \
  "$HERE/test/mst2/eu/cluster/ChainCheck.java" \
  "$HERE/test/mst2/eu/cluster/AutoViewCheck.java" \
  "$HERE/test/mst2/eu/cluster/CircleCheck.java"
"$JAVA" -cp "$OUT" mst2.eu.cluster.Check
"$JAVA" -cp "$OUT" mst2.eu.cluster.ClusterCheck
"$JAVA" -Djava.io.tmpdir="$OUT" -cp "$OUT" mst2.eu.cluster.ChainCheck
"$JAVA" -Djava.io.tmpdir="$OUT" -cp "$OUT" mst2.eu.cluster.AutoViewCheck
"$JAVA" -Djava.io.tmpdir="$OUT" -cp "$OUT" mst2.eu.cluster.CircleCheck
"$JAVA" -cp "$OUT" mst2.eu.cluster.NowPlayingCheck
"$JAVA" -Djava.io.tmpdir="$OUT" -cp "$OUT" mst2.eu.cluster.DailyCheck
"$JAVA" -Djava.io.tmpdir="$OUT" -cp "$OUT" mst2.eu.cluster.WheelZoomCheck
"$JAVA" -Djava.io.tmpdir="$OUT" ${VIEWDIR:+-Dviewdir="$VIEWDIR"} -cp "$OUT" mst2.eu.menu.MenuSettingsCheck
