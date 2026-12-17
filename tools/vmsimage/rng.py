# open-simh-extended/tools/vmsimage/rng.py  v1, 2026-12-17
# Prints the lines of a vaxdis.sh listing whose address lies in [START, END] (hex).
import sys
s, e = int(sys.argv[2], 16), int(sys.argv[3], 16)
for l in open(sys.argv[1]):
    try:
        a = int(l.split(':')[0], 16)
    except ValueError:
        continue
    if s <= a <= e:
        print(l.rstrip())
