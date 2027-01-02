#!/bin/sh
# AID2 build: checks that the menu entry finds the main menu of the radio under other screen layers (voice control).
# Usage:  sh hmi/test-menuview.sh <MIBHMI.jar> [<JDK 8 directory>]
set -eu
MIBHMI="${1:?MIBHMI.jar missing}"; JDK="${2:-${JAVA_HOME:?}}"
HERE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd); OUT="$HERE/build/test-menuview"; M="$HERE/../third_party/tetesh-mod-menu/src/mst2/eu/menu"
rm -rf "$OUT"; mkdir -p "$OUT"
"$JDK/bin/javac" -source 1.3 -target 1.3 -nowarn -encoding UTF-8 -cp "$MIBHMI" -d "$OUT" $(find "$HERE/test-menuview" -name '*.java') "$M/MenuView.java" "$M/ViewSurvey.java" "$M/MenuDiagnostics.java" "$M/SkinBuilds.java" "$M/StockPage.java" "$M/Jump.java" "$M/StockMenu.java" "$M/MenuCatalog.java" "$M/MenuLanguages.java" "$M/MenuSettings.java"
CP="$OUT:$MIBHMI"
if command -v cygpath >/dev/null 2>&1; then CP="$(cygpath -m "$OUT");$(cygpath -m "$MIBHMI")"; fi      # Git Bash on Windows
"$JDK/bin/java" -noverify -cp "$CP" mst2.eu.menu.MenuViewCheck
"$JDK/bin/java" -noverify -Djava.io.tmpdir="$OUT" -cp "$CP" mst2.eu.menu.StockPageCheck
