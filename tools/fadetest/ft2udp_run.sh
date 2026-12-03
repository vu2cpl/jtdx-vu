#!/bin/bash
set -u
W=/Volumes/HUB_NVME/claude-scratch/JTDX/ft2udp; N=ft2udp; PORT=50521; UP=2261
BIN=/Users/manoj/projects/JTDX/build/bundle/JTDX-VU.app/Contents/MacOS/jtdx
INI="$HOME/Library/Preferences/JTDX-VU - $N.ini"; APP="$HOME/Library/Application Support/JTDX-VU - $N"
[ -e "$INI" ] && { echo "$INI exists"; exit 1; }
rm -f $W/udp.log $W/sim.log $W/sched.txt
python3 /Users/manoj/projects/JTDX/tools/ft2_tci_sim.py --sig $W/sig --snr -8 --repeats 3 --port $PORT --log $W/sched.txt --wait 25 > $W/sim.log 2>&1 &
SIM=$!
python3 $W/udp_reply.py $UP "CQ K1ABC" $W/udp.log &
UR=$!
sleep 1
cat > "$INI" <<INI
[Common]
Mode=FT2
AutoSequence=true
AcceptUDPReplyMessages=3
[Configuration]
MyCall=VU2CPL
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
INI
"$BIN" -r $N > $W/app.log 2>&1 &
P=$!
wait $SIM
sleep 3
kill $P; sleep 3; kill -9 $P 2>/dev/null
pkill -f "jtdxjt9 -s JTDX-VU - $N"
kill $UR 2>/dev/null
cp "$APP"/*ALL.TXT $W/ 2>/dev/null
rm -f "$INI"; rm -rf "$APP"
echo done
