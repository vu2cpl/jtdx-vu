# Qt 5 → Qt 6: scope and decision paper

Written 25-12-2026 for Manoj VU2CPL. This plan only scopes the work: no app
code was changed. Base: public `jtdx-vu` at `eccc44fb` (0.7.8-rc5) and
private `jtdx-vu-private` at `4876a994` (0.7.8-rc5-priv).

**Update 25-12-2026: the port has started on branch `qt6-port`** (local only,
not pushed; `jtdx-vu`, Homebrew, the installed app and the shack inis are not
touched). Manoj decided: **use the official Qt (aqtinstall), not Homebrew's
Qt 6**, and **keep Intel Macs working as far as possible**. Progress is in
section 7.

## 1. Why now

- Homebrew deprecated `qt@5` (5.15.19) on **19-05-2026**, reason "unsupported".
  It will **disable it on 19-05-2027**. After that date `brew install qt@5`
  refuses. A Mac that already has it keeps working until a `brew cleanup`, a
  reinstall or a dependency upgrade breaks it.
- Builds that break on that date:
  - the macOS CI (`macos.yml` runs `brew install qt@5 ...` on every run);
  - any fresh Mac, including a new shack Mac or a rebuilt one.
- Qt 5.15 is end of life. The commercial LTS ended in May 2025, and the open
  source tree gets no more security fixes. JTDX-VU uses Qt's network and TLS
  code for Club Log, LoTW, eQSL, PSK Reporter and the update check.
- Windows is ahead of the Mac on this. MSYS2 already dropped the Qt 5 add-on
  modules from MINGW64 (HANDOVER 02-12-2026), then qt5-base itself (19-12-2026,
  which forced the move to UCRT64). UCRT64 still has Qt 5, but that will not
  last.
- Homebrew now packages Qt 6 as separate formulae (`qtbase`, `qtmultimedia`,
  `qtserialport`, `qtwebsockets`, `qttools`, `qt5compat`, `qttranslations`, all
  6.12.1, with bottles). A Qt 6 build therefore does not need the full `qt`
  formula.

## 2. What the tree uses that Qt 6 removed or changed

### How this was measured

1. I searched the public tree for every Qt 5 API that Qt 6 removed or changed.
2. I did a **throwaway probe build** on HUB_NVME, against the installed qt@5,
   with `-DQT_DISABLE_DEPRECATED_BEFORE=0x060000`. This macro hides every API
   that Qt 5.15 marks for removal in Qt 6. All targets were built: jtdx,
   jtdxjt9, udp_daemon_jtdx, message_aggregator, wsjt_qt, wsjt_qtmm and
   wsjt_cxx.

The probe found **only 9 compile errors in 7 files**. Some APIs were removed in
Qt 6 without being hidden in Qt 5, so the probe cannot catch them: QAudio*,
QRegExp, `qrand`, `networkAccessible`, `QAudioFormat::setCodec` and the
`QProcess::start(QString)` overload. The search covers those. The tree already
has 60 `QT_VERSION_CHECK` guards from earlier Qt 5.x work, which makes a build
that supports both Qt 5 and Qt 6 easy.

Effort is in focused working days, for Claude doing the work with Manoj
reviewing. Testing on air is in section 5.

### 2.1 Qt Multimedia audio (the soundcard path): 2–3 days, highest risk

Qt 6 rewrote Qt Multimedia:

- `QAudioDeviceInfo` → `QAudioDevice` (from `QMediaDevices`)
- `QAudioInput` → `QAudioSource`
- `QAudioOutput` → `QAudioSink`

`QAudioFormat` lost sample size, sample type, byte order and codec. It now
has one `sampleFormat` (`Int16`, `Float`, ...) in native byte order.

| File | Qt 5 audio use | Work |
|---|---|---|
| `soundin.cpp/.h` | `QAudioInput`, the format setup (codec, SignedInt, 16 bit, byte order), `setBufferSize`, state handling | Rewrite to `QAudioSource` with `QAudioFormat::Int16`. The buffer and state logic stays. |
| `soundout.cpp/.h` | `QAudioOutput`, the same format setup, `setVolume`, `setNotifyInterval(100)`, `setCategory("production")` | Rewrite to `QAudioSink`. Drop `setNotifyInterval` (nothing connects to `notify`) and `setCategory` (not in Qt 6). |
| `Configuration.cpp/.hpp` (~32 lines) | `QAudioDeviceInfo::availableDevices / defaultInputDevice / defaultOutputDevice`, `deviceName()`, the `SoundInName` / `SoundOutName` keys | Use `QMediaDevices::audioInputs()/audioOutputs()` and `QAudioDevice::description()`. **Settings migration:** save `id()` as well, and match the old saved name when no id has been saved yet (see below). |
| `mainwindow.cpp/.h` | the `QAudioFormat` for WAV save, the `initializeAudioOutputStream` / `startAudioInputStream` signal signatures | Change the types; the format becomes Int16, mono, 12000 Hz. |
| `Audio/BWFFile.cpp/.hpp` (22 lines) | builds the WAV header from `QAudioFormat` sample size and byte order | Use `bytesPerSample()` and little-endian, which every Qt 6 platform has. |
| `Modulator.hpp` | `#include <QAudio>` only | trivial |
| `AudioDevice.*`, `Detector.*`, `Modulator.cpp` | `QIODevice` subclasses | none |

