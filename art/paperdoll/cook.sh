cd /home/claude/doll
for k in 5 4; do v/bin/python armors.py $k; done; for k in 0 1 2 3 4 5 6 7 8 9 10 11 12 13; do v/bin/python weapons.py $k; done
for k in -1 0 1 2 3 4 5; do v/bin/python data.py $k n; v/bin/python data.py $k m; done; echo DATA
for k in 0 1 2 3 4 5 6 7 8 9 10 11 12 13; do v/bin/python wlayer.py $k 720 1040 64 /home/claude/doll/f/w$k.png; done; echo WEAPONS
v/bin/python render2.py /home/claude/doll/f/wall.png 720 1040 64 gothic wall arm0
for k in 0 5 -1 1 2 3 4; do v/bin/python render2.py /home/claude/doll/f/a$k.png 720 1040 72 gothic full arm$k; echo FIG $k $(date +%T); done; echo ALLDONE
