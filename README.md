# JTDX-VU for VUCG community — v0.7.7

VU2CPL's build of JTDX 2.2.159 for the VUCG community: macOS (Apple
Silicon and Intel), Windows x64 and Raspberry Pi / Linux arm64. It runs
as its own app alongside a stock JTDX install,
and it adds Club Log DXCC status and needed-DXCC alerts.

**Versioning:** JTDX-VU has its own version, set as `JTDXVU_VERSION` in
`Versions.cmake`. That version appears in the title, the About box,
Info.plist, PSK Reporter, ALL.TXT and UDP messages. The upstream base,
JTDX 2.2.159 (`version()`), is still shown in the title and About box,
and is still reported to WSPRnet.

JTDX is by Igor Chernikov UA3DJY, Arvo Järve ES1JA and the HF community,
upstream at [jtdx-project/jtdx](https://github.com/jtdx-project/jtdx).
JTDX itself is derived from WSJT-X by Joe Taylor K1JT, Bill Somerville
G4WJS, Steve Franke K9AN, Nico Palermo IV3NWV and others. The original
`README` and `INSTALL` files are kept unchanged. Licence: GPL v3
(`COPYING`).

The Club Log status and alerts design is ported from MSHV-Mac.

## Downloads

Get builds from [Releases](https://github.com/vu2cpl/jtdx-vu/releases):

| Platform | File | Runs on |
|---|---|---|
| macOS, Apple Silicon | `JTDX-VU-<ver>-macos-arm64.zip` | macOS 15 Sequoia or later (v0.7.5 and earlier: macOS 14) |
| macOS, Intel | `JTDX-VU-<ver>-macos-x86_64.zip` | macOS 15 Sequoia or later (full releases only; release candidates have no Intel zip) |
| Windows x64 | `JTDX-VU-<ver>-windows-x64.zip` | Windows 10 / 11, 64-bit |
| Raspberry Pi / Linux arm64 | `jtdx-vu-<ver>-linux-arm64.deb` | Raspberry Pi OS / Debian 12 (bookworm), 64-bit |

Each file has a matching `.sha256` checksum. JTDX-VU installs alongside a
stock JTDX on macOS and Windows; on the Pi the package replaces a stock
`jtdx` package.

## How to install

### macOS (Apple Silicon or Intel)

1. Download the zip for your Mac (Apple menu > About This Mac: "Apple
   M…" chip = arm64, "Intel" = x86_64) and double-click it to unzip.
2. Drag **JTDX-VU** into **Applications**.
3. **First launch.** From v0.7.5 the app is signed with a Developer ID
   and notarized by Apple, so it opens with only the usual "downloaded
   from the internet" question. Releases up to v0.7.4 are ad-hoc signed,
   not notarized, and macOS blocks their first open:
   - macOS 15 Sequoia and later: double-click JTDX-VU, click **Done** on
     the warning, then open **System Settings > Privacy & Security**,
     scroll down and click **Open Anyway** next to "JTDX-VU was
     blocked", and confirm.
   - macOS 14 Sonoma: right-click (Control-click) JTDX-VU > **Open** >
     **Open**.
   - Or, in Terminal: `xattr -dr com.apple.quarantine /Applications/JTDX-VU.app`
4. **Allow the microphone** when asked; that is how macOS names access to
   your radio's sound card. If you clicked Don't Allow, turn JTDX-VU on in
   System Settings > Privacy & Security > Microphone.
5. **Shared memory (one-time, every Mac).** The decoder needs more SysV
   shared memory than the macOS default; without it JTDX-VU stops with
   "Unable to create shared memory segment". In Terminal:
   ```bash
   sudo sysctl -w kern.sysv.shmall=32768 kern.sysv.shmmax=33554432
   ```
   That lasts until the next restart. To make it permanent, download
   [`Darwin/com.jtdx.sysctl.plist`](Darwin/com.jtdx.sysctl.plist) from
   this repo and run
   `sudo cp com.jtdx.sysctl.plist /Library/LaunchDaemons/`.
   It may need redoing after a macOS upgrade.
6. Set up your callsign, radio and audio in **JTDX-VU > Settings…**
   (Cmd+,).

**Upgrading:** quit JTDX-VU, replace the app in Applications with the
new one, and repeat step 3 if macOS asks. Settings
(`~/Library/Preferences/JTDX-VU.ini`) and data
(`~/Library/Application Support/JTDX-VU`) are kept.

### Windows 10 / 11 (64-bit)

1. Download `JTDX-VU-<ver>-windows-x64.zip`. Before unzipping,
   right-click the zip > **Properties**, tick **Unblock**, OK; this saves
   a warning for every file inside.
2. Right-click > **Extract All…** to a folder of your choice, for example
   `C:\JTDX-VU`. No installer and no administrator rights are needed.
3. Run **`bin\jtdx.exe`** in that folder. If Windows SmartScreen says
   "Windows protected your PC", click **More info > Run anyway** (the
   program is not code-signed). Right-click `jtdx.exe` > Send to >
   Desktop (create shortcut) for a desktop icon.
4. If Windows Firewall asks, allow access on private networks (JTDX-VU
   talks UDP to logging programs such as Log4OM, N1MM or JTAlert).
5. For rig control through OmniRig, install
   [OmniRig](https://www.dxatlas.com/OmniRig/) separately. Hamlib, TCI
   and the other rig interfaces are built in.

**Upgrading:** quit JTDX-VU and extract the new zip over the old folder
(or into a new one). Settings are stored in your Windows profile, not
in the program folder, so they are kept.

### Raspberry Pi / Debian 12 (arm64)

Needs a 64-bit Raspberry Pi OS (Bookworm) or Debian 12 on arm64 - a Pi 4
or Pi 5 is recommended.

1. Download `jtdx-vu-<ver>-linux-arm64.deb`, then in a terminal in the
   download folder:
   ```bash
   sudo apt update
   sudo apt install ./jtdx-vu-<ver>-linux-arm64.deb
   ```
   Keep the `./` - it tells apt to install the file rather than look for
   a package by that name. apt pulls in Qt, Hamlib and FFTW. A stock
   `jtdx` package can't be installed alongside; apt offers to remove it.
2. For CAT control over a USB serial cable, give your user access to
   serial ports once, then log out and back in:
   ```bash
   sudo usermod -aG dialout $USER
   ```
3. Start **JTDX-VU** from the menu (Sound & Video / Ham Radio), or run
   `jtdx` in a terminal.

**Upgrading:** install the new `.deb` the same way; settings are kept.
**Removing:** `sudo apt remove jtdx-vu`.

## Common problems

- **"Unable to create shared memory segment" (macOS).** The one-time
  shared-memory setting is missing on this Mac. See step 5 of the macOS
  install above.
- **The same message decoded at several frequencies**, 50 or 100 Hz apart
  and weaker than the real one. The receive audio is too loud and is
  clipping, which turns any mains hum into copies of every strong signal.
  Turn the receive audio down at the source (the rig's USB audio level,
  or SDR-Control) until the level meter reads about 30–40 dB on a quiet
  band. If copies remain at that level, look for a hum source, such as a
  laptop charger causing a ground loop. Unlike MSHV, JTDX shows the same
  message again when it is decoded more than 45 Hz away. To drop weaker
  repeats instead, tick **Misc > Hide FT8 dupe messages** in the menu bar
  (it is not in Settings). It is saved per profile, and a level that is
  too high still costs weak decodes.

## What's different from stock JTDX

- **Native build on current macOS.** Builds with Homebrew Qt 5.15,
  Hamlib 4.7 and gfortran 16. `macos-bundle.sh` produces an app that
  does not depend on Homebrew at run time.
- **Its own identity.** The app, window titles, dialogs and PSK
  Reporter ID all say JTDX-VU. PSK Reporter gets just "JTDX-VU v0.7.7"
  (no rig name, rc suffix or build id), so every copy is counted as
  one program. The title bar reads just "JTDX-VU for
  VUCG V0.7.7"; the JTDX / WSJT-X base and credits are in Help >
  About. Settings are in
  `~/Library/Preferences/JTDX-VU.ini` and data in
  `~/Library/Application Support/JTDX-VU`.
  - On first launch, JTDX-VU copies the stock JTDX settings and data
    across and repoints the paths in the .ini. The stock files are only
    read.
- **Tells you when a new release is out** (since v0.7.3). Once a
  day JTDX-VU asks GitHub for the latest JTDX-VU release: about 10 s after
  start, or later while it stays open, whenever a day has passed since the
  last check that got an answer. If it is newer than yours, a window shows
  its release notes with **Download** (opens the release page in your
  browser), **Skip This Version** and **Remind Me Later**; otherwise it
  says nothing. Test builds before a release are numbered `X.Y.Z-rc1`,
  `-rc2`...; a candidate counts as older than the release `X.Y.Z`, so it is
  told when that comes out. When GitHub can't be reached it also says nothing, and
  tries again an hour later and at the next start. Nothing is downloaded
  or installed. **Help > Check for Updates...** checks at any time and
  always says what it found. Turn the daily check off with Settings >
  General > "Check for updates automatically"; development builds (a
  version with "dev" in it) only check from the Help menu. The only
  request is one anonymous `GET` to `api.github.com`
  (`/repos/vu2cpl/jtdx-vu/releases/latest`); no other server is involved.
- **Country file kept current** (since 0.7.7). The built-in `cty.dat`
  (AD1C Big CTY) used to date from 22-02-2022, and its stale exact-call
  exceptions put some stations in the wrong entity (W9CG in Illinois showed
  as American Samoa). The app now ships the current file and fetches Big
  CTY from `country-files.com` into each profile's data folder when that
  copy is missing or over a week old (checked at start-up and every hour).
  It loads the download before using it, reloads the logbook when the
  version changed, and writes the result to ALL.TXT. A `cty.dat` you put in
  the data folder yourself is replaced by the next weekly download.
- **Club Log worked-before source** (File > Club Log & Alerts...). Your
  Club Log log replaces `wsjtx_log.adi` as the source for JTDX's own
  New DXCC / New Band / New Band+Mode colours, filters and auto-reply
  priorities.
  - Local QSOs from 7 days before the last fetch onward are counted as
    well, so a just-worked station doesn't show as new again.
  - Optional: count only QSOs confirmed by QSL, LoTW or eQSL (`Y` or
    `V`).
  - The log is fetched when the cached copy is more than 24 h old:
    checked at start-up and every hour while JTDX-VU runs (since 0.7.7;
    before, only at start-up, so a profile left running kept a weeks-old
    copy), or on demand with "Refresh now". Every result, a failed or
    refused fetch included, is written to ALL.TXT.
  - When the data is more than a week old (or was never fetched), a red
    warning window says so, like the update notice, with **Refresh now**
    and **Later**. It comes a minute after start-up and after each hourly
    check, at most once a day, and closes when a fetch succeeds.
- **Band and mode buttons** (after the MSHV switcher by LZ2HV). Two
  a single compact row above the decode panes (modes | bands | Show filter): one click changes mode, or moves to a
  band's working frequency for the current mode. The current band and
  mode are shown green. Choose which buttons appear in View > Band &
  Mode Buttons....
- **Show only needed decodes.** A **New only** tick above the decodes
  (since v0.6.0; a four-way "Show:" dropdown before) hides
  everything that doesn't get a "new" colour from Settings > Notifications -
  so what counts as new (DXCC, on this band, in this mode, zones, grid,
  prefix, call) is chosen once, there. It uses Club Log when enabled, turns
  amber while active (the **Bypass** button does not switch it off), and
  is live: ticking it re-filters every decode
  already on screen, and a just-worked station drops out. Traffic with your
  call, your QSO partner and a Wanted Call (worked before or not, so its
  beep still sounds) always show, and the Rx Frequency pane is never
  filtered.
- **Notifications page redesigned** (since v0.6.0): one row per kind of
  "new" in priority order, each with its band / mode checks, colour squares
  and beep on one line, plus "Already worked", "Messages and markers" and a
  live preview. **Background highlight** (since v0.6.0) off keeps the
  decode pane's background plain and puts the highlight colour on the text;
  since v0.7.6 that also covers your own Tx lines, QSY lines and
  the marker cell before the country (red for your call, blue for your QSO
  partner, the "new" colour on other stations' messages).
- **AutoSeq goes for what your log needs first** (since v0.6.0). Always
  on, no switch: when picking a CQ to answer, and when choosing between
  stations calling your CQ, AutoSeq takes a **new DXCC** first, then a
  DXCC **new on this band**, then one **new in this mode** (the same
  tests as the Show selector, from Club Log when enabled), and only then
  the usual JTDX order. A wanted station is picked even when AnsB4 /
  CallB4 are off; with none heard, nothing changes.
- **Queue a station for AutoSeq** (since v0.6.0). Right-click a decode
  in either pane > **Call CALL now** (named Queue CALL up to v0.7.5). AutoSeq calls it the next time it is
  decoded, ahead of wanted stations and
  callers, in queue order, and takes it off the queue once logged. The
  queue shows above the Rx Frequency pane while it has calls; right-click
  there (or the decode again) to remove one, or clear it. A queued QSO
  counts as your own run, so Auto CQ carries on afterwards. FT modes only.
  Since 0.7.8 **each band has its own queue**: on a band change (band menu
  or the rig) the old band's queue is kept aside and the new band's comes
  back, and the status line says so. A "Waiting CALL" ends on a band
  change; he stays in his band's queue, and back on that band his QSO
  starts from the beginning. The queues are not kept over a restart.
  Since v0.7.5 a queued pick also switches **Enable Tx** on if
  it was off (and moves your Tx period to the opposite one from where the
  station was heard), so the queue works while you are only listening.
  It still picks only between QSOs, with the DX Call box empty, except
  (since 0.7.7) for a queued station that your log wants more than the
  DX you are working (new DXCC > new on this band > new in this mode, the
  tests above): he takes over at once, as long as the DX has not yet sent
  you his R-report (after that the QSO is finished first). The dropped DX
  is queued, and the queue calls him again later.
  Since v0.7.6 any decode of him starts the calling, even
  while he works someone else (it used to wait for his CQ or the end of
  his QSO), and he is then called until the Tx watchdog, as a
  double-click pick is.
  **Right-click Halt Tx > Halt and queue CALL** (since v0.7.5)
  does it in one go for a busy station: Tx stops, the DX call is cleared
  and the station is queued, so AutoSeq calls it again when it sends CQ,
  RRR, RR73 or 73 to someone else (RRR since 0.7.7; since 0.7.7 the RR73/73 works with the
  Preferences… > Notifications "RR73/73" box off too; before, a queued
  station's RR73 was missed unless it was ticked). Such a station waits
  like this (shown in italics in the queue) instead of being called on any
  decode. Since 0.7.7 a station that was **not decoded** in your last Rx
  period when you used Halt and queue (he faded out) is queued the plain
  way instead, as the fade halt does: he is called again on his next
  decode (only his CQ, RRR, RR73 or 73 with "Halt TX if operator I called
  answered to other operator" ticked), and the QSO goes on from where it
  stopped (asked for by KK4CDK; before, his RR73 to others was missed and
  Tx never came back on). A queued station whose call was left in the DX
  Call box with Tx off (Tx stopped by hand) also gets Tx back on, from the
  message it stopped at, when he is decoded (since 0.7.7; before, the
  queue skipped him as "already the DX").
  If he calls you back meanwhile, AutoSeq answers him and the QSO
  carries on from where it stopped (fixed in 0.7.7: a halt during your
  report used to make AutoSeq forget it, so his R-report and 73 were
  ignored).
  If he comes back with a CQ or with a message to someone else instead,
  the QSO also goes on from where it stopped: your report, R-report or
  RR73 goes out again with the same report, not your Tx1 (since 0.7.7,
  asked for by KK4CDK; for a station whose Tx stopped after your report,
  by the fade halt or by Halt and queue, while he is still queued).
  To queue a station that way without calling him first, right-click
  his decode > **Queue CALL** (called when he is free: after his CQ, RRR, RR73 or 73) (since
  v0.7.6; before 0.7.7 the item read "wait for his CQ", though it always
  took his RR73/73 too). Since 0.7.8, if a station called this way
  answers someone else instead of you, Tx stops and he goes back on the
  waiting queue (in an Auto CQ run, back to CQ) instead of being called
  on top of his QSO; before, the wait held only for the first call.
  A queued station picked while you were not calling CQ no longer sends
  you "back to CQ" when he fades out: Tx stops and waits for him.
  **Waiting CALL when the DX fades out** (since 0.7.7, asked for by
  KK4CDK; on by default, switch it off with **AutoSeq > Faded-out DX wait > Off** to keep
  calling him as stock JTDX does): while AutoSeq
  calls a station, Tx stops when he has
  not been decoded in 3 of your Rx periods in a row (QSB, a fading
  DXpedition), and he is queued. While he waits, the Enable Tx button
  reads **Waiting CALL** on yellow (as in stock JTDX) and he is yellow in
  the queue. **Click it to end the hunt** (since 0.7.8, KK4CDK): he leaves
  the queue, the DX call is cleared and Tx stays off; to call him at once
  instead, double-click one of his decodes. When he is decoded again he
  is called at once, unless he is working someone else and
  **Preferences… > Sequencing > Halt TX if operator I called answered to
  other operator** is ticked (the default): then he waits for his CQ or
  RR73/73. A report or RR73 he sends you meanwhile is still answered.
  The same setting also keeps a plain-queued station from being picked
  while he works someone else.
  If other stations called you during those 3 periods, Tx does not stop:
  he is queued the same way and AutoSeq answers a caller.
  Nor does it stop when he was part of your own run (he answered your CQ,
  or came from the queue): he is queued and **CQ goes out again**. Only a
  station you picked yourself leaves Tx stopped on Waiting CALL.
  If someone calls you later, while he waits, Enable Tx goes back on and
  AutoSeq answers the caller; the queue calls him when that QSO is over.
  He waits at most **AutoSeq > Faded-out DX wait** (1, 2, 3, 5 or 10
  minutes, or No limit; default 2 minutes). Then he leaves the queue and
  the DX call is cleared: if his QSO answered your CQ, CQ goes out again
  (Enable Tx on); if you had replied to him, Tx stays off. If Tx is on for
  someone else by then, he only leaves the queue.
  **In Hound mode** (since 0.7.7-rc13, asked for by KK4CDK: a Fox/Hound
  DXpedition needs Hound mode) the queue is not used: when the Fox has not
  been decoded in 3 of your Rx periods, Tx pauses. His call stays in the DX
  box, with the message you were sending and your Tx frequency, and Enable
  Tx reads **Waiting CALL**. On his next decode Enable Tx goes back on and
  the exchange carries on from there. After **Faded-out DX wait** Tx
  stays off. Clicking Waiting CALL ends the wait with Tx off and the Fox's
  call cleared; another DX call ends it too.
- **160m crossband with India** (since v0.7.6): **Misc >
  Crossband 160m operation with India**, beside stock JTDX's Japan and
  Korea options. On FT8, a station outside India on dial **1.808**
  transmits on **1.840**, and an Indian station (VU, VU4, VU7) on dial
  **1.840** transmits on **1.808**, audio offset on top. Needs Split
  operation (Rig or Fake It: **JTDX-VU → Preferences… → Radio → Split
  Operation**). With the option on, the **160m** band button lands on your
  listening side: 1.840 for a VU call, 1.808 for everyone else. 1.808 FT8
  is in the default frequency list; an existing profile needs it added in
  **JTDX-VU → Preferences… → Frequencies**, or type 1.808 in the band box.
- **Double-click keeps calling a busy station** (since v0.7.6).
  A station you double-click is called whether or not he is still in a QSO,
  as in WSJT-X and MSHV. JTDX used to halt Tx as soon as he answered
  someone else (Settings > Sequencing "Halt TX if operator I called
  answered to other operator", or with your Tx within his guard band), so
  nothing called him when he finished; that halt now applies only to
  stations AutoSeq picked. Likewise the Settings > Sequencing answer
  counters ("answer CQ" / "answer in call" tries) no longer drop a
  double-clicked DX and switch to CQ when he answers someone else or
  the tries run out: he is called until the Tx watchdog stops you. If you
  don't want to keep calling, right-click Halt Tx > Halt and queue CALL:
  Tx stops and he is called again when he sends CQ, RRR, RR73 or 73 (asked for
  by KK4CDK; if he had faded out, on his next decode). A UDP Reply (a
  JTAlert or GridTracker click) counts as a double-click here (since 0.7.7;
  before, its DX was halted when he answered someone else on your Tx
  frequency). Right-click his decode > Call CALL now does not wait: it
  calls him as soon as he is decoded; Queue CALL (call when free) does.
- **Ignore a station** (since v0.7.6). Right-click a decode >
  **Ignore CALL**: AutoSeq never answers or calls it, for
  a caller who keeps calling after the QSO is logged. Ignoring the station
  being worked halts Tx and clears the DX call. The list shows under the
  queue, is kept per profile, and right-click there (or the decode again)
  removes a call. Stock JTDX's hidden version (Ctrl/Cmd + right-click
  Clear DX) still works but lasts only until restart and shows nowhere.
- **Shift your time to one station's DT** (next release, FT8). For a DX
  whose clock is off (say a DX at DT +2.5 that you want to work), right-click
  his decode > **Shift my time to CALL's DT (+2.5 s)**. JTDX-VU then moves
  its own time, for receiving and transmitting, so he decodes at DT 0 and
  your signal arrives where his decoder expects it. Your Mac's or PC's clock
  is not changed. While the time is shifted the Sync button shows the
  offset (**Sync -2.5**) with an amber outline. Stations with a correct clock then show at the
  opposite DT and may drop out, so use it for that one QSO. Once the QSO
  is logged **and complete** (nothing being sent, and JTDX-VU has moved
  on from him: another station, CQ, DX cleared, or Enable Tx off), the
  time goes back to system time by itself; so do right-click Sync, a band
  or mode change, or quitting. Right-click Sync now also works on macOS, where stock JTDX needed
  the button to have keyboard focus first.
- **SuperFox receive** (after 0.7.7, Hound mode). For a DXpedition that runs
  WSJT-X **SuperFox**: right-click the **Hound** button (it then reads
  **SuperFox**), or DXpedition menu > *SuperFox*.
  The Fox's 1.5 kHz wide signal (from 750 Hz, in the 00 and 30 s periods) is
  decoded and shown as normal Fox messages, and you answer as a normal Hound.
  The Fox's digital signature is not checked. The decoder is WSJT-X's
  (K1JT, K9AN, IV3NWV and the WSJT-X team), GPLv3.
- **DT in colour on decode lines** (since v0.7.7). In Band Activity and Rx
  Frequency the DT figure turns **amber** beyond ±0.5 s and **red** beyond
  ±1.0 s, so a station whose clock is off (or, when every line is coloured,
  your own clock) shows at a glance. With Background highlight on it gets
  a cell of its own (black on amber, white on red) so it reads on any line
  colour. Shift your time to that station's DT (above) to work him.
  Switch it off with **View > Colour off-time DT** (since 0.7.8, on by
  default; it applies to new decode lines).
- **No repeat logging** (since v0.7.6). A caller who missed your
  RR73 keeps sending R+report, and each RR73 sent back used to log the QSO
  again. Automatic logging now skips the same call, band and mode within
  10 minutes; the Log QSO button still logs.
- **LoTW user marks work again** (since v0.7.6, after JTDX
  2.2.160). JTDX puts `•` before the country of a station that uploads to
  Logbook of the World (`°` when the decode was also hinted, which alone is
  `*`). The list bundled with JTDX 2.2.159 ends in February 2022, and only
  uploads in the last 365 days count, so no station got the mark. JTDX-VU
  bundles the October 2026 list, and Settings > General > **Logbook of the
  World User Validation** (as in JTDX 2.2.160) has the list's URL with
  **Fetch Now**, which downloads the latest list from ARRL (about 6 MB) and
  uses it straight away, no restart; **Age of last upload less than** (365
  days by default) and the date of the newest upload in the list ("lotw CSV
  Version"). The fetched file is `lotw-user-activity.csv` in the data
  directory. It is not fetched automatically: press Fetch Now now and then.
- **AutoSeq calls only stations decoded right now** (since v0.6.0). JTDX
  could go back to a station that called your CQ up to 5 minutes ago and
  isn't heard any more; now every AutoSeq pick must be in the latest
  decode period. One exception (since 0.7.7): a station that called your
  CQ in one of the **two decodes before the latest** and was never
  answered is still answered when nobody new calls (callers who call once
  or twice and stop were being missed). A caller in the latest decode
  always comes first.
- **Who AutoSeq answers first** (since 0.7.7). Among stations calling you:
  queued stations, then your Wanted lists, then how new the station is to
  your log (new CQ zone, ITU zone, DXCC, grid, prefix, … as set in
  Notifications). Among equals, **a station that has already sent you his
  report comes before a new caller**: his QSO is half done, and if he waits
  his software drops you. Then the farthest station (AutoSeq > *Max
  distance instead of best SNR*) or the strongest. When a station whose
  report you never answered goes back to CQ, his QSO is over and AutoSeq
  starts it again with your report, instead of an R-report he would ignore.
- **UDP errors on the status bar** (since v0.6.0). A wrong or unreachable
  UDP server (Settings > Reporting) used to pop up a "Network Error" box on
  every send; now the status bar says "UDP host:port: ... - check Settings >
  Reporting", and a failed name lookup is retried every 30 s.
- **70cm and 23cm band buttons** (since v0.7.0, asked for by Frank PH2M
  for the European UHF/SHF FT8/FT4 activity). Tick them in View > Band &
  Mode Buttons... as for 4m and 2m. A 23cm FT8 working frequency
  (1296.174 MHz, as in WSJT-X) is in the default frequency list for new
  or reset lists; 70cm already had 432.174. Since v0.7.2, FT4 has its
  own spots there too (432.170 and 1296.170 MHz, as
  PH2M uses them), and there is an **8m** button (FT8 on 40.680 MHz,
  Region 1) for stations with an 8m permit. These rows are added once to
  an existing frequency list on first start; no reset needed.
- **QO-100** (since v0.7.0). A **QO-100** band button tunes FT8 on the
  satellite (10489.540 MHz downlink / 2400.040 MHz uplink). QSOs made on the
  transponder log as a satellite QSO, as LoTW wants: FREQ / BAND = uplink
  (13cm), FREQ_RX / BAND_RX = downlink (3cm), PROP_MODE SAT, SAT_NAME
  QO-100, SAT_MODE SX - as MSHV logs them - whichever side the radio's dial
  shows. New DXCC / band colours check against 13cm, the band these QSOs are
  logged on. RUMlog drops satellite fields from the usual WSJT-X UDP path, so
  with a secondary UDP server set (e.g. a RUMlog bridge) a QO-100 QSO is sent
  only as ADIF there.
- **TX and RX sliders** (since v0.6.0). The Pwr slider is now labelled
  **TX**: the transmit audio level, shown at its saved level from the
  start. **Since 0.7.8 this holds for TCI and the FlexRadio rig type too**,
  as in MSHV: the slider scales the audio JTDX-VU sends over TCI or DAX and
  leaves the SDR program's drive (RF power) alone; set the drive in the SDR
  program (or, on a Flex, in View > FlexRadio Panel... or SmartSDR). (0.6.0 to
  0.7.7 made it follow and set the SDR program's drive instead.) With TCI
  or a Flex the slider also uses **MSHV's 0 to 100 scale and curve**, so the same
  number gives the same level as MSHV (100 = 0 dB, 90 = -6.4, 80 = -9.4,
  50 = -16.6 dB; the tooltip shows the number and the dB). With a sound
  card it keeps the stock 0 to 450 scale (-45 to 0 dB). Switching TCI on or
  off keeps the level in dB, the per-band memories included. A new
  **RX** slider beside it raises or lowers the received audio going to the
  decoder and the level meter (-20 to +20 dB, 0 = as received), for any
  radio, TCI included.
  **Per band:** JTDX-VU > Preferences… > Audio > *Remember power settings
  by band and mode*: **Transmit** and **Tune** (stock JTDX) remember the TX
  slider per band and mode; **Receive** (since 0.7.8) does the same for the
  RX slider.
- **PSK Reporter map** (since 0.7.8, asked for by Marco I5MPN, as in JTDX
  2.2.160): **View > PSK Reporter** opens the pskreporter.info map in your
  browser for your call, the mode and band you are on (QO-100: the 13cm
  uplink) and the last 30 minutes: who heard you, and how well.
- **Choose which wanted filters show** (since v0.6.0): View > Wanted
  filters (or right-click a filter's label) shows or hides Callsign,
  Prefix, Grid and Country one by one, to give the Rx window more room. A
  hidden filter with text in it still applies.
- **A new band or mode starts with no transmitting** (since v0.5.2;
  Enable Tx and mode changes since 0.7.7). Changing band - from the band
  buttons or combo box, or on the radio / SDR program - or mode switches
  **Auto CQ** and **Enable Tx** off (a Tx in progress stops), and
  the status bar says so. **AnsB4** and **1 QSO** stay as you set them (they
  were switched off too up to v0.5.3). Starting the program is not a mode
  change.
- **No crash while TCI is reconnecting** (since v0.7.0). A frequency, PTT
  or rig restart arriving while the TCI link was still connecting could
  crash JTDX-VU (same fault as the quit crash fixed in v0.4.0, now closed for every
  path).
- **Settings boxes ignore a passing scroll** (since v0.7.5). A drop-down or
  number box in Settings reacts to the mouse wheel only after you click it, so
  scrolling down the page can't change the rig, a port or a device by accident.
- **Bypass button back** (since v0.7.5): the Auto CQ button had been
  drawn over the Bypass button below it, so Bypass looked missing (iw1gb).
- **Safer double-click on a decode** (since v0.7.5). Double-clicking a
  separator line, a free-text line under AutoSeq, or a `<your-call> 73` / `RR73`
  line that names no sender no longer flips the Tx period, clears the DX call or
  arms an empty message, and `RR73` is never taken as a callsign. Contributed by
  Vinod VU3ESV.
- **No cut-off late transmission** (since v0.7.5). Enable Tx (or an
  AutoSeq reply) late in your Tx period no longer keys up and sends only the tail
  of the message, which the other station can't decode. A late start is allowed
  only in the first fifth of the period (FT8 3 s, FT4 1.5 s, FT2 0.75 s, JT65 /
  JT9 12 s); after that Enable Tx stays on and Tx starts at your next period
  (KK4CDK). JTTY and WSPR are unchanged.
- **Stays in the QSO when the DX works someone else first** (since the next
  release). If a station calls you and gets your report, then finishes a QSO
  with another station first, its 73 to them no longer makes AutoSeq start over
  with your grid call; it keeps sending your report (issue #6, marinfyi).
- **Rig mode shown** (since v0.7.0). The round rig-status light left of the
  frequency is now a box showing the mode the rig reports (DIGU, USB,
  LSB...), in the frequency's font: green when it is the mode set in
  Settings > Radio, yellow when not - a radio left in LSB after a band change
  stands out. Orange while connecting, red ERR on a rig control failure
  (click it to reset, as before). Works in light and dark style.
- **Show US State** (since v0.7.4; Settings > General, beside Show DXCC names). U.S.A.
  stations show as `U.S.A.:FL`. The grid in the message is used first, and a
  square that covers several states lists them, largest share first
  (`U.S.A.:KY-IN-OH`). Without a grid, the callsign's state comes from the
  FCC licence database. That is the licence address, so a portable or moved
  station can show its home state. Both tables are built into the app from
  public-domain data: US Census state boundaries
  (`tools/build_us_grid_states.py`) and the FCC's weekly amateur dump
  (`tools/build_us_call_states.py`, the same rules as DXCA's WAS lookup). A
  newer `us_call_states.txt` in the log directory overrides the built-in one.
  Asked for by KK4CDK (Miguel), after the option in JTDX 2.2.160.
  Canadian stations get their province or territory the same way
  (`Canada:ON`, since v0.7.5; the box now reads *Show US State / VE
  province*): from the grid first (`Canada:QC-ON` for FN25), from Natural Earth's
  public-domain boundaries (`tools/build_ca_grid_provinces.py`), else from the
  callsign's prefix - VE/VA 1-9 (VE3 = ON), VO1/VO2 = NL, VY0 = NU, VY1 = YT,
  VY2 = PE, and the special-event prefixes by the same digits. A station that
  moved province but kept its call shows its old one when it sends no grid.
  Also asked for by Miguel KK4CDK.
- **FlexRadio over VITA-49, no SmartSDR needed** (since v0.7.0). Rig *FlexRadio VITA-49 Slice A..H* with the radio's
  address (e.g. `192.168.1.20:4992`) in the **FlexRadio:** field of
  Settings > Radio — or press **Discover** (since v0.7.4) beside it to find radios on the
  LAN (not over a VPN or between VLANs) — talks SmartSDR straight to a
  FLEX-6000/8000: it takes or creates a slice, tunes it, sets DIGU and keys
  it, and with *Use TCI / VITA-49 Audio* ticked the receive audio comes in
  as a DAX stream over VITA-49 and the transmit audio goes out the same way,
  so no DAX driver, virtual sound card or TCI bridge sits in the path. The
  radio sends that audio to the computer over UDP. JTDX-VU first sends the
  radio a packet, so the audio gets back through a firewall, NAT or VPN (since v0.7.4). If
  no audio arrives on two connects in a row, it stops reconnecting and says
  why (usually the firewall), and clicking the red ERR box reconnects. Audio
  that was flowing and then stops (a VPN or network drop) is not a firewall:
  it keeps retrying until the link is back, and goes back to the frequency
  you were on (both since v0.7.5). A key-up the radio is slow to confirm
  (over 3 s) skips just that over and keys again next cycle; only three in a
  row reconnect, and any reconnect goes back to your frequency instead of the
  radio's default 14.100 slice. If the link dies mid-over (the computer's
  address changed), the unkey is lost: JTDX-VU reconnects at once and closes
  its old session, which unkeys the radio (both since v0.7.6). One
  API session, so the radio's relays click once per over. Ported from the
  MSHV-Mac backend. No split: use Fake It or None. The TX slider is the
  DAX transmit audio level, as with TCI (since 0.7.8; before that it was the
  radio's RF power, and in the 0.7.8 test builds up to rc6 it did nothing on a
  Flex). Set RF and tune power in the panel below or in SmartSDR. **View > FlexRadio Panel...** shows the
  radio's meters and the slice's antennas and mode, and sets transmit power,
  the antenna tuner and the M-series front speaker, as MSHV's Flex panel
  does; antennas are remembered per band for transverter users. Each
  connection puts the slice back on your last frequency in your data mode. To go to a
  frequency that is not in your list (a DXpedition on 28.088, say) type it over the band
  name in the main window's band box and press Enter; the radio follows.
  **Several copies on one radio** (since v0.7.5): run one JTDX-VU
  profile per slice, each set to its own slice letter (*Slice A*, *Slice B*...).
  A Flex lets only two programs be GUI clients at a time (multiFLEX; the
  6700 answers a third with `client gui refused (0xf3000001)`), so the third
  and fourth copies join the first copy's station as non-GUI clients, the way
  SmartSDR's DAX program does, and take one of the radio's remaining slices:
  FLEX-6400 and Aurora 510 have 2 slices, 6600, 8600 and Aurora 520 have 4,
  6700 and 8800 have 8 (an M suffix changes nothing). Start the copies one
  after another, give every copy a different slice letter, and close them
  with Quit so each removes the slice it made. Asked for by KK4CDK.
  **The third and fourth copies transmit through the first copy** (since
  0.7.7, test build): on a real FLEX-6700 the radio takes transmit audio
  only from a station's GUI client (a joined copy's own DAX TX stream stays
  `tx=0`). So a joined copy sends its transmit audio over the computer's
  own network (localhost, so all copies on one computer) to the JTDX-VU copy
  whose station it joined, and
  that copy passes it on to the radio on its own stream. The Flex panel
  then says "transmit (via station)". That first copy must keep running, and
  while it transmits itself the joined copies' audio is dropped (a station
  has one transmitter). If the station belongs to SmartSDR rather than a
  JTDX-VU copy, the joined copy still says "the radio gives this copy no
  transmit audio"; then run all copies through SmartSDR and DAX with your
  usual CAT and DAX sound devices, as stock JTDX does. Tested on a
  FLEX-6600 with three copies (the third transmitting through the first);
  not yet confirmed on a 6700. Connecting and
  receiving work on a FLEX-6600; transmit is so far verified only against a
  software stand-in (`tools/flex_selftest.sh`). Each connection appends a
  trace to `flex_trace.txt` in the profile's data folder (File > Open log
  directory). When it passes 16 MB it starts over at the next connection,
  and the previous one is kept as `flex_trace.old.txt` (before 0.7.7-rc10
  it stopped recording instead). If you copy a
  QO-100 profile for the Flex, set its *QO-100 rig IF* back to 0.
- **TCI reconnects on its own** (since v0.5.2). If the SDR program
  (AetherSDR, ExpertSDR, Thetis, ...) is closed or restarted, Tx halts
  and the status bar says "TCI: ... reconnecting every 5 s" instead of
  the Rig Control Error box; once the SDR program is back it shows "TCI
  reconnected" and carries on. Other rig types behave as before.
  Up to v0.7.6-rc1, a drop in the middle of an over left every later over
  silent (PTT keyed, no TX audio) until JTDX-VU was restarted; fixed in
  v0.7.6.
  **Receive and transmit audio can come from different places** (since
  0.7.8): Preferences… > Audio > *Use TCI / VITA-49 Audio* has **Receive** and
  **Transmit** tick boxes. A direction left unticked uses the sound card
  chosen as Input or Output, e.g. receive from SDR Console through a virtual
  audio cable while a Flex transmits over VITA-49 (QO-100 with a separate
  receiver). With Receive unticked the Flex opens no DAX RX stream and the
  receive-audio watchdog is off; with Transmit unticked it opens no DAX TX
  stream and ExpertSDR is not asked for TCI transmit audio.
  With TCI audio on, JTDX-VU also watches the receive audio: if none
  arrives for 10 s (Tx aside), it asks for it again once, then says
  "no audio from the SDR program - restart it" and keeps retrying until
  audio is back ("TCI audio back"). AetherSDR 26.9.5 can stop sending
  TCI audio after the last audio client has been gone for over 10 s;
  restarting AetherSDR clears it, JTDX-VU can stay open.
  If the SDR program's opening message leaves out your receiver's frequency
  (AetherSDR can, when its slice sits on the other TCI receiver), JTDX-VU asks
  for it instead of reconnecting every 5 s with "TCI sent an unrecognized
  frequency" (since v0.7.5).
  If the SDR program refuses a frequency change and stays where it is
  (AetherSDR with an IC-705's dial lock on), JTDX-VU carries on at that
  frequency instead of dropping the link mid-over with "TCI failed set
  rxfreq"; with Split = Fake It that used to happen on every over (fixed
  in v0.7.6). Unlock the dial (Aether's slice lock button sets the
  IC-705's) for Fake It to work.
- **Auto CQ:** the **Auto CQ** button in the right-hand button
  column, directly under Monitor in every mode (since v0.5.3), also "Auto CQ" in the AutoSeq menu. After each logged QSO, JTDX-VU goes straight back to CQ
  or the next caller instead of halting Tx (also when the station called
  you on your own Tx frequency; up to 0.7.7-rc10 that case sent CQ over
  the waiting callers). Only QSOs from your own CQ
  continue: when you answer someone (double-click their CQ or QSO), Tx
  halts after that QSO, as with **1 QSO**, and while Auto CQ is on AutoSeq
  answers only stations calling you, never other CQs. Auto CQ is off in
  Hound mode. A station that doesn't
  answer is dropped after the AutoSeq counters (Settings > Sequencing),
  as usual. While Auto CQ is on the Tx watchdog is the **Auto CQ time
  limit** (Settings > JTTY, 5 minutes by default; 10 minutes fixed up to
  v0.5.0), so unanswered CQ still stops. While Auto CQ is on, the button
  counts that watchdog down (since v0.7.2) - "4:37", or "12m" from 10
  minutes up, on a second line under "Auto CQ" so the button keeps its
  width (since v0.7.3; v0.7.2 widened it): it runs down while you transmit and holds still while Tx
  is idle, like the "WD" box. Auto CQ and **1 QSO** exclude each
  other (since v0.6.0): switching Auto CQ on clears 1 QSO, and pressing
  1 QSO during an Auto CQ run means "finish this QSO, then stop" - both go
  off when Tx halts after it.
- **Sparse CQ** (AutoSeq menu, under Auto CQ and greyed out while Auto CQ
  is off; FT8 / FT4 / FT2; since
  0.7.8-rc6). For a flat band or a high noise floor, where a CQ every other
  period only stresses the Tx. With Auto CQ on, after 5 CQs in a row with no
  answer Tx waits (Enable Tx stays on) and tests the band every 10 minutes
  with 2 CQs, each followed by its Rx period. A station that answers a test
  CQ, or calls you during the wait, gets a normal AutoSeq QSO, and Auto CQ
  then goes on as usual until 5 more CQs go unanswered. The Auto CQ button
  shows "Sparse CQ" with "next 9:40" while it waits and "listening" while it
  tests. The three numbers are in Settings > JTTY > Sparse CQ. The Tx
  watchdog starts from full at every test. Sparse CQ as conceptualised by
  Gerry G3WIP / VP8DPD, who first built it in MSHV and tested it from the
  Falklands.
- **Enable Tx shows when it is armed** (since 0.7.7). While Enable Tx is
  off but something can switch it on by itself - **Auto CQ**, or a station
  in the AutoSeq queue - the button gets an orange border. Its tooltip
  lists the reasons. Needs AutoSeq.
- **AutoSeq > Auto queue** (since 0.7.7, on by default; the label was
  "Auto queue stations calling 4 times (CQ run)" until 25-12-2026). While you call CQ, a station that calls you 4 times
  without an answer is queued. After a decode in which nobody else called,
  JTDX-VU calls him with his report. He gets one try: with no answer after
  2 of your Tx, CQ starts again. He stays queued for 10 minutes at most.
  Not when you answered someone else's CQ.
- **AutoSeq > Log auto-queued QSOs** (since 0.7.7, on by default; greyed
  out while Auto queue is off). Logged without RR73 / 73: an auto-queued station's QSO is logged, and Tx goes back to CQ,
  when your RR73 gets no reply, or your R-report gets no RR73, in his next
  period.
- **AutoSeq > Special Message** (since 0.7.7, on by default; FT8 and FT4,
  standard calls only). In a CQ run, when another station called you in
  the same decode, the RR73 to the DX becomes
  `DX RR73; NEXT <MYCALL> -06`: RR73 to the DX and the next caller's
  report in one message, as MSHV's SM does it. As in MSHV, that message
  ends the DX's QSO (he is logged when it goes out) and starts the next
  station's: once the next station
  answers, he is worked even if the DX sends his R-report again. A DX who
  repeats his R-report while the next station is silent gets a plain RR73,
  never a second Special Message; the next station is worked when the DX
  is done. An answer decoded just after the next Tx began (a slow PC)
  restarts that Tx with his RR73. The Tx window shows it as one Tx line. A
  message changed during the same Tx period replaces the earlier Tx line,
  so only the message sent last shows. With **Single Shot QSO** on, no
  Special Message is sent: the DX gets a plain RR73 and Tx stops after his
  QSO, so no second QSO is begun that would be left unfinished.
- **RR73 is not cut short** (since 0.7.7). When a decode ends after your
  Tx started (for example with SWL decode passes), your first RR73 or 73
  stays on the air for the whole period. The next QSO starts at the next
  decode.
- **No Stop button:** Monitor is the one start/stop control for
  monitoring (switching it off also ends a "Decode remaining files" run).
- **Needed-DXCC alerts** when a decoded station is ATNO, a new band or
  a new mode, as in MSHV. "New mode" means no QSO with that DXCC yet, on
  any band, in the mode's DXCC group: **CW, Phone or Data**. So a confirmed
  RTTY QSO covers FT8 (since the next release; up to v0.7.6 it compared
  the mode name, and called FT8 new after an RTTY QSO). Since 0.7.7 every
  worked-before lookup uses these three groups: callsign, prefix, grid,
  zones and DXCC, per band and per mode, so a station worked on FT4 is not
  new on FT8. Club Log's FT4 records (MODE MFSK without SUBMODE) count as
  Data. The decode
  colour "New DXCC on Mode" and AutoSeq's ranking use the same groups.
  CQ/WAE-only areas count as their DXCC entity (since the next release):
  IG9/IH9 (Lampedusa, Pantelleria) and IT9 (Sicily) are Italy, 4U1V is
  Austria, GM/s Shetland is Scotland, JW/b Bear Island is Svalbard and TA1
  is Turkey, as for Club Log and LoTW. Up to v0.7.6 each was its own
  country, so IH9 showed as a new DXCC after Italy was worked.
  Alerts go to macOS notifications and/or Telegram,
  with a per-call/band cooldown (5–60 min).
  - The Club Log app password and the Telegram bot token are stored in
    the macOS Keychain (service `JTDX-VU`), never in the .ini.
- **JTTY** (new in v0.3.0): WSJT-X 3.2's
  period-free RTTY-style keyboard mode, ported from 3.2.0-rc1 — decoder,
  transmit, macros, Call next and Serial Number. Click, double-click or
  select a callsign in either decode pane to put it in DX Call, as in
  N1MM; punctuation around it is ignored.
  - **A JTTY screen of its own** (new in v0.5.0): the FT-only controls
    (Report, CL, Hound, AutoTX, AutoSeq, Wanted and the wanted filters,
    Bypass, 1 QSO, AnsB4, Enable Tx, Hint, SWL, AGCc, Filter, Decode,
    TX Even, the period progress bar) are hidden while JTTY is selected
    and come back in the other modes. The rest is regrouped: all the
    buttons (Tune, Monitor, Auto CQ, Halt Tx, Log QSO, Erase, Clear DX)
    in the right-hand column, the macro panel across the bottom, and
    **S / R / Name** QSO fields in a column beside Tx / Rx (RST sent and received, logged instead of a
    fixed 599; the name comes from the log when known), and a **Calls
    heard** list of the stations sending in the JTTY decodes (the call
    after DE, a call sent twice, the call in a CQ - not the station being
    called; since v0.6.0), coloured like Band
    Activity from the log / Club Log (new DXCC, new on the band, new in
    JTTY, new call, worked). Click a call to make it DX Call and put Rx
    on its frequency.
  - **24 macros in three banks:** F1–F8, Shift+F1–F8 and Option
    (Alt)+F1–F8, shown eight at a time as labelled buttons (Bank 1/2/3);
    each key works whichever bank is on screen. A **Set** picker on the
    panel switches macro sets. Macros and their button labels are edited
    in Settings > JTTY.
  - **Type-ahead:** a macro or typed message sent while another is on the
    air is queued ("Next: …" on the panel) and goes out as soon as the
    current one ends. Halt Tx or Esc clears the queue.
  - **Variables:** %M my call, %H DX call, %Q Call next, %N serial, %E
    the set's exchange, %RST the RST sent, %NAME his name, and station
    details %OP (name), %QTH, %TX (radio), %ANT (antenna). Set Serial
    Number to "none" for a non-contest QSO and %N is left out of %E.
  - **Auto logging from a macro** (since v0.7.3): put %LOG in a macro (e.g. "TU %H 73
    %LOG") and sending it also logs the QSO, straight in without the Log
    QSO dialog; %LOG itself is not sent, and a macro of just %LOG only
    logs. A QSO is logged once: pressing it again, or the "TU ..." message
    that normally opens the dialog, leaves an already-logged QSO alone
    until the DX call changes. The Log QSO button still opens the dialog.
  - **Auto CQ** (right-hand button column) repeats a macro with a gap
    after each call, 10 s by default, and stops after the **time limit**
    (5 minutes by default, since v0.5.1), which the button counts down
    while it runs (since v0.7.2); pressing it again turns it off and
    halts a CQ on the air (Esc and Halt Tx stop any JTTY send). In the FT
    modes the same button is Call Non-Stop. Settings > JTTY sets the
    macro, gap, call limit and stop-on-my-call, the station details, and
    named **macro sets**, each with its own %E exchange ("Contest
    (WSJT-X)" sends %RST %N, "Ragchew / DX" sends %RST). Serial Number
    shows only when the active set uses %N.
  - JTTY QSOs are logged as ADIF MODE MFSK / SUBMODE JTTY, like FT4.

  JTTY is by Joe Taylor K1JT, Steve Franke K9AN, Rob G4KLA and the
  WSJT-X team.
- **Profiles** (Profile menu): one complete settings set per rig —
  VITA-49, TCI, DAX, a QO-100 setup with its own CAT and audio — each with
  its own log and data directory. *New profile from current...* copies the
  current settings, switching restarts the program, and a plain launch
  opens the profile last used. Under the hood these are JTDX's `-r <name>`
  instances (`JTDX-VU - <name>.ini`), so `-r` on the command line still
  works.
  QO-100 through a transverter with SDR-Control for Icom: Settings >
  Frequencies > Frequency Calibration > *QO-100 rig IF* (e.g. 28.540) is
  what JTDX-VU sends the rig for the QO-100 channel; the readback (downlink,
  uplink or IF) is shown as 10489.540 and the log carries 2400.040 /
  10489.540, PROP_MODE SAT, SAT_NAME QO-100.
- **FT2** (new in v0.3.0): FT4's protocol at twice
  the speed — 3.75 s periods, 41.67 baud. FT2 was created by Martino
  Merola IU8LMC (ARI Caserta), with Salvatore Raccampo 9H1SR as lead C++
  developer; it first went on air in Decodium on 2026-02-16
  ([ft2.it](https://ft2.it)), and MSHV by Hrisimir LZ2HV added it in
  2.76.5 on 2026-03-24. JTDX-VU uses no Decodium code: it decodes and
  transmits FT2 with a scaled copy of JTDX's own FT4 chain, with MSHV's
  implementation as the reference. Default dial frequencies
  follow MSHV (14.084, 7.052, 21.144 MHz …). Add the FT2 button in
  View > Band & Mode Buttons... if you want it on the switcher.
  Since v0.6.0 the decoder also has MSHV's log-sum-exp demapper and
  "AP7": once a call pair has been decoded, the station's expected reply
  two periods later is matched against the likely messages for that pair,
  so reports a few dB below the normal floor still decode (shown with a
  trailing `7`). Measured on identical audio (a scripted QSO plus noise played
  to both over TCI, 2026-10-07): JTDX-VU and MSHV decode FT2 to the same
  floor, everything at -12 dB, about half at -15, nothing at -17, with no
  false decodes. MSHV prints FT2 reports 2-3 dB lower than JTDX-VU for the
  same signal, so compare counts, not numbers. Since v0.7.0 AP7
  keeps a call pair across short quiet spells and accepts decodes by MSHV's
  own rule; at -15 dB that roughly doubled the decodes (25 -> 47 of 120,
  MSHV 61), with no false AP7 decodes.
  Over UDP, FT2 decodes carry the mode `FT2`, as MSHV sends them (until
  v0.7.6 they carried FT4's `:` marker, so logging programs took them for
  FT4; issue #10).

## Build on other platforms

- **Windows and macOS release builds** come from GitHub Actions
  (`.github/workflows/windows.yml`, `macos.yml`). Run them from the
  Actions tab, or push a `v*` tag to attach the builds to that release.
  CI signs the Mac apps ad-hoc; `./macos-notarize.sh <zip>...` then
  re-signs them on the maintainer's Mac with the Developer ID (hardened
  runtime, `Darwin/JTDX-VU.entitlements`), notarizes and staples them, and
  rewrites the zip and its `.sha256` in place for
  `gh release upload <tag> JTDX-VU-*-macos-*.zip* --clobber`.
- **Raspberry Pi / Debian 12, Qt 6 (branch `qt6-port`):**
  `sudo apt install qt6-base-dev qt6-multimedia-dev qt6-serialport-dev qt6-websockets-dev qt6-tools-dev qt6-tools-dev-tools qt6-l10n-tools libhamlib-dev libhamlib-utils libfftw3-dev gfortran cmake`,
  then the same `cmake` line with `-DJTDXVU_QT_MAJOR=6` (Bookworm has Qt 6.4.2).
- **Raspberry Pi / Debian 12:**
  `sudo apt install qtbase5-dev qtmultimedia5-dev libqt5websockets5-dev libqt5serialport5-dev libhamlib-dev libhamlib-utils libfftw3-dev gfortran qttools5-dev-tools qttools5-dev libqt5svg5-dev cmake`,
  then
  `cmake .. -DCMAKE_BUILD_TYPE=Release -DWSJT_GENERATE_DOCS=OFF -DWSJT_SKIP_MANPAGES=ON -DCMAKE_INSTALL_PREFIX=/usr/local && make -j3 && cpack -G DEB`.

## Build (macOS, local)

```bash
brew install qt@5 hamlib fftw gcc boost libusb cmake
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DCMAKE_PREFIX_PATH="/opt/homebrew/opt/qt@5;/opt/homebrew" \
  -DCMAKE_Fortran_COMPILER=/opt/homebrew/bin/gfortran \
  -DWSJT_GENERATE_DOCS=OFF -DWSJT_SKIP_MANPAGES=ON \
  -DCMAKE_INSTALL_PREFIX=$PWD/dist
cmake --build . -j12
cd .. && ./macos-bundle.sh      # -> build/bundle/JTDX-VU.app
```

Install with `ditto build/bundle/JTDX-VU.app /Applications/JTDX-VU.app`
after quitting the running copy.

**Qt 6 (branch `qt6-port`, in progress).** The same tree builds with the
official Qt 6 from [aqtinstall](https://github.com/miurahr/aqtinstall)
(Homebrew's `qt@5` is disabled on 19-05-2027). Leave `qt@5` out of the
`brew install` line, then:

```bash
python3 -m venv ~/aqt && ~/aqt/bin/pip install aqtinstall
~/aqt/bin/aqt install-qt mac desktop 6.12.1 clang_64 -m qtmultimedia qtserialport qtwebsockets -O ~/Qt
cmake -S . -B build6 -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DJTDXVU_QT_MAJOR=6 -DCMAKE_PREFIX_PATH="$HOME/Qt/6.12.1/macos;/opt/homebrew" \
  -DCMAKE_Fortran_COMPILER=/opt/homebrew/bin/gfortran \
  -DWSJT_GENERATE_DOCS=OFF -DWSJT_SKIP_MANPAGES=ON -DCMAKE_INSTALL_PREFIX=$PWD/build6/dist
cmake --build build6 -j12
BUILD_DIR=$PWD/build6 ./macos-bundle.sh   # -> build6/bundle/JTDX-VU.app
```

CI builds both Apple Silicon and Intel this way with Qt 6.12
(`.github/workflows/macos.yml`); the zips need macOS 15, as now, because the
Homebrew libraries are built for the runner's macOS. `macos-bundle.sh`
writes that floor into the app (`LSMinimumSystemVersion`); `MIN_MACOS=15.0`
makes it a hard check.

Not used by CI, kept for an older Intel Mac if one is ever needed: Qt 6.8.3
runs on macOS 12. Build the libraries first with
`MACOSX_DEPLOYMENT_TARGET=12.0 tools/macos-deps.sh ~/deps`, put `~/deps`
at the front of `CMAKE_PREFIX_PATH`, add
`-DCMAKE_OSX_DEPLOYMENT_TARGET=12.0 -DJTDXVU_STATIC_FORTRAN_RUNTIME=ON`,
and bundle with `MIN_MACOS=12.0` (rehearsed on arm64 25-12-2026).

**Shared-memory limit (one-time).** The decoder needs a SysV
shared-memory segment. Without it, JTDX-VU fails with "Unable to create
shared memory segment". JTDX-VU needs 13.7 MB, and the stock JTDX
2.2.159-32A build needs 16.6 MB. The macOS default is 4 MB. Raise the
limit once, sized so both can run side by side:

```bash
sudo sysctl -w kern.sysv.shmall=32768 kern.sysv.shmmax=33554432
sudo cp Darwin/com.jtdx.sysctl.plist /Library/LaunchDaemons/
```
