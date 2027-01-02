#!/bin/sh
# Baut die fuenf Statusbilder (800x480, weiss auf durchsichtig) und die farbigen Vorschauen. Nur auf dem Mac (swiftc).
# Aufruf: sh tools/statusbilder/build.sh
set -eu
D="`cd "\`dirname "$0"\`" && pwd`"
T="`mktemp -d`"
swiftc -O -o "$T/draw" "$D/draw.swift"
mkdir -p "$D/vorschau"
one() {  # name, preview colour, title, lines...
  n="$1"; c="$2"; shift 2
  "$T/draw" "$D/$n.png" "$@"
  PREVIEW_BG="$c" "$T/draw" "$D/vorschau/$n.png" "$@"
}
one logs_only    0,128,0 "LOGS ONLY" "Nothing was installed or changed." "This card now only writes its logs." "This message disappears by itself."
one wait         0,0,255 "PLEASE WAIT" "MST2 CarPlay AID is working." "Do not remove the SD card." "Do not switch off the radio."
one install_ok   0,128,0 "INSTALLATION COMPLETE" "1. Restart the radio manually" "(hold the power button for about 10 seconds)." "2. Let it run for 2 minutes." "3. Then connect the iPhone by cable." "Testers: leave this card in, it collects the logs."
one uninstall_ok 0,128,0 "UNINSTALL COMPLETE" "The radio is back to the original files." "1. Restart the radio manually" "(hold the power button for about 10 seconds)." "2. Then remove the SD card."
one stopped      255,0,0 "STOPPED" "Something did not work." "Take a photo of this screen." "Restart the radio manually." "Then send the folder mst2d-carplay-aid" "from this SD card for analysis."
rm -rf "$T"
ls -la "$D"/*.png
