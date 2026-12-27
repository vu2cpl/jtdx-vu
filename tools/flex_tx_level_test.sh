#!/bin/bash
# JTDX-VU: with a FlexRadio (VITA-49 rig type) the TX slider is the transmit
# audio level, as with TCI and a sound card and as in MSHV (28-12-2026; from
# 19-12 to 28-12 it did nothing on a Flex, before that it set the radio's RF
# power).  Runs a throwaway "-r flextxlevel" copy on tools/fake_flex.py with the
# TX slider at OutAttenuation=${A:-250}, calls CQ for one over and prints the
# peak of the DAX TX audio the fake radio recorded, and any rfpower command.
# Stock scale: A in 0...450 = -(450-A)/10 dB, 250 -> -20 dB.  MSHV scale
# (SCALE=mshv, the one used with TCI/Flex audio): A in 0...100.
# Expected: peak about 0.1 x the full-scale peak at -20 dB, and no "rfpower".
# usage: [BIN=.../jtdx] [A=250] [SCALE=jtdx|mshv] [S=scratch dir] tools/flex_tx_level_test.sh
set -u
S=${S:-$(mktemp -d /tmp/jtdxvu-test.XXXXXX)}; mkdir -p "$S/tx"; J="$(cd "$(dirname "$0")/.." && pwd)"
BIN=${BIN:-$J/build/bundle/JTDX-VU.app/Contents/MacOS/jtdx}
INI="$HOME/Library/Preferences/JTDX-VU - flextxlevel.ini"
APP="$HOME/Library/Application Support/JTDX-VU - flextxlevel"
PORT=${PORT:-4994}
[ -e "$INI" ] && { echo "flextxlevel ini exists - stopped"; exit 1; }
lsof -nP -iTCP:$PORT -sTCP:LISTEN >/dev/null 2>&1 && { echo "port $PORT in use - stopped"; exit 1; }
python3 "$J/tools/fake_flex.py" --port $PORT --txdir "$S/tx" --log "$S/fake.log" --forever > /dev/null 2>&1 &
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
Rig=FlexRadio VITA-49 Slice A
PTTMethod=@Variant(\0\0\0\x7f\0\0\0\x1eTransceiverFactory::PTTMethod\0\0\0\0\xfPTT_method_CAT\0)
CATTCIPort=127.0.0.1:$PORT
TCIAudio=true
Polling=1
UDPServer=127.0.0.1
UDPServerPort=2283
UDP2ServerPort=2282
AcceptUDPRequests=true
EnableTCPConnection=false
CheckForUpdates=false
INI
BEFORE=$(ipcs -m | awk '$5=="manoj"{print $2}' | sort)
"$BIN" -r flextxlevel > "$S/app.log" 2>&1 &
P=$!
sleep 15
python3 "$J/tools/udp_ctl.py" 2283 cq sleep=${HOLD:-35} halt > "$S/udp.txt" 2>&1
sleep 3
kill $P; sleep 3; kill -9 $P 2>/dev/null
for q in $(pgrep -f "jtdxjt9 -s JTDX-VU - flextxlevel"); do kill $q; done
kill $SIM 2>/dev/null
sleep 1
for m in $(comm -13 <(echo "$BEFORE") <(ipcs -m | awk '$5=="manoj"{print $2}' | sort)); do ipcrm -m $m 2>/dev/null; done
rm -f "$INI"; rm -rf "$APP"
for f in "$S"/tx/*.wav; do
  [ -e "$f" ] || { echo "no TX audio recorded"; break; }
  python3 -I - "$f" <<'PY'
import array, sys, wave
w = wave.open(sys.argv[1]); a = array.array("h", w.readframes(w.getnframes()))
print("TX over %s: %.2f s, peak %.4f of full scale" % (sys.argv[1].rsplit("/", 1)[-1], len(a) / 12000, max(abs(x) for x in a) / 32767 if a else 0))
PY
done
echo "rfpower commands sent: $(grep -c '< transmit set .*power=' "$S/fake.log" | tr -d ' ')"
echo "logs in $S"
