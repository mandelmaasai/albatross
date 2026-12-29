#!/bin/sh
# Build and start the Albatross interface. Use "./run.sh test" to run the tests.
set -e

root=$(cd "$(dirname "$0")" && pwd)
build=${BUILD_DIR:-$root/build}

if [ "$(uname -s)" = "Darwin" ] && [ "$(sysctl -n hw.optional.arm64 2>/dev/null)" = "1" ]; then
    # Apple Silicon. An Intel CMake or a Rosetta shell may be in use, and those
    # cannot go through Apple's compiler shortcuts in /usr/bin, so name the tools.
    tool() { arch -arm64 xcrun --find "$1"; }
    cmake -S "$root/shell" -B "$build" \
        -DCMAKE_PREFIX_PATH=/opt/homebrew \
        -DCMAKE_OSX_ARCHITECTURES=arm64 \
        -DCMAKE_OSX_SYSROOT="$(arch -arm64 xcrun --show-sdk-path)" \
        -DCMAKE_CXX_COMPILER="$(tool clang++)" \
        -DCMAKE_MAKE_PROGRAM="$(tool make)"
else
    cmake -S "$root/shell" -B "$build"
fi
cmake --build "$build" --parallel 8

if [ "$1" = "test" ]; then
    ctest --test-dir "$build" --output-on-failure --parallel 4
else
    if [ "$(uname -s)" = "Darwin" ]; then
        export ALBATROSS_VOLUME="$root/distro/volume-mac.sh"
    fi
    exec "$build/albatross"
fi
