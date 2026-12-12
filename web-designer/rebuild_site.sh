#!/usr/bin/env bash
# Build only the production designer, using an independently rebuilt Qt kit.
# Requires the pinned Emscripten environment and matching Qt host tools.
set -euo pipefail
if [[ $# != 5 && $# != 8 ]] || [[ $# == 8 && "$6" != "--archive" ]]; then
  echo "Usage: $0 qt-target-prefix host-qt-path build-directory site-directory review-directory [--archive project.tar.gz trusted-sha256]" >&2
  exit 2
fi
project="$(cd "$(dirname "$0")/.." && pwd)"
prefix="$(realpath "$1")"
host="$(realpath "$2")"
build="$(realpath -m "$3")"
site="$(realpath -m "$4")"
review="$(realpath -m "$5")"
test -d "$host"
test -s "$prefix/lib/libQt6Widgets.a"
test -s "$prefix/lib/libQt6Svg.a"
test ! -e "$build"
test ! -e "$site"
test -d "$review"
emcc --version | grep -F 'bc569045b14c3fa7b960734ed2c50da7b20adea4'
if [[ $# == 8 ]]; then
  # Reconstruct from the verified tarball, never from a mutable extracted tree.
  source_dir="$build.source"
  sha="$(python3 "$project/web-designer/extract_project_source.py" "$7" "$8" "$source_dir")"
  project="$source_dir/Lards-Speedometer"
else
  sha="$(git -C "$project" rev-parse HEAD)"
  test -z "$(git -C "$project" status --porcelain --untracked-files=no)"
fi
cmake -S "$project" -B "$build" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$prefix/lib/cmake/Qt6/qt.toolchain.cmake" \
  -DQT_HOST_PATH="$host" -DQt6_DIR="$prefix/lib/cmake/Qt6" \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
  -DSPEEDO_BUILD_DESIGNER=ON -DSPEEDO_BUILD_MOD=OFF -DSPEEDO_WEB_TEST=OFF
cmake --build "$build" --parallel 2 --target speedo_designer
ninja -C "$build" -t commands speedo_designer > "$review/designer-build-commands.txt"
grep -F "$prefix/lib/libQt6Widgets.a" "$review/designer-build-commands.txt"
if [[ -n "${QT_ROOT_DIR:-}" && "$QT_ROOT_DIR" != "$prefix" ]]; then
  if grep -F -e "$QT_ROOT_DIR/lib/" -e "$QT_ROOT_DIR/plugins/" "$review/designer-build-commands.txt"; then
    echo "Unexpected prebuilt target Qt library or plugin" >&2
    exit 1
  fi
fi
# The packager reads project license files relative to its working directory.
(cd "$project" && python3 web-designer/package_site.py "$build" "$site" "$sha")
(cd "$site" && sha256sum -c SHA256SUMS.txt)
echo "Staged production designer. Dependency notice staging and distribution review still required."
