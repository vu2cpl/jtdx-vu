#!/bin/bash
# JTDX-VU: with TCI the TX slider is the transmit audio level, as with a sound
# card and as in MSHV (19-12-2026; before, it set the SDR program's drive).
# Runs a throwaway "-r tcitxlevel" copy on tools/fake_tci.py with the TX slider
# at OutAttenuation=${A:-250} (= -(450-A)/10 dB, 250 -> -20 dB), calls CQ for one
# over and prints the over's TX audio peak and any drive command sent.
# Expected at -20 dB: peak about 0.0999 (full scale 0.999) and no "< drive".
# usage: [BIN=.../jtdx] [A=250] [SCALE=jtdx|mshv (A in MSHV's 0...100)] [S=scratch dir] tools/tci_tx_level_test.sh
set -u
S=${S:-$(mktemp -d /tmp/jtdxvu-test.XXXXXX)}; mkdir -p "$S"; J="$(cd "$(dirname "$0")/.." && pwd)"
BIN=${BIN:-$J/build/bundle/JTDX-VU.app/Contents/MacOS/jtdx}
INI="$HOME/Library/Preferences/JTDX-VU - tcitxlevel.ini"
APP="$HOME/Library/Application Support/JTDX-VU - tcitxlevel"
PORT=50094
[ -e "$INI" ] && { echo "tcitxlevel ini exists - stopped"; exit 1; }
python3 "$J/tools/fake_tci.py" "$S/fake.log" $PORT > /dev/null 2>&1 &
SIM=$!
sleep 2
cat > "$INI" <<INI
[Common]
Mode=FT8
OutAttenuation=${A:-250}
OutAttenuationScale=${SCALE:-jtdx}
[Configuration]
MyCall=VU2CPL
MyGrid=MK83te
Rig=TCI Client RX1
PTTMethod=@Variant(\0\0\0\x7f\0\0\0\x1eTransceiverFactory::PTTMethod\0\0\0\0\xfPTT_method_CAT\0)
CATTCIPort=127.0.0.1:$PORT
TCIAudio=true
Polling=1
UDPServer=127.0.0.1
UDPServerPort=2281
UDP2ServerPort=2280
AcceptUDPRequests=true
EnableTCPConnection=false
CheckForUpdates=false
INI
BEFORE=$(ipcs -m | awk '$5=="manoj"{print $2}' | sort)
"$BIN" -r tcitxlevel > "$S/app.log" 2>&1 &
P=$!
sleep 15
python3 "$J/tools/udp_ctl.py" 2281 cq sleep=${HOLD:-35} halt > "$S/udp.txt" 2>&1
sleep 3
kill $P; sleep 3; kill -9 $P 2>/dev/null
for q in $(pgrep -f "jtdxjt9 -s JTDX-VU - tcitxlevel"); do kill $q; done
kill $SIM 2>/dev/null
sleep 1
for m in $(comm -13 <(echo "$BEFORE") <(ipcs -m | awk '$5=="manoj"{print $2}' | sort)); do ipcrm -m $m 2>/dev/null; done
rm -f "$INI"; rm -rf "$APP"
grep -E "TX over" "$S/fake.log"
echo "drive commands sent: $(grep -c '< drive' "$S/fake.log")"
echo "logs in $S"
