#!/bin/bash
# Keeps an earlier build under docs/old/<its rules>, so that a run begun with it can finish as it began:  web/archive.sh <commit>
# The page itself (web/game.js) sends such a run there, and it comes back at the next title.
set -e
cd "$(dirname "$0")/.."
T=$(mktemp -d); git archive "$1" docs | tar x -C "$T"
R=$(sed -n "s/^const RULES = '\([0-9]*\)'.*/\1/p" "$T/docs/game.js"); D=docs/old/$R
rm -rf "$D"; mkdir -p "$D"; cp -r "$T/docs/." "$D/"; rm -rf "$D/sw.js" "$D/music" "$D/old" "$D/.nojekyll" "$T"
python3 - "$D" <<'P'
import sys
d=sys.argv[1]
def ed(f,a,b):
    s=open(d+'/'+f).read(); assert s.count(a)==1,(f,a); open(d+'/'+f,'w').write(s.replace(a,b))
ed('music.js',"'music/crossing-1.mp3'","'../../music/crossing-1.mp3'")
ed('game.js',"navigator.serviceWorker.register('sw.js').catch(() => {});","")
ed('game.js',"  const old = !choices.length && every[0];\n","  if (!choices.length) { location.replace('../../'); return; }      // nothing here to finish\n  const old = false;\n")
s=open(d+'/game.js').read()
s+="""
// This build is only here to finish what was begun with it.
let begun = false, since = 0;
setInterval(() => {
  if (game.inGame) begun = true;
  if (game.inGame || !begun || Sheet.open || !View.page || !document.body.classList.contains('titled')) { since = 0; return; }
  if (!since) since = performance.now(); else if (performance.now() - since > 2000) location.replace('../../');
}, 300);
"""
open(d+'/game.js','w').write(s)
P
echo "$D"; du -sh "$D"
