#!/bin/bash
set -eu
target=$1
make -s build/branding.inc
dir=build/cross
out=$dir/$target
mkdir -p "$out"
ym=build/segagenesisrecomp-master/runner/external/ymfm/src
if [[ $target = android ]]; then
  tc=$dir/android-ndk-r27c/toolchains/llvm/prebuilt/linux-x86_64
  cc=$tc/bin/aarch64-linux-android28-clang
  cxx=$cc++
  qt=$dir/6.6.3/android_arm64_v8a
  inc=$qt/include
  flags=(-Iports/android -fPIC)
  link=(-shared -Wl,--no-undefined -Wl,-z,max-page-size=16384 -L$qt/lib -lQt6Widgets_arm64-v8a -lQt6Gui_arm64-v8a -lQt6Core_arm64-v8a -laaudio -lz -llog -landroid -o "$out/libbluespheres_arm64-v8a.so")
else
  cc=$dir/usr/bin/x86_64-w64-mingw32-gcc
  cxx=$dir/usr/bin/x86_64-w64-mingw32-g++
  qt=$dir/ucrt64
  inc=$qt/include/qt6
  flags=(-DSDL_MAIN_HANDLED -DNOMINMAX -I$qt/include/SDL2 -idirafter $qt/include)
  "$dir/usr/bin/x86_64-w64-mingw32-windres" --preprocessor=cat ports/star.rc -O coff -o "$out/star.o"
  link=("$out/star.o" -mwindows -L$qt/lib -lQt6Widgets -lQt6Gui -lQt6Core -lSDL2 -larchive -o "$out/BlueSpheres.exe")
fi
flags+=(-DNATIVE_TEST -Ibuild/z80-recomp-core-HEAD/include -Ibuild/sega-psg-core-HEAD/include -I$ym -Inative -Iprototype/src -I$inc -I$inc/QtCore -I$inc/QtGui -I$inc/QtWidgets)
objs=()
for src in prototype/src/{main,files,stage,cartridge,view,player,game}.cpp native/{host,sound,graphics,title,test}.cpp build/lifted.cpp build/sound/z80_*.c build/sega-psg-core-HEAD/src/*.c $ym/ymfm_{opn,adpcm,ssg}.cpp; do
 obj=$out/${src##*/}.o
 objs+=("$obj")
 if [[ $obj -nt $src && $obj -nt $0 && ( $src != prototype/src/main.cpp || $obj -nt build/branding.inc ) ]] && ! find native prototype/src ports/android -name '*.h' -newer "$obj" |grep -q .;then continue;fi
 if [[ $src = *.cpp ]];then cmd=("$cxx" -std=c++20 -O2);else cmd=("$cc" -O1);fi
 "${cmd[@]}" "${flags[@]}" -c "$src" -o "$obj" &
 if (( $(jobs -pr|wc -l)>=4 ));then wait -n;fi
done
wait
"$cxx" -s "${objs[@]}" "${link[@]}"
