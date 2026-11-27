#!/bin/sh
# Build FM1_GTA Network Build (fm1-base + own Wi-Fi stack + MODE JANK multiplayer)
#   ./build.sh         Build real FM-1 firmware (.fwsc)
#   ./build.sh --host  Build host simulator
set -e
cd "$(dirname "$0")"
if [ -z "${JIELI_TOOLCHAIN:-}" ] && [ -x "$HOME/.jieli/toolchain/pi32v2/bin/clang" ]; then
  export JIELI_TOOLCHAIN="$HOME/.jieli/toolchain"
fi
exec python3 base/tools/build.py app "$@"
