#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
project=english
if [ -d encd/client ]; then project=encd; fi
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
g++ -std=c++17 -O2 -Wall -Wextra -Idesktop/sdk/include "$project"/client/src/speech/lesson.cpp "$project"/client/src/speech/speech.cpp "$project"/client/src/speech/basic.cpp \
    "$project"/tests/core.cpp -Ldesktop/sdk/linux -lsherpa-onnx-c-api -lonnxruntime -ldl \
    -Wl,-rpath,"$PWD/desktop/sdk/linux" -o "$out/check"
mkdir -p "$out/materials/en"
cp "$project"/materials/en/1.example.txt "$out/materials/en/1.txt"
printf '%s\n' 'Good morning!|Anna|66|001.mp3' 'Good morning!|Anna|66' 'Good morning!|Anna' 'Good morning!' 'A good day.' > "$out/materials/en/3.txt"
UNIT_TEST_MATERIALS="$out/materials" "$out/check" "$@"
g++ -std=c++11 -Wall -Wextra "$project"/tests/rejoin.cpp -o "$out/rejoin"
"$out/rejoin"
