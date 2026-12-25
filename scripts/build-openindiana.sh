#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
if [ "$(uname -s)" != SunOS ]; then
    echo "Run this script inside the OpenIndiana guest." >&2
    exit 1
fi
if [ "$(id -u)" = 0 ]; then
    echo "Build and run the tests as your regular desktop account." >&2
    exit 1
fi
sh scripts/probe.sh
. ./scripts/qt-env.sh
for tool in g++ gmake cmake ctest; do
    if ! command -v "$tool" >/dev/null; then echo "Missing $tool" >&2; exit 1; fi
done
cmake -S . -B build-oi -G "Unix Makefiles" \
  -DCMAKE_CXX_COMPILER="$(command -v g++)" \
  -DCMAKE_MAKE_PROGRAM="$(command -v gmake)" \
  -DOICC_TEST_PLATFORM="${OICC_TEST_PLATFORM:-offscreen}" \
  -DCMAKE_CXX_FLAGS=-m64 -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build build-oi --parallel 2
(cd build-oi && ctest --output-on-failure)
cmake --install build-oi
echo "Start with $HOME/.local/bin/oicc"
