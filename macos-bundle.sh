#!/bin/bash
# Build a self-contained JTDX-VU.app that runs without Homebrew.
# Output: build/bundle/JTDX-VU.app
#
# Prereq: a configured + built tree in build/ (cmake --build build), or in
# $BUILD_DIR. Its CMAKE_INSTALL_PREFIX must be <build>/dist.
#
# Qt 5 or Qt 6: the Qt the tree was configured with is read from its
# CMakeCache.txt (Qt6_DIR / Qt5_DIR); macdeployqt comes from that Qt
# (Homebrew qt@5, or e.g. the official Qt 6 from aqtinstall).
# The CMake install step is run here into build/dist; its fixup_bundle
# stage errors on current Homebrew (@rpath libsharpyuv), but dist/jtdx.app
# is complete by then. dist/ is an intermediate and is removed at the end.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
BUILD="${BUILD_DIR:-$ROOT/build}"
SRC="$BUILD/dist/jtdx.app"
OUT_DIR="$BUILD/bundle"
APP="$OUT_DIR/JTDX-VU.app"
BREW="$(brew --prefix)"
CACHE="$BUILD/CMakeCache.txt"
[ -f "$CACHE" ] || { echo "no CMakeCache.txt in $BUILD" >&2; exit 1; }
prefix="$(sed -n 's/^CMAKE_INSTALL_PREFIX:PATH=//p' "$CACHE")"
[ "$prefix" = "$BUILD/dist" ] || { echo "CMAKE_INSTALL_PREFIX is '$prefix'; configure with -DCMAKE_INSTALL_PREFIX=$BUILD/dist" >&2; exit 1; }
QT_CMAKE_DIR="$(sed -n 's/^Qt6_DIR:PATH=//p' "$CACHE")"
QT_MAJOR=6
if [ -z "$QT_CMAKE_DIR" ] || [ "$QT_CMAKE_DIR" = "Qt6_DIR-NOTFOUND" ]; then
  QT_CMAKE_DIR="$(sed -n 's/^Qt5_DIR:PATH=//p' "$CACHE")"; QT_MAJOR=5
fi
QT_PREFIX="$(cd "$QT_CMAKE_DIR/../../.." && pwd -P)"   # <prefix>/lib/cmake/QtN
MACDEPLOYQT="$QT_PREFIX/bin/macdeployqt"
[ -x "$MACDEPLOYQT" ] || { echo "no macdeployqt at $MACDEPLOYQT" >&2; exit 1; }
echo "Qt $QT_MAJOR from $QT_PREFIX"

rm -rf "${BUILD:?}/dist"
cmake --build "$BUILD" --target install > "$BUILD/install.log" 2>&1 || true
[ -x "$SRC/Contents/MacOS/jtdx" ] || { echo "install step did not produce $SRC (see $BUILD/install.log)" >&2; exit 1; }

mkdir -p "$OUT_DIR"
rm -rf "${APP:?}"
cp -R "$SRC" "$APP"
M="$APP/Contents/MacOS"
FW="$APP/Contents/Frameworks"

# rigctl*-jtdx are symlinks into the hamlib install (Homebrew Cellar, or the
# tools/macos-deps.sh prefix): make them real files
RIGCTL="$(sed -n 's/^RIGCTL_EXE:FILEPATH=//p' "$CACHE")"
HAMLIB_BIN="$(dirname "${RIGCTL:-$BREW/opt/hamlib/bin/rigctl}")"
for t in rigctl rigctld rigctlcom; do
  rm -f "${M:?}/$t-jtdx"
  cp "$HAMLIB_BIN/$t" "$M/$t-jtdx"
  chmod u+w "$M/$t-jtdx"
done
STATIC_FORTRAN="$(sed -n 's/^JTDXVU_STATIC_FORTRAN_RUNTIME:BOOL=//p' "$CACHE")"

"$MACDEPLOYQT" "$APP" -always-overwrite \
  $(for e in jtdxjt9 udp_daemon_jtdx wsprd_jtdx rigctl-jtdx rigctld-jtdx rigctlcom-jtdx; do
      echo "-executable=$M/$e"; done) > "$OUT_DIR/deploy.log" 2>&1

