#!/bin/bash
# JTDX-VU: four copies on one fake FlexRadio that keeps ONE dax_tx stream per
# station, as a real radio (tools/fake_flex.py, FAKE_STATION_TX=1, 2-GUI-client
# limit). flexa and flexb become GUI clients with their own TX streams; flexc and
# flexd are refused, join a station, have their own dax_tx refused and must send
# on the station's stream. Each copy in turn is made to call CQ over UDP; the
# fake logs every transmission with the stream it came on (KK4CDK, 2026-10-18).
# Throwaway -r flexa..flexd profiles, removed afterwards.
# macOS: the bundle; Linux: BIN=build/jtdx under Xvfb (DISPLAY=:7 started if unset).
# NODAX_A=1: flexa runs without DAX audio, so its station has no dax_tx stream and
# flexc makes the station's stream and flexd, finding it under flexc's handle, warns
# "no DAX TX stream" on the status bar (flexa is not keyed).
# STATION_TX=2: the fake is KK4CDK's 6700 (joined copies' own stream dead, others hidden,
# packets only from the owner's port): copies 3-4 are heard only through the TX relay.
# MIXHOST=1: flexc and flexd type the radio as this computer's LAN address, flexa/flexb
# as 127.0.0.1 (not localhost: that is ::1 first, and the fake is IPv4 only)
# (KK4CDK's rc9 relay miss: the relay file name held the typed address).
# RADIO=host:port: a real radio instead of the fake (no fake log); with COPIES and
# KEY (copy names to key, default all), e.g. on the 6600 with nothing else connected:
#   RADIO=192.168.1.148:4992 COPIES="flexa:A:2299:2289 flexb:A:2297:2287 flexc:B:2295:2285" KEY=flexc
# Transmits for real: set the radio's power and band first.
# usage: [BIN=.../jtdx] [HOLD=45] [SETTLE=15] [NODAX_A=1] [STATION_TX=2] [MIXHOST=1] tools/flex_station_tx_test.sh
S=${S:-$(mktemp -d /tmp/jtdxvu-test.XXXXXX)}; J="$(cd "$(dirname "$0")/.." && pwd)"
if [ "$(uname)" = Darwin ]; then
  BIN=${BIN:-$J/build/bundle/JTDX-VU.app/Contents/MacOS/jtdx}
  INI() { echo "$HOME/Library/Preferences/JTDX-VU - $1.ini"; }
  DATA() { echo "$HOME/Library/Application Support/JTDX-VU - $1"; }
else
  BIN=${BIN:-$J/build/jtdx}
  INI() { echo "$HOME/.config/JTDX-VU - $1.ini"; }
  DATA() { echo "$HOME/.local/share/JTDX-VU - $1"; }
  if [ -z "$DISPLAY" ]; then export DISPLAY=:7; pgrep -f "Xvfb :[7]" >/dev/null || { Xvfb :7 -screen 0 1600x1000x24 >$S/xvfb.log 2>&1 & sleep 2; }; fi
fi
LANIP=$( (ipconfig getifaddr en0 || ipconfig getifaddr en1 || hostname -I | cut -d" " -f1) 2>/dev/null)
[ "$MIXHOST" = 1 ] && [ -z "$LANIP" ] && { echo "no LAN address for MIXHOST"; exit 1; }
COPIES=${COPIES:-"flexa:A:2299:2289 flexb:A:2297:2287 flexc:B:2295:2285 flexd:C:2293:2283"}
for spec in $COPIES; do n=${spec%%:*}; [ -e "$(INI $n)" ] && { echo "$n ini exists"; exit 1; }; done
if [ -z "$RADIO" ]; then
pgrep -f "fake_flex.py --port 4993" >/dev/null && { echo "fake running"; exit 1; }
(cd $S && FAKE_STATION_TX=${STATION_TX:-1} python3 $J/tools/fake_flex.py --port 4993 --log $S/ff_station.log --txdir $S/tx --wait 1 --forever > $S/ff_station.out 2>&1 &); sleep 2
fi
for spec in $COPIES; do IFS=: read n L u1 u2 <<< "$spec"
cat > "$(INI $n)" <<INI
[Common]
Mode=FT8
[Configuration]
MyCall=VU2CPL
MyGrid=MK83te
Rig=FlexRadio VITA-49 Slice $L
PTTMethod=@Variant(\0\0\0\x7f\0\0\0\x1eTransceiverFactory::PTTMethod\0\0\0\0\xfPTT_method_CAT\0)
CATTCIPort=${RADIO:-$([ "$MIXHOST" = 1 ] && [ $L != A ] && echo $LANIP || echo 127.0.0.1):4993}
TCIAudio=$( [ -n "$NODAX_A" ] && [ $n = flexa ] && echo false || echo true )
Polling=1
UDPServer=127.0.0.1
UDPServerPort=$u1
UDP2ServerPort=$u2
AcceptUDPRequests=true
EnableTCPConnection=false
CheckForUpdates=false
INI
("$BIN" -r $n > $S/app_$n.log 2>&1 &); sleep 6; done
sleep ${SETTLE:-15}
# one copy at a time: CQ, hold it through a transmission, halt
for spec in $COPIES; do IFS=: read n L u1 u2 <<< "$spec"
  [ -n "$NODAX_A" ] && [ $n = flexa ] && continue     # no sound card to key it with here
  [ -n "$KEY" ] && ! echo " $KEY " | grep -q " $n " && continue
  echo "== CQ from $n"; python3 $J/tools/udp_ctl.py $u1 cq sleep=${HOLD:-45} halt > $S/udp_$n.txt 2>&1 &
  sleep $(( ${HOLD:-45} - 5 ))     # Linux: the screen near the end, the status bar of the top window
  [ "$(uname)" != Darwin ] && command -v import >/dev/null && import -window root $S/screen_$n.png; wait; sleep 3; done
for spec in $COPIES; do n=${spec%%:*}; echo "== $n"
  grep -h -E "======== start|refused|joined GUI client|dax_tx|DAX TX|no DAX TX|relay|start failed|do_ptt 1|RF out" "$(DATA $n)/flex_trace.txt" 2>/dev/null | tail -${TAIL:-8} | cut -c1-150; done
[ -z "$RADIO" ] && echo "== fake" && grep -E "client gui|client bind|stream create|F3000001|TX |dropped" $S/ff_station.log | cut -c1-130
for spec in $COPIES; do n=${spec%%:*}; pkill -f "jtdx -r $n\$"; done; sleep 4
for spec in $COPIES; do n=${spec%%:*}; pkill -9 -f "jtdx -r $n\$"; pkill -f "jtdxjt9 -s JTDX-VU - $n"; done; pkill -f "[f]ake_flex.py --port 4993"; sleep 1
# a copy killed with -9 leaves its decoder's shared memory behind, and macOS has room
# for about seven: remove our user's unattached segments whose creator is gone
[ "$(uname)" = Darwin ] && ipcs -m -a | awk -v u="$USER" '$1=="m" && $5==u && $9==0 {print $2, $11}' |
  while read id pid; do kill -0 $pid 2>/dev/null || ipcrm -m $id; done
for spec in $COPIES; do n=${spec%%:*}; cp "$(DATA $n)/flex_trace.txt" $S/trace_$n.txt 2>/dev/null; rm -f "$(INI $n)"; rm -rf "$(DATA $n)"; done
echo "logs in $S"
