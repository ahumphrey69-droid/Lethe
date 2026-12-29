cd /home/claude/doll; export CLOAK=none
for k in -1 0 1 2 3 4 5 6 7 8 9 10 11; do v/bin/python data.py $k n; v/bin/python data.py $k m; done; echo DATA $(date +%T)
for k in 0 5 1 -1 2 3 4 6 7 8 9 10 11; do v/bin/python render2.py /home/claude/doll/f/a$k.png 720 1040 64 gothic full arm$k; echo FIG $k $(date +%T); done; echo ALLDONE
