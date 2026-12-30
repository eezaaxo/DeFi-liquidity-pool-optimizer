#!/usr/bin/env bash
# Builds the C++ library (JNI) and the Java classes. Works on Linux and macOS.
set -e
cd "$(dirname "$0")"

if [ -z "$JAVA_HOME" ]; then
  JAVA_HOME="$(dirname "$(dirname "$(readlink -f "$(which javac)")")")"
fi
echo "Using JAVA_HOME=$JAVA_HOME"

mkdir -p build/classes
if [ "$(uname -s)" = "Darwin" ]; then
  INC="-I$JAVA_HOME/include -I$JAVA_HOME/include/darwin"; EXT=dylib
else
  INC="-I$JAVA_HOME/include -I$JAVA_HOME/include/linux"; EXT=so
fi

echo "Compiling C++ library..."
g++ -std=c++17 -O2 -fPIC -shared $INC backend/engine.cpp backend/jni_bridge.cpp -o build/libdefi_engine.$EXT

echo "Compiling Java..."
javac -d build/classes frontend/src/defi/*.java

echo "Build finished. Start the program with ./run.sh"
