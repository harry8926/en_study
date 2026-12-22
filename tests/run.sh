#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
g++ -std=c++17 -O2 -Wall -Wextra -Idesktop/sdk/include english/client/src/speech/lesson.cpp english/client/src/speech/speech.cpp english/client/src/speech/basic.cpp \
    english/tests/core.cpp -Ldesktop/sdk/linux -lsherpa-onnx-c-api -lonnxruntime -ldl \
    -Wl,-rpath,"$PWD/desktop/sdk/linux" -o "$out/check"
mkdir -p "$out/materials/en"
cp english/materials/en/1.example.txt "$out/materials/en/1.txt"
printf '%s\n' 'Good morning!|Anna|66|001.mp3' 'Good morning!|Anna|66' 'Good morning!|Anna' 'Good morning!' 'A good day.' > "$out/materials/en/3.txt"
UNIT_TEST_MATERIALS="$out/materials" "$out/check" "$@"
g++ -std=c++11 -Wall -Wextra english/tests/rejoin.cpp -o "$out/rejoin"
"$out/rejoin"
