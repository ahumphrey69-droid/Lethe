cd /home/claude/doll; while ! grep -q ALLDONE cooknc.log; do sleep 5; done
for k in 6 2 1 0 3 4 5; do for l in b f; do v/bin/python cloaks.py $k $l /home/claude/doll/f/k$k$l.png 720 1040 48; done; echo CLOAK $k $(date +%T); done; echo CDONE
