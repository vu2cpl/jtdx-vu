#!/bin/bash
# Build libusb, fftw (single precision, threads) and Hamlib from source into
# PREFIX, for an older minimum macOS than the build machine runs.
#
#   MACOSX_DEPLOYMENT_TARGET=12.0 tools/macos-deps.sh ~/deps
#
# Why: Homebrew builds every library for the macOS it runs on, so a bundle
# made from Homebrew's hamlib / fftw / libusb only starts on that macOS (or
# newer). With Qt 6.8 LTS this gives an Intel build that runs on macOS 12
# Monterey. CI does not use it (Manoj, 25-12-2026: Qt 6.12 for Intel too,
# macOS 15 floor); it is kept in case an older Intel Mac needs a build. The gfortran runtime is linked
# statically instead (CMake option JTDXVU_STATIC_FORTRAN_RUNTIME).
#
# Versions and checksums are pinned to the Homebrew formulae of 25-12-2026.
# Needs: curl, shasum, make, pkg-config (pkgconf), clang (Xcode CLT).
set -euo pipefail

PREFIX="${1:?usage: $0 PREFIX}"
: "${MACOSX_DEPLOYMENT_TARGET:?set MACOSX_DEPLOYMENT_TARGET, e.g. 12.0}"
export MACOSX_DEPLOYMENT_TARGET
WORK="${WORK:-$(mktemp -d)}"
JOBS="$(sysctl -n hw.ncpu)"
mkdir -p "$PREFIX" "$WORK"
PREFIX="$(cd "$PREFIX" && pwd -P)"
export PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig"
export CFLAGS="-O2 -mmacosx-version-min=$MACOSX_DEPLOYMENT_TARGET"
export CXXFLAGS="$CFLAGS"
export LDFLAGS="-mmacosx-version-min=$MACOSX_DEPLOYMENT_TARGET"
export CC=clang CXX=clang++   # never Homebrew gcc for these

fetch () {  # url sha256 -> unpacked source dir on stdout
  local url="$1" sum="$2" f="$WORK/$(basename "$1")"
  [ -f "$f" ] || curl -fsSL -o "$f" "$url"
  echo "$sum  $f" | shasum -a 256 -c - >&2
  tar -xf "$f" -C "$WORK"
  local d; d="$(tar -tf "$f" | head -1)"; echo "$WORK/${d%%/*}"
}

# libusb (Hamlib's USB rigs and the FUNcube / SoftRock drivers)
d=$(fetch https://github.com/libusb/libusb/releases/download/v1.0.30/libusb-1.0.30.tar.bz2 \
          fea36f34f9156400209595e300840767ab1a385ede1dc7ee893015aea9c6dbaf)
( cd "$d" && ./configure --prefix="$PREFIX" --disable-static --disable-dependency-tracking > configure.log \
  && make -j"$JOBS" > make.log && make install > install.log )

# fftw, single precision with threads (what FindFFTW3 asks for), with its
# Fortran wrappers (sfftw_plan_dft_*_, used by lib/four2a.f90); they need no
# Fortran runtime (configure only asks gfortran for its name mangling)
simd="--enable-neon"; [ "$(uname -m)" = x86_64 ] && simd="--enable-sse2 --enable-avx --enable-avx2"
d=$(fetch https://fftw.org/fftw-3.3.11.tar.gz \
          5630c24cdeb33b131612f7eb4b1a9934234754f9f388ff8617458d0be6f239a1)
( cd "$d" && ./configure --prefix="$PREFIX" --enable-float --enable-threads --enable-shared --disable-static \
    --disable-dependency-tracking $simd > configure.log \
  && make -j"$JOBS" > make.log && make install > install.log )

# Hamlib (also gives rigctl / rigctld / rigctlcom, bundled as *-jtdx)
d=$(fetch https://github.com/Hamlib/Hamlib/releases/download/4.7.2/hamlib-4.7.2.tar.gz \
          ae1fcf2dbc80ea0786ea8f047b09399c3f7737d1930442f61a031708ed33e88f)
( cd "$d" && ./configure --prefix="$PREFIX" --disable-static --disable-dependency-tracking \
    --without-cxx-binding --without-readline --without-xml-support --without-indi > configure.log \
  && make -j"$JOBS" > make.log && make install > install.log )

# check: nothing here needs a newer macOS than asked for
bad=0
for f in "$PREFIX"/lib/*.dylib "$PREFIX"/bin/*; do
  [ -L "$f" ] && continue
  file -b "$f" | grep -q Mach-O || continue
  m="$(otool -l "$f" | awk '/LC_BUILD_VERSION/{b=1} b&&/minos/{print $2; exit}')"
  [ -z "$m" ] && m="$(otool -l "$f" | awk '/LC_VERSION_MIN_MACOSX/{b=1} b&&/version/{print $2; exit}')"
  if [ "$(printf '%s\n%s\n' "$m" "$MACOSX_DEPLOYMENT_TARGET" | sort -V | tail -1)" != "$MACOSX_DEPLOYMENT_TARGET" ]; then
    echo "$f needs macOS $m" >&2; bad=1
  fi
done
[ "$bad" = 0 ] || exit 1
echo "OK: libusb, fftw, hamlib in $PREFIX for macOS $MACOSX_DEPLOYMENT_TARGET+"
