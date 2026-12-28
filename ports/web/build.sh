#!/bin/bash
set -eu
tools=build/webtools
export EM_CONFIG="$PWD/$tools/.emscripten"
em=$tools/install/emscripten
qt=$tools/6.6.3/wasm_singlethread
out=build/webobj
inc=$qt/include
ym=build/segagenesisrecomp-master/runner/external/ymfm/src
mkdir -p "$out" build/site
cp /usr/include/{zlib,zconf}.h "$out/"
objects=()
for src in prototype/src/{main,files,stage,cartridge,view,player,game}.cpp native/{host,sound,graphics,title}.cpp build/lifted.cpp build/sound/z80_*.c build/sega-psg-core-HEAD/src/*.c $ym/ymfm_{opn,adpcm,ssg}.cpp; do
 obj=$out/${src##*/}.o
 objects+=("$obj")
 if [[ $obj -nt $src && $obj -nt $0 ]] && ! find native prototype/src ports/{android,web} -name '*.h' -newer "$obj"|grep -q .;then continue;fi
 if [[ $src = *.cpp ]];then cmd=("$em/em++" -std=c++20 -fexceptions -O2);else cmd=("$em/emcc" -O1);fi
 "${cmd[@]}" -DZ_PREFIX -DQT_NO_DEBUG -DNATIVE_TEST -Iports/web -Iports/android -I$out -Ibuild/z80-recomp-core-HEAD/include -Ibuild/sega-psg-core-HEAD/include -I$ym -Inative -Iprototype/src -I$inc -I$inc/QtCore -I$inc/QtGui -I$inc/QtWidgets -c "$src" -o "$obj" &
 if (( $(jobs -pr|wc -l)>=4 ));then wait -n;fi
done
wait
"$em/em++" -O2 -fexceptions "${objects[@]}" $qt/lib/objects-Release/{Gui,Widgets,QWasmIntegrationPlugin}_resources_*/.rcc/*.o $qt/plugins/platforms/libqwasm.a $qt/lib/libQt6{Widgets,OpenGL,Gui,Core,Bundled*}.a --bind -sMAX_WEBGL_VERSION=2 -sFETCH=1 -sWASM_BIGINT=1 -sSTACK_SIZE=8MB -sINITIAL_MEMORY=64MB -sMODULARIZE=1 -sEXPORT_NAME=createQtAppInstance -sALLOW_MEMORY_GROWTH=1 -sEXPORTED_RUNTIME_METHODS=UTF16ToString,stringToUTF16,JSEvents,specialHTMLTargets,FS -sEXPORTED_FUNCTIONS=_main,_malloc,_free,_receive -o build/site/game.js
cp "$qt/plugins/platforms/qtloader.js" ports/web/index.html assets/star.png build/site/