# macdeployqt misses libraries only reachable through @rpath
# (not needed when the gfortran runtime is linked statically)
case "$STATIC_FORTRAN" in ON|on|TRUE|true|1) ;; *)
  cp -L "$BREW/opt/gcc/lib/gcc/current/libgcc_s.1.1.dylib" "$FW/"
  # jtdxjt9 (OpenMP) wants libgomp through @loader_path; the CMake fixup_bundle
  # stage only sometimes copied it before it errored (2026-10-06: a bundle shipped
  # without it and jtdxjt9 died at launch, "Library missing")
  cp -L "$BREW/opt/gcc/lib/gcc/current/libgomp.1.dylib" "$FW/"
esac
ls "$FW"/libwebp*.dylib > /dev/null 2>&1 && cp -L "$BREW/opt/webp/lib/libsharpyuv.0.dylib" "$FW/"
chmod u+w "$FW"/*.dylib
for f in "$FW"/libwebp*.dylib; do
  [ -e "$f" ] || continue   # Qt 6 (official) bundles no Homebrew libwebp
  install_name_tool -change @rpath/libsharpyuv.0.dylib @loader_path/libsharpyuv.0.dylib "$f" 2>/dev/null
done

# any remaining absolute refs outside macOS itself (Homebrew, or the
# tools/macos-deps.sh prefix) → bundled copy
while IFS= read -r f; do
  file "$f" | grep -q Mach-O || continue
  otool -L "$f" | tail -n +2 | awk '{print $1}' | { grep '^/' | grep -Ev '^(/System/|/usr/lib/)' || true; } | while read -r l; do
    b="$(basename "$l")"
    [ -f "$FW/$b" ] || cp -L "$l" "$FW/"
    install_name_tool -change "$l" "@executable_path/../Frameworks/$b" "$f" 2>/dev/null
  done
done < <(find "$APP/Contents/MacOS" -type f)

# bundled dylibs that name another one as @rpath/<lib> (resolved to Frameworks/):
# copy any that are missing from Homebrew, until none are (2026-10-15: Homebrew
# freetype 19:05 started linking libbrotlidec -> @rpath/libbrotlicommon and the
# bundle died at launch, "Could not load the Qt platform plugin cocoa")
while :; do
  added=0
  for f in "$FW"/*.dylib; do
    for b in $(otool -L "$f" | tail -n +2 | awk '{print $1}' | sed -n 's#^@rpath/##p'); do
      [ -f "$FW/$b" ] && continue
      src="$(ls "$BREW"/lib/"$b" "$BREW"/opt/*/lib/"$b" 2>/dev/null | head -1)"
      [ -n "$src" ] || { echo "no Homebrew copy of @rpath/$b (needed by $(basename "$f"))" >&2; exit 1; }
      cp -L "$src" "$FW/"; chmod u+w "$FW/$b"; added=1
    done
  done
  [ "$added" = 1 ] || break
done

# check: every @rpath dylib a bundled library names is present
missing="$(for f in "$FW"/*.dylib; do otool -L "$f" | tail -n +2 | awk '{print $1}' | sed -n 's#^@rpath/##p'; done \
           | sort -u | while read -r l; do [ -f "$FW/$l" ] || echo "$l"; done)"
[ -z "$missing" ] || { echo "@rpath libraries missing from the bundle:" >&2; echo "$missing" >&2; exit 1; }

# check: every @loader_path / @executable_path ../Frameworks dylib is present
missing="$(find "$APP/Contents/MacOS" -type f | while IFS= read -r f; do
             file -b "$f" | grep -q Mach-O || continue
             otool -L "$f" | grep -o '@[a-z_]*/\.\./Frameworks/[^ ]*\.dylib' | sed 's#.*/##'
           done | sort -u | while read -r l; do [ -f "$FW/$l" ] || echo "$l"; done)"
[ -z "$missing" ] || { echo "libraries missing from the bundle:" >&2; echo "$missing" >&2; exit 1; }

# check: no Homebrew dependency lines left
left="$(find "$APP" -type f | while IFS= read -r f; do
          file -b "$f" | grep -q Mach-O || continue
          otool -L "$f" | tail -n +3 | { grep "$BREW" || true; } | sed "s#^#$f: #"
        done)"
