#!/bin/sh
# Builds and runs the Core tests on Linux: Core/run_tests.sh [part of a test's name ...]
# CXX=clang++ takes another compiler (without the sanitizers, which need a runtime Ubuntu's clang does not bring along).
# The build folder is build/core-<compiler> (git ignores build/).
set -e
cd "$(dirname "$0")/.."
CXX=${CXX:-g++}
DIR="build/core-$(basename "$CXX")"
case "$CXX" in *clang*) SAN=OFF ;; *) SAN=ON ;; esac
if [ ! -f "$DIR/build.ninja" ]; then cmake -S Core -B "$DIR" -G Ninja -DCMAKE_CXX_COMPILER="$CXX" -DBL_SANITIZE=$SAN > /dev/null; fi
if ! cmake --build "$DIR" > "$DIR/build.log" 2>&1; then grep -v '^\[' "$DIR/build.log"; echo "the build failed"; exit 1; fi
exec "$DIR/core_tests" "$@"
