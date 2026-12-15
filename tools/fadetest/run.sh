#!/bin/bash
# usage: run.sh NAME TCIPORT UDPPORT HALTTXREPLYOTHER
# env: SCHED, TOTAL, LOG (wsjtx_log.adi to preload), FADE (AutoSeq > Halt and
# queue a faded-out DX, default true), WAIT (Faded-out DX wait, minutes,
# default 2), OUT (output dir), SKIP (Skip Tx1, default false), SIG (signal
# folder, default sig/ here), REPLY (UDP Reply to the first decode with this
# text, default "CQ SP9IMY"), JVU / CONF (extra lines for the [JTDXVU] /
# [Configuration] sections, newline-separated), COMMON (extra [Common]
# lines, e.g. EnableHoundMode=true), BIN (app binary), MODE (FT8 or FT4,
# default FT8; with FT4 also set PERIOD=7.5 for fade_sim.py)
set -u
S=$(cd "$(dirname "$0")" && pwd); D=${OUT:-/Volumes/HUB_NVME/claude-scratch/JTDX/fadetest}; N=$1; PORT=$2; UP=$3; F=$4
BIN=${BIN:-/Users/manoj/projects/JTDX/build/bundle/JTDX-VU.app/Contents/MacOS/jtdx}
INI="$HOME/Library/Preferences/JTDX-VU - $N.ini"; APP="$HOME/Library/Application Support/JTDX-VU - $N"
[ -e "$INI" ] && { echo "$INI exists"; exit 1; }
O=$D/$N; rm -rf $O; mkdir -p $O
python3 $S/fade_sim.py ${SIG:-$S/sig} $O/tci.log $PORT 35 "${SCHED:-0:cq,6:other,8:cq}" ${TOTAL:-11} > $O/sim.out 2>&1 &
SIM=$!
python3 $S/udp_reply.py $UP "${REPLY:-CQ SP9IMY}" $O/udp.log &
UR=$!
sleep 1
cat > "$INI" <<INI
[Common]
Mode=${MODE:-FT8}
AutoSequence=true
QuickCall=true
AcceptUDPReplyMessages=3
FadeHaltQueue=${FADE:-true}
FadeWaitMinutes=${WAIT:-2}
SkipTx1=${SKIP:-false}
${COMMON:-}
[MainWindow]
TxFirst=false
[JTDXVU]
HaltOnFade=false
${JVU:-}
[Configuration]
MyCall=VU2CPL
SeqHaltTxReplyOther=$F
MyGrid=MK83te
Rig=TCI Client RX1
PTTMethod=@Variant(\0\0\0\x7f\0\0\0\x1eTransceiverFactory::PTTMethod\0\0\0\0\xfPTT_method_CAT\0)
CATTCIPort=127.0.0.1:$PORT
TCIAudio=true
Polling=1
UDPServer=127.0.0.1
UDPServerPort=$UP
UDP2ServerPort=$((UP-1))
AcceptUDPRequests=true
WriteDecodedDebugALLTXT=true
EnableTCPConnection=false
CheckForUpdates=false
${CONF:-}
INI
[ -n "${LOG:-}" ] && { mkdir -p "$APP"; cp "$LOG" "$APP/wsjtx_log.adi"; }
BEFORE=$(ipcs -m | awk '$5=="manoj"{print $2}' | sort)
"$BIN" -r $N > $O/app.log 2>&1 &
P=$!
wait $SIM
sleep 2
kill $P; sleep 3; kill -9 $P 2>/dev/null
for q in $(pgrep -f "jtdxjt9 -s JTDX-VU - $N"); do kill $q; done
kill $UR 2>/dev/null
for m in $(comm -13 <(echo "$BEFORE") <(ipcs -m | awk '$5=="manoj"{print $2}' | sort)); do ipcrm -m $m 2>/dev/null; done
cp "$APP"/*ALL.TXT "$APP"/wsjtx_log.adi $O/ 2>/dev/null; cp "$INI" $O/final.ini
rm -f "$INI"; rm -rf "$APP"
echo "$N done"