[ -z "$left" ] || { echo "Homebrew references remain:" >&2; echo "$left" >&2; exit 1; }

# check: nothing still loads Qt from outside the bundle (a Qt that is not
# under Homebrew, e.g. the official Qt 6)
left="$(find "$APP" -type f | while IFS= read -r f; do
          file -b "$f" | grep -q Mach-O || continue
          otool -L "$f" | tail -n +2 | { grep -F "$QT_PREFIX" || true; } | sed "s#^#$f: #"
        done)"
[ -z "$left" ] || { echo "references to $QT_PREFIX remain:" >&2; echo "$left" >&2; exit 1; }

# check: no library loaded from any absolute path outside macOS itself
left="$(find "$APP" -type f | while IFS= read -r f; do
          t="$(file -b "$f")"
          echo "$t" | grep -q Mach-O || continue
          n=1; echo "$t" | grep -qE 'shared library|bundle' && n=2   # 2: skip the id line of a dylib
          otool -L "$f" | grep -v ':$' | tail -n +$n | awk '{print $1}' | { grep '^/' | grep -Ev '^(/System/|/usr/lib/)' || true; } | sed "s#^#$f: #"
        done)"
[ -z "$left" ] || { echo "libraries outside the bundle remain:" >&2; echo "$left" >&2; exit 1; }

# check (Qt 6): the audio backend and the TLS plugin are in the bundle;
# without tls/ every HTTPS request (Club Log, LoTW, update check) fails
if [ "$QT_MAJOR" = 6 ]; then
  for d in multimedia tls platforms; do
    ls "$APP/Contents/PlugIns/$d/"*.dylib > /dev/null 2>&1 || { echo "Qt 6 plugin folder $d/ missing from the bundle" >&2; exit 1; }
  done
fi

P="$APP/Contents/Info.plist"
# minimum macOS = the highest minimum of anything in the bundle (Qt, the
# Homebrew or tools/macos-deps.sh libraries, our own binaries); Finder then
# says "needs macOS X" on an older Mac instead of the app failing to start
minos="$(find "$APP" -type f | while IFS= read -r f; do
           file -b "$f" | grep -q Mach-O || continue
           otool -l "$f" | awk '/LC_BUILD_VERSION/{b=1} b&&/minos/{print $2; b=0}
                               /LC_VERSION_MIN_MACOSX/{v=1} v&&/version/{print $2; v=0}'
         done | sort -V | tail -1)"
if [ -n "$minos" ]; then
  /usr/libexec/PlistBuddy -c "Delete :LSMinimumSystemVersion" "$P" 2>/dev/null || true
  /usr/libexec/PlistBuddy -c "Add :LSMinimumSystemVersion string $minos" "$P"
  echo "minimum macOS: $minos"
  if [ -n "${MIN_MACOS:-}" ] && [ "$(printf '%s\n%s\n' "$minos" "$MIN_MACOS" | sort -V | tail -1)" != "$MIN_MACOS" ]; then
    echo "bundle needs macOS $minos, more than MIN_MACOS=$MIN_MACOS; these raise it:" >&2
    find "$APP" -type f | while IFS= read -r f; do
      file -b "$f" | grep -q Mach-O || continue
      m="$(otool -l "$f" | awk '/LC_BUILD_VERSION/{b=1} b&&/minos/{print $2; exit}')"
      [ -n "$m" ] && [ "$(printf '%s\n%s\n' "$m" "$MIN_MACOS" | sort -V | tail -1)" != "$MIN_MACOS" ] && echo "  $m  $f" >&2
    done
    exit 1
  fi
fi
/usr/libexec/PlistBuddy -c "Set :CFBundleName JTDX-VU" "$P"
/usr/libexec/PlistBuddy -c "Delete :CFBundleDisplayName" "$P" 2>/dev/null || true
/usr/libexec/PlistBuddy -c "Add :CFBundleDisplayName string JTDX-VU" "$P"

codesign --force --deep -s - "$APP"
codesign --verify --deep --strict "$APP"
rm -rf "${BUILD:?}/dist"
echo "OK: $APP ($(du -sh "$APP" | cut -f1))"
