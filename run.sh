#!/bin/sh
set -eu
cd "$(dirname "$0")"
for tool in g++ cmake; do
    command -v "$tool" >/dev/null || { echo "Missing $tool"; exit 1; }
done
. ./scripts/qt-env.sh
makeTool=gmake
if ! command -v gmake >/dev/null; then makeTool=make; fi
cmake -S . -B build -G "Unix Makefiles" -DCMAKE_CXX_COMPILER="$(command -v g++)" \
    -DCMAKE_MAKE_PROGRAM="$(command -v "$makeTool")" -DCMAKE_CXX_FLAGS=-m64 \
    -DOICC_TEST_PLATFORM="${OICC_TEST_PLATFORM:-offscreen}" -DCMAKE_BUILD_TYPE=Release
if [ "${1:-}" = test ]; then
    cmake --build build --parallel 2
    cd build
    exec ctest --output-on-failure
fi
cmake --build build --parallel 2 --target oicc
exec ./build/oicc
