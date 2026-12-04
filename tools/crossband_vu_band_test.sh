#!/bin/bash
# JTDX-VU: 160m crossband with India, band button. A fresh profile has FT8
# on both 1.808 and 1.840; with the India option on, the 160m button must
# land a VU station on 1.840 and anyone else on 1.808 (and the over then goes
# out on the other one). Runs a throwaway "-r xbandbtn" copy on
# tools/fake_tci.py, parks it on 20m and waits 60 s for someone to press its
# 160m button, then calls CQ for one over and prints the vfo commands sent.
# Press the button by hand, or drive a renamed copy of the bundle (own
# CFBundleIdentifier) so a running JTDX-VU is never touched.
# usage: MYCALL=VU2CPL [OPT=false] [BIN=.../jtdx] tools/crossband_vu_band_test.sh
#        MYCALL=K1ABC ...
set -u
S=${S:-$(mktemp -d /tmp/jtdxvu-test.XXXXXX)}; mkdir -p "$S"; J="$(cd "$(dirname "$0")/.." && pwd)"
BIN=${BIN:-$J/build/bundle/JTDX-VU.app/Contents/MacOS/jtdx}
INI="$HOME/Library/Preferences/JTDX-VU - xbandbtn.ini"
APP="$HOME/Library/Application Support/JTDX-VU - xbandbtn"
PORT=50094
[ -e "$INI" ] && { echo "xbandbtn ini exists - stopped"; exit 1; }
python3 "$J/tools/fake_tci.py" "$S/fake.log" $PORT > /dev/null 2>&1 &
SIM=$!
sleep 2
cat > "$INI" <<INI
[Common]
Mode=FT8
Crossband160mVU=${OPT:-true}
RxFreq=1500
TxFreq=1500
[Configuration]
MyCall=${MYCALL:-VU2CPL}
MyGrid=MK83te
Rig=TCI Client RX1
PTTMethod=@Variant(\0\0\0\x7f\0\0\0\x1eTransceiverFactory::PTTMethod\0\0\0\0\xfPTT_method_CAT\0)
CATTCIPort=127.0.0.1:$PORT
TCIAudio=true
Polling=1
UDPServer=127.0.0.1
UDPServerPort=2259
UDP2ServerPort=2258
AcceptUDPRequests=true
EnableTCPConnection=false
CheckForUpdates=false
SplitMode=@Variant(\\0\\0\\0\\x7f\\0\\0\\0\\x1eTransceiverFactory::SplitMode\\0\\0\\0\\0\\x13split_mode_emulate\\0)
INI
BEFORE=$(ipcs -m | awk '$5=="manoj"{print $2}' | sort)
"$BIN" -r xbandbtn > "$S/app.log" 2>&1 &
P=$!
sleep 15
echo "vfo:0,0,14074000;" > "$S/fake.log.push"; sleep 4
echo "press the 160m button in the test window now (60 s)"
for i in $(seq 1 60); do grep -q "< vfo:0,0,18" "$S/fake.log" && break; sleep 1; done
sleep 5
python3 "$J/tools/udp_ctl.py" 2259 cq sleep=${HOLD:-25} halt > "$S/udp.txt" 2>&1
sleep 3
kill $P; sleep 3; kill -9 $P 2>/dev/null
for q in $(pgrep -f "jtdxjt9 -s JTDX-VU - xbandbtn"); do kill $q; done
kill $SIM 2>/dev/null
sleep 1
for m in $(comm -13 <(echo "$BEFORE") <(ipcs -m | awk '$5=="manoj"{print $2}' | sort)); do ipcrm -m $m 2>/dev/null; done
rm -f "$INI"; rm -rf "$APP"
grep -E "pushed|< vfo:0,[01],[0-9]|< trx:0,true|TX over" "$S/fake.log" | head -20
echo "logs in $S"
