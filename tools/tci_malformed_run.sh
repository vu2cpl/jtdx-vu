#!/bin/bash
BIN=$1; N=tcimalf; PORT=50261; O=/Volumes/HUB_NVME/claude-scratch/JTDX/pubtest/$N; rm -rf $O; mkdir -p $O
INI="$HOME/Library/Preferences/JTDX-VU - $N.ini"; APP="$HOME/Library/Application Support/JTDX-VU - $N"
[ -e "$INI" ] && { echo exists; exit 1; }
python3 /Users/manoj/projects/JTDX/tools/tci_malformed.py $PORT $O/tci.log 45 > $O/sim.out 2>&1 & SIM=$!
sleep 1
cat > "$INI" <<INI
[Common]
Mode=FT8
[Configuration]
MyCall=VU2CPL
MyGrid=MK83te
Rig=TCI Client RX1
PTTMethod=@Variant(\0\0\0\x7f\0\0\0\x1eTransceiverFactory::PTTMethod\0\0\0\0\xfPTT_method_CAT\0)
CATTCIPort=127.0.0.1:$PORT
TCIAudio=true
Polling=1
EnableTCPConnection=false
CheckForUpdates=false
INI
BEFORE=$(ipcs -m | awk '$5=="manoj"{print $2}' | sort)
"$BIN" -r $N > $O/app.log 2>&1 & P=$!
wait $SIM
if kill -0 $P 2>/dev/null; then echo "APP ALIVE"; else echo "APP DIED"; fi
kill $P 2>/dev/null; sleep 3; kill -9 $P 2>/dev/null
for q in $(pgrep -f "jtdxjt9 -s JTDX-VU - $N"); do kill $q; done
for m in $(comm -13 <(echo "$BEFORE") <(ipcs -m | awk '$5=="manoj"{print $2}' | sort)); do ipcrm -m $m 2>/dev/null; done
cat $O/sim.out; grep -c "sent bad" $O/tci.log
rm -f "$INI"; rm -rf "$APP"
