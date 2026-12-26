#!/bin/bash
# Builds docs/ (the site GitHub Pages serves) from the Brogue sources. Needs Emscripten (emcc) and Python 3.
set -e
cd "$(dirname "$0")/.."
OUT=${OUT:-docs}; OBJ=${OBJ:-web/obj}; mkdir -p $OUT $OBJ
OBJ=$OBJ python3 - <<'P'
d=open('bin/assets/tiles.bin','rb').read()
open(__import__("os").environ["OBJ"]+"/tiles-bin.inc","w").write(','.join(str(b-256 if b>127 else b) for b in d))
P
CF="$EXTRA -O2 -std=gnu99 -DBROGUE_WASM -DDATADIR=. -DBROGUE_EXTRA_VERSION=\"\" -Isrc/brogue -Isrc/platform -Isrc/variants -I$OBJ -Wno-everything -Dmain=brogueMain"
for f in src/brogue/*.c src/variants/*.c src/platform/{main,platformdependent,null-platform,wasm-platform,wasm-tiles}.c external/cJSON/cJSON.c; do
  o=$OBJ/$(basename $f .c).o
  [ $o -nt $f ] || echo "$f $o"
done | xargs -r -P "$(nproc)" -L1 bash -c 'emcc '"$(printf '%q ' $CF)"' -c $0 -o $1'
emcc -O2 $LINKFLAGS $OBJ/*.o -o $OUT/brogue.js \
  -s ASYNCIFY=1 -s ASYNCIFY_STACK_SIZE=262144 -s ASYNCIFY_IMPORTS='["hostWait"]' \
  -s TOTAL_STACK=8388608 -s INITIAL_MEMORY=67108864 -s ALLOW_MEMORY_GROWTH=1 \
  -s MODULARIZE=1 -s EXPORT_NAME=createBrogue -s ENVIRONMENT=web,node -s INVOKE_RUN=0 \
  -s EXPORTED_FUNCTIONS=_main,_malloc,_free -s EXPORTED_RUNTIME_METHODS=FS,callMain,HEAPU8,HEAP32,UTF8ToString \
  -s FORCE_FILESYSTEM=1
cp web/index.html web/game.js web/view.js web/title.js web/sidebar.js web/sheet.js web/avatar.js web/fx.js web/sound.js web/music.js web/controls.js web/sw.js web/manifest.webmanifest web/icon-*.png bin/assets/tiles.png LICENSE.txt $OUT/
mkdir -p $OUT/doll; cp web/doll/*.webp $OUT/doll/
mkdir -p $OUT/music; cp web/music/*.mp3 $OUT/music/
mkdir -p $OUT/title; cp web/title/*.webp $OUT/title/
sed -i "s/RULES_NUMBER/$(cat web/rules)/" $OUT/game.js
touch $OUT/.nojekyll
# Every build gets its own version stamp, made from the contents, so a browser never mixes two builds.
VERSION=$(cat $OUT/{brogue.js,brogue.wasm,game.js,view.js,title.js,sidebar.js,sheet.js,avatar.js,fx.js,sound.js,music.js,controls.js,index.html,sw.js,tiles.png,doll/*,title/*,music/*} | sha256sum | cut -c1-10)
sed -i "s/@VERSION@/$VERSION/g" $OUT/index.html $OUT/sw.js $OUT/avatar.js $OUT/title.js
ls -la $OUT
