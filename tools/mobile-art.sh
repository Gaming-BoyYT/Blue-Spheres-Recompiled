#!/bin/bash
set -eu
g++ -fPIC -std=c++20 -DNATIVE_TEST -Inative -Iprototype/src tools/mobile_art.cpp build/linux/native/{title,graphics}.o build/linux/prototype/src/{files,stage}.o $(pkg-config --cflags --libs Qt6Gui libarchive) -o build/mobile-art
build/mobile-art
xxd -i build/insert.dat >build/mobile.inc
xxd -i build/buttons.png >>build/mobile.inc
if [[ ${1:-} == --generate-only ]]; then exit 0; fi
g++ -fPIC -std=c++20 -DNATIVE_TEST -Inative -Iports/android -Iprototype/src tools/mobile_check.cpp build/linux/native/{title,graphics}.o build/linux/prototype/src/{files,stage}.o $(pkg-config --cflags --libs Qt6Gui libarchive) -o build/mobile-check
build/mobile-check
