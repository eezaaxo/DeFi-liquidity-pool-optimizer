#!/usr/bin/env bash
cd "$(dirname "$0")"
java -Djava.library.path=build -cp build/classes defi.Main
