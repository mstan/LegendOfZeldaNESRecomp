#!/usr/bin/env bash
# Title policy only; platform orchestration belongs to the pinned engine.
set -euo pipefail
REPO="$(cd "$(dirname "$0")/.." && pwd)"
NES_ENGINE="${NESRECOMP_ROOT:-$REPO/nesrecomp}"
APP_NAME="ZeldaNES"
CMAKE_TARGET="LegendOfZeldaNESRecomp"
ROM_EXTS="nes"                             # AppRun auto-finds *.nes next to the AppImage
EXTRA_ARGS=""
REGEN_CMD=""                               # generated C is produced in the build tree at configure
PREBUILD_CMD=""
POSTBUILD_CMD=""
# prod/debug -> engine cmake flags (debug adds the window's developer surface).
PROD_CMAKE_FLAGS=()
DEBUG_CMAKE_FLAGS=( -DNESRECOMP_DEV_UI=ON )
nes_platform_configure() {
    [ -f "${NESRECOMP_ROM:-}" ] || { echo 'Supply the USA PRG0 image with --rom PATH.' >&2; exit 2; }
}
source "$NES_ENGINE/tools/build_cycle_linux.sh" "$@"
