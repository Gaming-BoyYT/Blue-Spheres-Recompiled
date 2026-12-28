#!/bin/bash
set -eu
z=build/z80-recomp-core-HEAD
e=build/segagenesisrecomp-master
mkdir -p build/sound
gcc -O2 -I"$z/include" "$z"/src/z80_{decoder,codegen}.c "$e/tools/z80/z80_recompile.c" -o build/sound/compiler
g++ -std=c++20 -fPIC -Iprototype/src tools/driver.cpp prototype/src/{stage,files}.cpp $(pkg-config --libs --cflags Qt6Core libarchive) -o build/sound/extract
build/sound/extract "$1" >build/sound/ram.bin
build/sound/compiler build/sound build/sound/ram.bin
cd build/sound
printf '%s\n' z80_*.c | xargs -P4 -n1 gcc -O0 -fPIC -I../../"$z/include" -c
ym=../../"$e/runner/external/ymfm/src"
g++ -O2 -std=c++17 -fPIC -c "$ym"/ymfm_{opn,adpcm,ssg}.cpp
ar rcs driver.a z80_*.o ymfm_*.o
