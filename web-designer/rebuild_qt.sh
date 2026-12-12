#!/usr/bin/env bash
# Build a new Qt target kit from identified upstream source. This does not
# claim byte-for-byte reproduction of the vendor kit and does not publish it.
set -euo pipefail
if [[ $# != 3 && $# != 4 ]]; then
  echo "Usage: $0 work-directory host-qt-path install-prefix [local-source-archive-directory]" >&2
  exit 2
fi
work="$(realpath -m "$1")"
host="$(realpath "$2")"
prefix="$(realpath -m "$3")"
test -d "$host"
test ! -e "$prefix"
test ! -e "$work"
archives=""
if [[ $# == 4 ]]; then
  archives="$(realpath "$4")"
  test -d "$archives"
fi
mkdir -p "$work/review"
emcc --version | tee "$work/review/emscripten.txt"
grep -F 'bc569045b14c3fa7b960734ed2c50da7b20adea4' "$work/review/emscripten.txt"
for spec in \
  'qtbase cd837bb9fd631e20439a04eaa0c2f252f19ad92fdf5adf10229d0fbc2fab2d53' \
  'qtsvg 6a7157a9a0556a129ae6582c7fbe57a0d6c0b83083cfcbd38d5d4a93b30c46e1'; do
  read -r module checksum <<< "$spec"
  name="$module-everywhere-src-6.12.1"
  if [[ -n "$archives" ]]; then
    test -f "$archives/$name.tar.xz"
    test ! -L "$archives/$name.tar.xz"
    cp -- "$archives/$name.tar.xz" "$work/$name.tar.xz"
  else
    curl --fail --location --retry 3 --proto '=https' \
      --output "$work/$name.tar.xz" \
      "https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/$name.tar.xz"
  fi
  (cd "$work" && echo "$checksum  $name.tar.xz" | sha256sum -c -)
  echo "$checksum  $name.tar.xz" >> "$work/review/SOURCE-SHA256SUMS.txt"
  tar -xJf "$work/$name.tar.xz" -C "$work"
done
mkdir -p "$work/base-build" "$work/svg-build"
cd "$work/base-build"
"$work/qtbase-everywhere-src-6.12.1/configure" \
  -opensource -confirm-license -release -static -platform wasm-emscripten \
  -qt-host-path "$host" -prefix "$prefix" \
  -no-feature-thread -nomake examples -nomake tests \
  -qt-zlib -qt-libpng -qt-libjpeg -qt-freetype -qt-harfbuzz -qt-pcre \
  -- -DQT_INSTALL_CONFIG_INFO_FILES=ON \
  2>&1 | tee "$work/review/qtbase-configure.log"
cmake --build . --parallel 2 2>&1 | tee "$work/review/qtbase-build.log"
cmake --install . 2>&1 | tee "$work/review/qtbase-install.log"
cd "$work/svg-build"
"$prefix/bin/qt-configure-module" "$work/qtsvg-everywhere-src-6.12.1" \
  -- -DQT_BUILD_TESTS=OFF -DQT_BUILD_EXAMPLES=OFF \
  2>&1 | tee "$work/review/qtsvg-configure.log"
cmake --build . --parallel 2 2>&1 | tee "$work/review/qtsvg-build.log"
cmake --install . 2>&1 | tee "$work/review/qtsvg-install.log"
test -s "$prefix/lib/libQt6Widgets.a"
test -s "$prefix/lib/libQt6Svg.a"
for module in base svg; do
  cp "$work/$module-build/CMakeCache.txt" "$work/review/$module-CMakeCache.txt"
done
echo "Source-built candidate; distribution and full interaction review still required."
