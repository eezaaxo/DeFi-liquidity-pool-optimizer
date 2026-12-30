#!/usr/bin/env bash
# Runs all C++ tests, then the Java/JNI test (if the library was built).
set -e
cd "$(dirname "$0")"
mkdir -p build
for t in segment_tree heap graph engine; do
  g++ -std=c++17 -O2 -Wall -Wextra -o build/test_$t backend/tests/test_$t.cpp backend/engine.cpp
  ./build/test_$t
done
if [ -f build/libdefi_engine.so ] || [ -f build/libdefi_engine.dylib ]; then
  javac -d build/classes frontend/src/defi/*.java frontend/test/defi/BridgeSmokeTest.java
  java -Djava.library.path=build -cp build/classes defi.BridgeSmokeTest
else
  echo "(Java/JNI test skipped: run ./build.sh first)"
fi
