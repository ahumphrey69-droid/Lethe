cd /home/claude/title; mkdir -p o; P=/home/claude/doll/v/bin/python
A=$(seq -s, 0 15)
$P boat.py c 512 48 'o/bc%02d.png' $A >o/log 2>&1; $P boat.py l 512 48 'o/bl%02d.png' $A >>o/log 2>&1; echo BOAT $(date +%T)
$P letters.py c 2400 80 o/letters.png >>o/log 2>&1; $P letters.py n 2400 24 o/lettersn.exr >>o/log 2>&1; echo LETTERS $(date +%T)
$P front.py l 2048 56 o/top.png top >>o/log 2>&1; $P front.py l 2048 56 o/low.png low >>o/log 2>&1; echo FRONT $(date +%T)
$P cave.py l 2048 72 o/cavel.png >>o/log 2>&1; $P cave.py l 2048 4 o/cavel.exr z >>o/log 2>&1; echo CAVEL $(date +%T)
$P cave.py p 1200 72 o/cavep.png >>o/log 2>&1; $P cave.py p 1200 4 o/cavep.exr z >>o/log 2>&1; echo CAVEP $(date +%T); echo ALLDONE