**Device names change.** Qt 5 on Windows used WinMM, which cuts device names to
31 characters. Qt 6 uses WASAPI and gives full names. On macOS both versions
use CoreAudio names, but Qt 6 adds a stable `id()` (the device UID). The saved
`SoundInName` / `SoundOutName` will not match on Windows. Without a migration,
every Windows user would see the default device after the update. The fix is
to match a saved Qt 5 name to a Qt 6 device by prefix, then save both `id` and
name.

**TCI and Flex do not use Qt Multimedia.** TCI audio comes and goes as
QWebSocket binary frames (`TCITransceiver.cpp`). Flex DAX audio comes as
VITA-49 over `QUdpSocket`. On those paths the risk is the socket layer, not
audio, and both socket classes are close to unchanged in Qt 6.

### 2.2 QRegExp / QRegExpValidator: 1 day

Qt 6 removed `QRegExp`; it is only in the Core5Compat module.

| File | QRegExp lines |
|---|---|
| `HRDTransceiver.cpp/.hpp` | 44 (HRD's text protocol parsing) |
| `Configuration.cpp` | 10, plus `QRegExpValidator` |
| `LiveFrequencyValidator.cpp/.hpp` | 7 (validator subclass) |
| `wsprnet.cpp` | 5 |
| `MessageAggregator.cpp` | 3 |
| `GetUserId.cpp` | 2 |
| `decodedtext.cpp` | 1 |

There are 15 `QRegExpValidator` uses in all.

Two ways to do it:

- **(a) Rewrite to `QRegularExpression` / `QRegularExpressionValidator`.** 17
  files already use it. Most patterns carry over as they are. Watch for
  `exactMatch` (→ an anchored pattern), `indexIn` / `cap()` (→ `match()` and
  `captured()`) and wildcard mode.
- **(b) Link `Qt6::Core5Compat`.** The real Qt 6 build (section 3) showed
  this is **not** a full shortcut. Core5Compat has `QRegExp` but no
  `QRegExpValidator`. Qt 6's `QStringList` also has no `indexOf` /
  `lastIndexOf` taking a `QRegExp`, and the HRD parser uses both
  (`HRDTransceiver.cpp:368, 373, 382`). Those sites need rewriting either way.

Recommendation: (a). The HRD parser is the only large piece, and it can be
tested with HRD's sample replies.

### 2.3 Small removals and renames: 1–2 days in all

| API | Files | Fix |
|---|---|---|
| `qrand()` / `qsrand()` | `Modulator.cpp`, `TCITransceiver.cpp`, `FlexTransceiver.cpp` (noise or dither on Tx), `getfile.cpp`, `psk_reporter.cpp`, `mainwindow.cpp`, `main.cpp` | `QRandomGenerator::global()->generateDouble()` etc. **Listen to the Tx audio afterwards:** the Tx paths use it, and RAND_MAX scaling must stay the same. |
| `QNetworkAccessManager::networkAccessible()` (bearer management removed) | `eqsl.cpp`, `wsprnet.cpp` | Drop the check; the reply's error covers it. |
| `QProcess::start(QString)` single string | `mainwindow.cpp:2442` (jt9 decode command), `:10129` (user hardware command) | `startCommand()` (Qt 6.0+), or split into program + args. **jt9 is started this way: test decoding.** |
| `QDateTime::toTime_t()` | `mainwindow.cpp:5753`, `psk_reporter.cpp:90` | `toSecsSinceEpoch()` |
| `QOverload<int>::of(&QButtonGroup::buttonClicked)` | `jttypanel.cpp:182` | `&QButtonGroup::idClicked` |
| `QString::SkipEmptyParts` | `Configuration.cpp:3110`, `logbook/usstates.cpp:26`, the alias in `qt_helpers.hpp:70` | `Qt::SkipEmptyParts` (works on 5.15 already) |
| `Qt::ItemIsTristate` | `SampleDownloader/DirectoryNode.hpp:27` | `Qt::ItemIsAutoTristate` |
| `QLayout::setMargin` | `SampleDownloader.cpp:109` | `setContentsMargins(0,0,0,0)` |
| `QLibraryInfo::location` | `main.cpp:328` | `QLibraryInfo::path` |
| `Q_ENUMS` | `Configuration.hpp`, `Modes.hpp` | `Q_ENUM` |
| `QVariant::String == v.type()` | `Radio.cpp:32,46` | `v.typeId() == QMetaType::QString` |
| `qRegisterMetaTypeStreamOperators` (17 calls) | `MetaDataRegistry.cpp` | Remove them: Qt 6 registers stream operators on its own. **See the QSettings risk below.** |
| Old socket `error` signal (static_cast connects plus the `QT_VERSION` fallbacks) | `MessageServer.cpp`, `MessageClient.cpp`, `FlexTransceiver.cpp`, `mainwindow.cpp` (QProcess) | Keep only the `errorOccurred` branch. |
| `SIGNAL(error(QAbstractSocket::SocketError))` string connect on QWebSocket | `TCITransceiver.cpp:328` | `errorOccurred` from Qt 6.5. **A string connect fails at run time, not at compile time.** Check the console for "No such signal". Bookworm's Qt 6.4 still has `error`, so keep a version guard. |
| `endl` on QTextStream | `TraceFile.cpp`, `UDPDaemon.cpp`, `WFPalette.cpp`, `logbook/adif.cpp`, `logqso.cpp`, `main.cpp`, `mainwindow.cpp` | `Qt::endl` (5 files already guarded) |
| QTextStream default codec is now UTF-8 (was the locale codec) | `HRDTransceiver.cpp`, `TraceFile.cpp`, `WFPalette.cpp`, `logbook/adif.cpp`, `logbook/countrydat.cpp`, `logqso.cpp`, `mainwindow.cpp` | No change on macOS or Linux (UTF-8 already). On Windows an ADIF log with non-ASCII names written by Qt 5 in the ANSI code page would read differently. Test with a Windows log. |
| `int` vs `qsizetype` (`size()` is 64-bit) | 7 `std::min/max(… size() …)` sites; many `int n = list.size()` (warnings only) | Cast where the compiler complains. |
| `QSharedMemory::setKey` (deprecated in 6.6, still works) | `lib/ipcomm.cpp`, `main.cpp`, `mainwindow.cpp`; private `rxhub-jt9d.cpp` | Leave it for now. Legacy keys hash the same way, so app, jtdxjt9 and rx-hub still meet. Move to `QNativeIpcKey` later. |
| `QStandardPaths::DataLocation` (found by the real Qt 6 build) | 22 uses in 15 files: `Configuration.cpp`, `FlexTransceiver.cpp`, `HRDTransceiver.cpp`, `HamlibTransceiver.cpp`, `Modulator.cpp`, `PollingTransceiver.cpp`, `TCITransceiver.cpp`, `TransceiverBase.hpp`, `clublog.cpp`, `ctyupdate.cpp`, `logbook/logbook.cpp`, `logbook/usstates.cpp`, `logqso.cpp`, `main.cpp`, `mainwindow.cpp` | `AppLocalDataLocation`. **Check that it gives the same folder** (`~/Library/Application Support/JTDX-VU...`) on macOS, Windows and Linux. A different folder would make the log, ALL.TXT, cty.dat and the trace files seem to disappear. |
| `QFlags` no longer converts to `QVariant` (found by the real Qt 6 build) | `Qt::Align… + Qt::Align…` assigned to a `QVariant` in `Bands.cpp`, `FrequencyList.cpp`, `StationList.cpp`, `IARURegions.cpp`, `Modes.cpp` (10 sites) | `int (Qt::AlignHCenter \| Qt::AlignVCenter)` |
| `#include <QIODevice>` no longer comes in through other headers | `NetworkMessage.cpp` | Add the include. |
| `std::random_shuffle` (removed in C++17, not a Qt change) | `WSPRBandHopping.cpp:390, 392` | `std::shuffle` with a `std::mt19937` |
| `QFuture` / `QtConcurrent::run` | `mainwindow.cpp` (WAV save and read) | Qt 6 `run()` takes the callable directly. The two call sites need small edits (one uses `std::bind`). |

Not affected: `QSerialPort` / `QSerialPortInfo` (`Configuration.cpp`,
unchanged), `QWebSocket` apart from the signal above, `QUdpSocket` /
`QTcpSocket` / `QNetworkAccessManager` (24 files, unchanged APIs). The tree has
no `QDesktopWidget`, `QStringRef` / `midRef`, `QTextCodec`, `QSignalMapper`,
`QLinkedList`, `QRegExp`-based `QSortFilterProxyModel`, `QSound`,
`QMediaPlayer`, OpenGL or high-DPI attributes. The 6 `.ui` files and the
translations build unchanged with Qt 6's uic and lrelease.

### 2.4 QSettings compatibility: half a day, plus a test

The ini stores 17 custom types as `@Variant(...)`. Examples:
`FrequenciesForModes`, the station list, `SplitMode`, `PTTMethod`, `DataMode`
and `UserPalette`. Qt 6 reads Qt 5 `@Variant` values by type name, and only if
each type's stream operators are visible where its metatype is created.

If that fails, a setting **falls back to its default without any warning**.
The frequency list and the station list would be lost. Rig settings would
reset.

Test: copy Manoj's real `JTDX-VU.ini` and each profile ini. Start the Qt 6
build on the copies. Compare Settings with the Qt 5 build, then compare the
saved files.

Also check the opposite direction: a Qt 5 build must still read a file that the
Qt 6 build saved. Going back to the Qt 5 app is the fallback, so this matters.

### 2.5 Build system: 1 day

- **`CMakeLists.txt`**
  - Line 852: `find_package (Qt5 COMPONENTS Widgets SerialPort Multimedia
    LinguistTools WebSockets)` → `find_package (QT NAMES Qt6 Qt5 ...)` then
    `Qt${QT_VERSION_MAJOR}`.
  - Use the versionless `Qt::` targets in the 11 `target_link_libraries`
    lines.
  - `qt5_wrap_ui` / `qt5_add_resources` / `qt5_create_translation` /
    `qt5_add_translation` → versionless `qt_*` (Qt 5.15 has these too).
  - `Qt5::qmake` LOCATION and the `query_qmake` calls (lines 996–1009) →
    `QT6_INSTALL_PLUGINS` etc., or `qtpaths`.
  - `-DQT5` define: rename it or keep it.
  - **C++ standard:** lines 900–905 force `-std=c++11` / `--std=gnu++11`.
    Qt 6 needs **C++17**, so set `CMAKE_CXX_STANDARD 17`. This needs one full
    rebuild and may show a few C++17 warnings.
  - Windows: `find_package (Qt5AxContainer)` → `Qt6 COMPONENTS AxContainer`
    (Qt 6 has ActiveQt). `dumpcpp` lookup: add the `dumpcpp-qt6` name.
  - Install-time plugin dirs (lines 1548–1599): Qt 6 has **no `audio`
    plugin dir**. It has `multimedia/` (darwin / windows / ffmpeg backends)
    and **`tls/`** (TLS is now a plugin). Without `tls/`, HTTPS to Club Log,
    LoTW and GitHub fails at run time.
  - CPack deps (lines 1702–1718): change the Debian and RPM names to the
    Qt 6 packages.
- **Keep both versions buildable during the change.** With
  `find_package(QT NAMES Qt6 Qt5)` and `CMAKE_PREFIX_PATH`, the same tree builds
  against qt@5 or Qt 6. Qt 5 remains a fallback until the Qt 6 build has been
  tested on air.
- **Keep the Qt 6 API rule in place.** Add
  `QT_DISABLE_DEPRECATED_BEFORE=0x060000` to the Qt 5 build, so that new code
  cannot bring back a removed API.

### 2.6 macOS bundle and CI: 1 day (arm64), more for Intel

- **`macos-bundle.sh`**
  - `MACDEPLOYQT="$BREW/opt/qt@5/bin/macdeployqt"` → the Qt 6 one (check
    which Homebrew Qt 6 formula installs it once they are on the Mac).
  - Homebrew's Qt 6 `qtbase` links ICU (`icu4c@79`) and `openssl@4`. The bundle
    will carry the ICU libraries (~30 MB), so expect a larger zip. Qt 5 on
    macOS did not use ICU.
  - The `libwebp` / `libsharpyuv` fix-ups may change, because Qt 6's
    imageformats plugins link differently.
  - Check the bundle afterwards for `PlugIns/multimedia` and `PlugIns/tls`.
  - The "no Homebrew library" self-check stays as it is.
- **`.github/workflows/macos.yml`, arm64 job.** Change
  `FORMULAE="qt@5 hamlib fftw gcc boost libusb webp"` to `qtbase qtmultimedia
  qtserialport qtwebsockets qttools hamlib fftw gcc boost libusb webp` (add
  `qt5compat` only if 2.2 (b) is chosen). Set
  `CMAKE_PREFIX_PATH="$B"` (the Qt 6 formulae are linked, not keg-only).
- **Intel job (`macos-15-intel`).** Homebrew treats Intel as Tier 3: no bottles,
  so everything compiles from source. Today that is already up to ~6 h when the
  keg cache has expired. On Homebrew `qtmultimedia` pulls in `qtdeclarative`,
  `qtquick3d` and `qtshadertools`, and `qtbase` pulls in `icu4c@79` and
  `openssl@4`. A Qt 6 Intel build from source would probably exceed the 6 h job
  limit. Options:
  1. **Install the official Qt 6 binaries with `aqtinstall`.** They are
     universal (arm64 + x86_64) and load in minutes. The job takes only Qt from
     there and keeps Homebrew for hamlib, fftw and gcc. This is my
     recommendation for Intel, and it could serve arm64 too.
  2. **Drop the Intel zip** at the Qt 6 change. rcs already have no Intel zip.
     Manoj decides whether releases keep one.
- **`windows.yml`.** UCRT64 has Qt 6:
  - Packages: `mingw-w64-ucrt-x86_64-qt6-base`, `qt6-multimedia`,
    `qt6-serialport`, `qt6-websockets`, `qt6-tools`, `qt6-activeqt`,
    `qt6-translations`, `qt6-svg`.
  - Tool names: `windeployqt-qt6` (or `windeployqt6`) and the Qt 6 `dumpcpp`.
  - The OpenSSL DLL check (line 131) becomes a check that `tls/qopensslbackend.dll`
    is deployed.
  - Qt 6 Multimedia on Windows uses WMF / WASAPI instead of WinMM, so audio
    latency and device names change (2.1).
- **Pi `.deb` (meridianpi5) and Linux.**
  - Raspberry Pi OS Bookworm ships **Qt 6.4.2**: `qt6-base-dev`,
    `qt6-multimedia-dev`, `libqt6serialport6-dev`, `libqt6websockets6-dev`,
    `qt6-tools-dev`, `qt6-l10n-tools`. Ubuntu 24.04 has 6.4.2 as well.
    **Set 6.4 as the minimum**, with version guards for the few 6.5+ APIs
    (QWebSocket `errorOccurred`).
  - The other way is to move meridianpi5 to Trixie, which has Qt 6.8, and
    require 6.5+.
  - Change the CPack dependency list (2.5) and check it again with
    `apt-get install -s`.
  - Linux audio in Qt 6.4 goes through PulseAudio / PipeWire. Test one
    soundcard RX there, under Xvfb as `run_quit_test_linux.sh` does.

### 2.7 The private tree (`~/projects/jtdx-vu-private`): half to 1 day

The private tree differs from public 0.7.8-rc5 in 25 source and script files.
I searched every added line. **The private code adds no Qt 5-only API.** The
auto queue, Multi Answer (`multianswer.cpp`, `mainwindow_ma.cpp`), hunt and
`rxhubcontrol.cpp` use only `QProcess` (the list-form `start`, which is fine),
`QDesktopServices` and ordinary widgets.

Extra work, all in `macos-bundle.sh` (private diff lines 51–69):

- **`rxhub-jt9d`** is compiled with `clang++ -std=c++17 -F"$BREW/opt/qt@5/lib"
  -framework QtCore`. Its QtCore load path is then rewritten to
  `@executable_path/../Frameworks/QtCore.framework/Versions/5/QtCore`.
  - For Qt 6, point `-F` at the Qt 6 lib dir.
  - Qt 6 frameworks use `Versions/A`, not `Versions/5`, so the hard-coded
    path changes.
  - The helper itself uses `QCoreApplication`, `QSharedMemory` (legacy
    `setKey`, see 2.3), `QProcess`, `QFile`, `QTemporaryDir` and `QThread`.
    All of them build unchanged on Qt 6.
- **rx-hub** (Rust) does not link Qt.
- **Merge order.** Port public first, then merge into private. The private
  `mainwindow.cpp` diff is 723 lines, so expect conflicts there, but small ones.
  The port touches about 6 places in `mainwindow.cpp`.
- The Mac must run only -priv builds (rx-hub type 52). Build and install the
  Qt 6 -priv app before any Qt 6 test on air at the shack.

### 2.8 Total

| Area | Days |
|---|---|
| Audio (2.1) | 2–3 |
| QRegExp rewrite (2.2) | 1 |
| Small removals (2.3) | 1–2 |
| QSettings check (2.4) | 0.5 |
| CMake, C++17, plugins (2.5) | 1 |
| macOS bundle + CI, Windows CI, Pi (2.6) | 1.5–2 |
| Private tree (2.7) | 0.5–1 |
| **Code total** | **about 8–10 working days** |
| Testing on air + tester soak (section 5) | 2–4 weeks elapsed |

## 3. Throwaway probes, details

Both probes ran on HUB_NVME, on a copy of the `git ls-files` of `eccc44fb`.
Patches were made only in those copies, and the probe copies were deleted
afterwards.

### 3.1 Qt 5 with the Qt 6 removals hidden (25-12-2026)

- **Build:** Homebrew qt@5 5.15.19, `-DQT_DISABLE_DEPRECATED_BEFORE=0x060000`,
  `make -k`. Two lines were patched so the build could get past `wsjt_qt`
  (`ItemIsTristate`, `setMargin`).
- **Result:** wsjt_qt / wsjt_qtmm / wsjt_cxx and jtdxjt9 / udp_daemon /
  message_aggregator compile clean. The `jtdx` target stops at 7 errors: two
  `toTime_t`, two `QProcess::start(QString)`, one `QOverload::of(buttonClicked)`
  and two `QString::SkipEmptyParts`.

### 3.2 A real Qt 6.12.1 build (25-12-2026)

- **Qt:** official Qt 6.12.1 for macOS (universal), installed with
  `aqtinstall` into HUB_NVME `claude-scratch/JTDX/qt6/Qt` (2.1 GB). Modules:
  base, qtmultimedia, qtserialport, qtwebsockets, qt5compat. macdeployqt,
  lrelease and uic are included.
- **CMake:** configure **succeeds** with text swaps only: `Qt5` → `Qt6` in
  `find_package` and the targets, `qt5_*` → `qt6_*` macros, `-std=c++11` →
  `c++17`.
- **Build problem on this Mac:** Homebrew `qt@5` is force-linked, so its
  headers sit in `/opt/homebrew/include/Qt*`. The `-I/opt/homebrew/include`
  that comes with Boost, fftw and hamlib then pulls Qt 5 headers into the Qt 6
  build (524 errors). This is the same problem the AetherSDR build has. Fix for
  the probe: point those include dirs at a copy of `/opt/homebrew/include`
  without the `Qt*` entries. The port's CMake needs the same guard while qt@5
  stays linked. CI does not hit this, because it would not install qt@5.
- **Result after scratch fixes** (Core5Compat linked, `DataLocation` →
  `AppLocalDataLocation`, alignment casts, the stream-operator calls removed,
  the HRD `indexOf` loops, validators → `QRegularExpressionValidator`):
  - **`wsjt_qt` builds.** That is all of the rig control: Hamlib, TCI, Flex,
    HRD, DXLab, OmniRig, polling.
  - `jtdxjt9`, `udp_daemon_jtdx`, `wsprd` and all the simulators build too.
  - The `jtdx` target stops on 20 errors, all already listed in 2.1–2.3:
    `QAudioDeviceInfo` missing (in `Configuration.cpp`, `mainwindow.h`,
    `soundin.cpp`, `soundout.h`), QRegExp in `wsprnet.cpp`,
    `MessageAggregator.cpp` and `decodedtext.cpp`, `random_shuffle`,
    `toTime_t`, `SkipEmptyParts`, `QOverload::of`.
  - `mainwindow.cpp` and `Configuration.cpp` cannot get past the missing audio
    header, so their remaining errors appear only once audio is ported. The
    Qt 5 probe (3.1) suggests few are left there.
- **New items this build found,** now in 2.3: `QStandardPaths::DataLocation`
  (15 files), `QFlags` → `QVariant` (10 sites), a missing `QIODevice` include,
  `std::random_shuffle`, and Core5Compat lacking `QRegExpValidator` and
  `QStringList::indexOf(QRegExp)` (2.2).
- The Qt 6.12.1 install stays on HUB_NVME for the port. Delete
  `claude-scratch/JTDX/qt6` if the port is not done.

## 4. Keeping qt@5 alive instead: options and cost

| Option | Setup | Ongoing cost and risk |
|---|---|---|
| **A. Own tap** `vu2cpl/homebrew-qt5`: copy `qt@5.rb` without `deprecate!` / `disable!`, build bottles in GitHub Actions (`brew test-bot`) | 1 day. Each bottle build is 2–4 h on arm64 runners, more on Intel | Breaks when Homebrew updates a library qt@5 links (webp, libtiff, pcre2, ...) or a new Xcode / macOS SDK removes an API that Qt 5.15 calls. Each break needs a patch that nobody upstream writes. Windows is not covered. |
| **B. Archived keg tarball**: save today's qt@5 keg (arm64 + Intel) as a release asset in a private repo; CI unpacks it instead of `brew install` | 2–4 h | Cheapest. The keg links Homebrew libraries by absolute `opt/` path, so it breaks when one of them changes soname. Not usable for a fresh Mac without the same steps. The `actions/cache` copy the Intel job uses now expires after 7 days unused, so it is **not** an archive. |
| **C. Build Qt 5.15.19 from source** (qtbase, multimedia, serialport, websockets, tools, svg, translations) into a prefix on HUB_NVME; ship it as a CI asset | 1 day; a local build is ~1–2 h on the M4 Pro | No Homebrew dependency drift, but every new Xcode can need patches. Qt 5.15 gets no security fixes (TLS, network). Windows still depends on MSYS2 keeping qt5. |

None of these fixes the real problem. Qt 5 is dead upstream, Homebrew is
removing it, and MSYS2 is trimming it. Each option buys months, at a recurring
cost that lands without warning at release time.

## 5. Risk on air and how to test it

The main risk is the **soundcard path** (2.1): Qt Multimedia itself was
rewritten. TCI and Flex audio use network sockets, so their risk is smaller:
the socket APIs did not change. The things to watch are the QWebSocket signal
(2.3), `qrand` in the Tx dither and jt9 start-up.

Plan: build Qt 5 and Qt 6 apps from the same commit (the dual-version CMake in
2.5 makes this one flag) and compare them:

1. **TCI, automatic.** Run the `tools/fadetest` scenarios (`run.sh` with
   `fade_sim.py` + `udp_reply.py`) and `tools/tci_*` (`tci_player.py`,
   `tci_latestart_test.sh`, `tci_novfo_test.sh`, `tci_malformed_run.sh`,
   `silent_tci.py`) against both builds. Diff ALL.TXT (decodes, SNR, DT) and
   the Tx message sequence. Add `BIN=` for the Qt 6 build. Run at most two at a
   time (the SysV shared memory limit, HANDOVER 11-12-2026).
2. **Flex, automatic.** Run `tools/fake_flex.py` with the `flex_*_test.sh`
   scripts on both builds.
3. **Soundcard RX.** Play the same recorded WAVs into each build through a
   loopback device. BlackHole is not installed; it is a separate install and
   needs Manoj's OK. Compare the decode lists. Also open saved WAVs (BWFFile)
   in both builds.
4. **Soundcard TX.**
   - Record each build's Tx audio through the loopback.
   - Check the level against the TX slider, the 48 kHz rate and that the tone
     is clean (spectrum).
   - Decode the recording with `jt9`.
   - Then key the real rig into a dummy load and compare the ALC and power
     readings.
5. **Settings.** Run the QSettings round trip in 2.4 on copies of the real ini
   files, both directions.
6. **Windows and Pi.** Send rc zips to the usual testers (Miguel KK4CDK has
   four Flex slices). Ask specifically about soundcard device selection after
   the upgrade. Run a headless start on meridianpi5 plus one RX test.
7. **Log times.** With the computer on a time zone other than UTC, log a QSO by
   hand and one automatically; compare TIME_ON / TIME_OFF in `wsjtx_log.adi` and
   in the UDP ADIF with ALL.TXT.
8. **Soak.** Run Qt 6 -priv on the shack Mac for a week or two of normal
   operating before a public release. Keep the last Qt 5 -priv app on HUB_NVME
   as the fallback, as is done for rcs now.

## 6. Recommendation

**Port to Qt 6 in January–March 2027, well before 19-05-2027.** The code work
is about 8–10 days. Most of it is mechanical, and the probe showed the tree is
already close to Qt 6 clean. The risk sits in one area (soundcard audio), and
the existing fake-TCI, fake-Flex and dual-build comparison can test it.

Suggested order (Manoj decides the releases):

1. **Now, and cheap: insurance.** Archive the current qt@5 kegs (arm64 and
   Intel) as CI release assets (option B, 2–4 h). A May 2027 CI break would
   then not block an urgent fix. Optionally add
   `QT_DISABLE_DEPRECATED_BEFORE=0x060000` and the 9 one-line fixes from the
   probe to `jtdx-vu`. They work on Qt 5.15 today and shrink the Qt 6 diff.
2. **Port on a `qt6` branch.** First the CMake that supports both versions,
   then audio, then QRegExp and the small items, then the bundle and CI.
   Build against the official Qt 6.12.1 already on HUB_NVME (3.2).
3. **Test** as in section 5, then send Qt 6 rcs to testers.
4. **Remove the Qt 5 path** once a Qt 6 release has run for a few weeks.

Keeping qt@5 alive (section 4) costs less this month, but it keeps costing:
every Homebrew, Xcode or MSYS2 change can break it again, and the TLS code
stays unpatched. Use it only as the insurance in step 1, not as the plan.

### Open decisions for Manoj

- ~~Whether the Intel macOS zip stays~~ Decided 25-12-2026: keep Intel as far
  as possible (section 7.3).
- Pi: stay on Bookworm (Qt 6.4 minimum) or move meridianpi5 to Trixie (Qt 6.8).
- ~~Homebrew Qt 6 or the official Qt~~ Decided 25-12-2026: the official Qt
  through aqtinstall.
- ~~Intel Qt version~~ Decided 25-12-2026: **Qt 6.12 for both** Apple Silicon
  and Intel (section 7.3).
- The OK to install BlackHole for the loopback tests.

## 7. Progress on branch `qt6-port` (25-12-2026)

### 7.1 Done

One source tree builds against **Qt 5.15 or Qt 6 (6.4+)**. Qt 5 stays the
default; `-DJTDXVU_QT_MAJOR=6` picks Qt 6.

| Commit | What |
|---|---|
| `d2a3fe3f` | CMake for both Qt versions (C++17, Qt 5 headers from Homebrew kept out of a Qt 6 build); audio through `AudioCompat.hpp` (QAudioDevice/QAudioSource/QAudioSink on Qt 6); QRegExp → QRegularExpression; the small removals of 2.3 |
| `55582621` | Settings readable both ways; `tools/settings_compat_test.cpp` |
| `494e4936` | `macos-bundle.sh` takes the Qt from the build's CMake cache; `BUILD_DIR=` for another build folder; Qt 6 plugin checks |

Results:

- **Qt 5.15.19 (Homebrew) build:** 0 errors, all targets.
- **Qt 6.12.1 (official) build:** 0 errors, all targets; bundles to a 134 MB
  app (Qt 5: 80 MB) with `PlugIns/multimedia`, `tls`, `platforms`.
- **Settings:** copies of all 7 shack inis (600–625 keys each). The Qt 6 build
  reads every key with the same type and value as Qt 5; an ini written by the
  Qt 6 build reads back in the Qt 5 build with no invalid keys. One break was
  found and fixed: Qt 6 saved the waterfall palette under the name `Colours`,
  which Qt 5 cannot read.
- **Fake-TCI run (`tools/fadetest`, throwaway `-r` profile):** the Qt 6 app
  decodes, takes the UDP Reply, runs AutoSeq and keys TX over TCI.

### 7.2 Found on the way: SysV shared memory runs out

Every app instance and every rx-hub decoder (`jtdxjt9`) holds one 13.7 MB
SysV segment. macOS allows only `kern.sysv.shmall` = 25600 pages (~100 MB) in
all, so the 8th segment fails with "Unable to create shared memory segment."
Segments of crashed or killed processes stay behind (`ipcs -m`, NATTCH 0).
This is the same on Qt 5; Qt 6 does not change it (`QSharedMemory::setKey`
still uses SysV on macOS). It showed up here because test copies ran next to
the 3 live rx-hub decoders and 3 orphaned segments. Worth a separate fix
later: free orphans at start-up, or shrink `dec_data`.

### 7.3 Intel Macs

- The official **Qt 6.12** is universal (arm64 + x86_64) but needs
  **macOS 14.4 Sonoma** or later. Many Intel Macs stop at macOS 12–13.
- **Qt 6.8 LTS** (6.8.3 via aqtinstall, supported to 10-2029) runs on
  **macOS 12 Monterey** and later. The code on `qt6-port` builds with 6.4+,
  so the same tree works with 6.8.
- The other libraries also set a minimum: Homebrew builds hamlib, fftw,
  libusb and the gfortran runtime for the macOS it runs on (here macOS 26).
  The Intel CI job must build them with `MACOSX_DEPLOYMENT_TARGET=12.0`
  (or from source in the job) for the Qt 6.8 zip to start on macOS 12.
- **Decided (Manoj, 25-12-2026, final): Qt 6.12 for both Apple Silicon and
  Intel.** Reasons: today's public Intel zip already needs macOS 15 (its
  Homebrew gcc runtime and libraries have minos 15.0), so Qt 6.12's 14.4
  floor loses no current Intel user; macOS 12 support needs our own library
  builds and a second Qt version to test; Intel is going away (Homebrew
  dropped Intel bottles 09-2026, GitHub's Intel runners go in 2027). Both
  zips need macOS 15, as today.
- An earlier decision the same day (Intel on Qt 6.8 LTS, macOS 12+) was built
  and rehearsed first. That work stays in the tree, unused by CI, so it can
  come back if a Monterey/Ventura Intel tester appears:
  - `tools/macos-deps.sh` builds libusb 1.0.30, fftw 3.3.11 (single, threads,
    with its Fortran wrappers) and Hamlib 4.7.2 for a given
    `MACOSX_DEPLOYMENT_TARGET` and checks every result against it.
  - `-DJTDXVU_STATIC_FORTRAN_RUNTIME=ON` links libgfortran, libquadmath and
    libgomp statically, so no Homebrew gcc dylib is bundled. The linker warns
    that those archives were built for a newer macOS; they are plain C
    runtime code, but a run on a real macOS 12 Intel Mac must confirm it.
  - Qt 6.8 links the AGL framework, which macOS 26 SDKs lack; CMake drops it
    when the SDK has none.
  - `macos-bundle.sh` writes `LSMinimumSystemVersion` from the highest
    minimum in the bundle; `MIN_MACOS=12.0` fails the bundle (and lists the
    files) if anything needs more.
  - Rehearsed here on arm64 (Qt 6.8.3, macOS 12 target): the bundle reports
    minimum macOS 12.0 and passes the fake-TCI run (4 decodes, TX keyed).

### 7.3a Found on the air: the QSO log got local time as UTC (fixed 26-12-2026)

From Qt 6.7 a `QDateTimeEdit` converts the `QDateTime` it is given to its own
time zone, which is local time unless set. `LogQSO` passes the QSO start and end
through two of these fields, also for automatic logging, so `wsjtx_log.adi`,
`wsjtx.log` and both UDP outputs carried local time marked as UTC (5 h 30 min
ahead in India). Decodes and ALL.TXT were right, and nothing looked wrong in the
window at a station whose clock is on UTC. Fixed in the `LogQSO` constructor: both
fields are set to UTC (`setTimeZone`, or `setTimeSpec` before Qt 6.7). Qt 5.15 was
never affected, so no release has this bug. **The CI zips built from this branch
on 25-12-2026 have it: don't log with them.** They are also named plain
`0.7.8-rc5`, the same as the Qt 5 release, so since 26-12-2026 Qt 6 builds carry a
label after the version (`JTDXVU_QT6_LABEL` in `Versions.cmake`, first one
**0.7.8-rc5-qt6-utcfix**) in the title, About, Info.plist and zip names. The update
check still compares the plain version. Give each new Qt 6 test build its own label.

### 7.3b Windows: jtdx.exe ended at once, with no message (27-12-2026)

Reported by a tester; reproduced on Windows 10 with the 26-12-2026 zip
(`0.7.8-rc5-qt6-utcfix`): the process ends within a second with code 0 and
creates no lock or settings file. The Qt 5 rc5 zip started the same way runs.
The `main` in that jtdx.exe is Fortran's, from `lib/ft4/ft4sim.f90`: the
simulator was listed in `wsjt_FSRCS`, so it was in the library, and with Qt 6 the
linker took its `main` instead of the one that calls Qt's `WinMain`. No DLL was
missing. `ft4sim`, `ft8sim` and `ft8sim_gfsk` are out of the library now; each
keeps its own `add_executable`. `windows.yml` starts the staged program and fails
if it ends within 15 s. **Every Qt 6 Windows zip up to 26-12-2026 should be
expected to have this fault.** Confirmed fixed 27-12-2026: CI (windows run
52038726421, start check green) and the fix2 zip ran 15 s with `jtdxjt9` on
the .170 PC (Windows 10).

An Intel Mac tester also reported "does not open". That zip does start: under
Rosetta on macOS 27, off-screen, the main window and `jtdxjt9` ran for 22 s. Not
tried on a real Intel Mac. To ask the tester: macOS version (15 or later is
needed), first open (the test zips are not notarised, so Open Anyway or `xattr`),
and the shared-memory step in the README.

### 7.3c Controls that did nothing on Qt 6 (found and fixed 27-12-2026)

Seen in the start-up output as "No matching signal" / "No such signal". The code
connected by signal names that Qt 6 no longer has, so these compiled and stayed dead:

| Control | Code | Effect before the fix |
|---|---|---|
| "Next" dots of Tx 1-6 | `mainwindow.cpp`, `SIGNAL(buttonClicked(int))` -> `set_ntx` | the clicked message was not selected |
| Waterfall palette | `widegraph.cpp`, `on_paletteComboBox_activated (QString)` | palette did not change |
| WSPR Tx power | `mainwindow.cpp`, `on_TxPowerComboBox_currentIndexChanged (QString)` | dBm kept its old value |
| CAT data bits, stop bits, handshake, split, PTT method | `Configuration.cpp`, `on_*_button_group_buttonClicked (int)` | dependent fields were not refreshed at the click |

Fixed with signals that Qt 5.15 and Qt 6 both have: `idClicked (int)` for button
groups, the `int` form of `activated` / `currentIndexChanged` for combo boxes. A
search of all `SIGNAL()` strings and `on_<object>_<signal>` slots found no others
(`QWebSocket::error` in `TCITransceiver.cpp` is deprecated but still sent in 6.12).
**Check for the next Qt version:** start the app from a terminal; no line may say
"No matching signal" or "No such signal". First build with this and the 7.3b fix:
label **0.7.8-rc5-qt6-fix2**.

### 7.4 Still to do

1. ~~CI~~ Green on GitHub 25-12-2026 (branch `qt6-port` pushed): macOS run
   51776693174 (arm64 56 MB and Intel 58 MB zips), Windows run 51785939227
   (108 MB zip, tls/ has the OpenSSL and Schannel backends).
   `macos.yml` installs Qt 6.12.1 with aqtinstall 3.3.0 (cached) for both
   jobs; Homebrew installs hamlib, fftw, gcc, boost and libusb, not qt@5.
   `MIN_MACOS=15.0` fails the bundle if anything needs a newer macOS.
   `windows.yml` uses MSYS2's `qt6-*` packages. The .deb depends on
   `libqt6multimedia6` and `qt6-qpa-plugins` with Qt 6 (names checked on
   meridianpi5, Bookworm, Qt 6.4.2). Fixes the first runs needed:
   - Intel: the default deployment target was 10.12; Qt 6 headers need
     10.15+ (`std::filesystem`), so Qt 6 builds now default to 12.0 (arm64
     hid it: clang raises 10.12 to 11.0 there).
   - Windows: no `Qt::AxBase` in Qt 6 (only AxBasePrivate, via AxContainer);
     Qt 6 `dumpcpp` runs `moc.exe` from PATH, so `QtAxMacros.cmake` puts the
     Qt6::moc dir on PATH; it declares OmniRig `Mode()` as int (cast added);
     Qt 6 targets define `UNICODE` (CreateFileA for PTT, killbyname.cpp
     undefines it); `main.cpp` includes `windows.h`, Vista check Qt 5 only;
     `windeployqt6` has no `--no-angle`. `QT_FORCE_STDERR_LOGGING=1` keeps
     Qt tool errors in the CI log.
   - An arm64 job twice got no GitHub runner ("not acquired by Runner of
     type hosted"): capacity, not the build; re-run it.
2. Private tree: `rxhub-jt9d` links QtCore with a fixed `Versions/5` path;
   Qt 6 frameworks use `Versions/A`. Not committed there yet.
3. On-air tests from section 5: real soundcard RX/TX, Flex, Hamlib rigs,
   a Qt 6.8 build on an Intel Mac, then tester rcs (Manoj calls them).
