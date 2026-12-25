# Fake-TCI test harness for the fade halt and the queue

Moved here from scratch on 2026-12-03 (it was only on HUB_NVME scratch).
Used for the Waiting CALL / fade halt and queue-takeover tests in HANDOVER.md.

- `fade_sim.py` - TCI server playing FT8 periods from `sig/` on a schedule
  (`SCHED="0:cq,6:caller,..."`, period numbers, 15 s each; env
  `PERIOD=7.5` for FT4 periods).
- `udp_reply.py` - UDP listener: logs every Decode (with its mode) and sends
  one Reply to the first decode matching a text, like a JTAlert click.
- `run.sh NAME TCIPORT UDPPORT HALTTXREPLYOTHER` - runs one test with a
  throw-away JTDX-VU profile; env `SCHED`, `TOTAL`, and `LOG` (a
  wsjtx_log.adi to preload, see `logs/`), `FADE` (the fade halt: AutoSeq > Faded-out DX wait
  not Off, default true), `WAIT` (Faded-out DX wait, minutes, default
  2), `OUT` (output dir), `SKIP` (Skip Tx1), `SIG` (another signal
  folder), `REPLY` (text of the decode the UDP Reply goes to, default
  `CQ SP9IMY`), `JVU` / `CONF` (extra ini lines for the `[JTDXVU]` /
  `[Configuration]` sections, newline-separated, e.g. `CONF=AutoQSOLogging=true`)
  `COMMON` (extra `[Common]` lines, e.g. `EnableHoundMode=true`), `VFO`
  (dial in Hz; Hound mode needs one off the FT8 calling frequencies, e.g.
  `VFO=14090000`, and split: `CONF='SplitMode=@Variant(\0\0\0\x7f\0\0\0\x1eTransceiverFactory::SplitMode\0\0\0\0\xfsplit_mode_rig\0)'`) and `BIN`
  (the app binary, default this tree's bundle), `MODE` (`FT8` default, or
  `FT4` together with `PERIOD=7.5` and FT4 signals made with `ft4sim`). Run at most two at a time:
  more ran macOS out of SysV shared memory (32 segments) on 2026-12-11. The test's
  `wsjtx_log.adi` is kept with its ALL.TXT.
- `ft2udp_run.sh` - FT2 decodes over UDP + Reply test (issue #10), with
  `tools/ft2_tci_sim.py` and FT2 periods made by `build/ft2sim`.
- `sig/` - cq.wav (CQ SP9IMY), other.wav (SP9IMY to another station),
  caller.wav (VU2CPL K2XYZ FN20, 1200 Hz, -8 dB), kcq.wav (CQ K2XYZ FN20) and
  krrr.wav (W1AW K2XYZ RRR), both 1200 Hz -8 dB, made with `build/ft8sim`.
  DXpedition signals (3B8XY: dcq, drpt, dk73, dkrpt, drr73, dsm) are in
  `/Volumes/HUB_NVME/claude-scratch/JTDX/dxsig` (`SIG=`).
  Queue resume test: `SCHED=0:caller,10:kcq,12:kcq TOTAL=14 REPLY="VU2CPL K2XYZ"`.

`run.sh` takes its scripts and `sig/` from this folder and writes to
`$OUT` (default `/Volumes/HUB_NVME/claude-scratch/JTDX/fadetest`).
`ft2udp_run.sh` still points at the scratch folder; adjust `D=`/`W=`.

Special Message tests (12-12-2026): signals made with
`build/ft8sim "MSG" F0 0.0 0.0 0.0 0 1 -8` - **no fading**: fspread 0.1 Hz
with 1 ms delay made them undecodable here. Send side (EA4DEI 1200 Hz, EA7E
1700 Hz, `CONF=AutoQSOLogging=true REPLY="VU2CPL EA4DEI"`):
`SCHED=0:xcall,2:xrr,2:ycall,4:xrr,4:yrr,6:y73` (EA7E answers while EA4DEI
repeats) and `SCHED=0:xcall,2:xrr,2:ycall,4:xrr,6:x73,6:ycall,8:yrr,10:y73`
(EA7E silent). Receive side (`REPLY="CQ EA4DEI"`): `VU2CPL RR73; K1ABC
<EA4DEI> -12` and `K1ABC RR73; VU2CPL <EA4DEI> -08`. Kept in
`/Volumes/HUB_NVME/claude-scratch/JTDX/sigsm`.
