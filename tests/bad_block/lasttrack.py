# open-simh-extended/tests/bad_block/lasttrack.py  v1, 2026-12-25
# Known issue 249: attaches a new image of every disk type with a DEC
# standard 144 bad block table and checks the last track: every sector holds
# the same empty table (pack id, two zero words, all ones), the sector before
# the track is untouched, the image has its nominal size.
# Usage: python3 lasttrack.py <BIN directory>   (vax780 pdp11 vax730 vax8600)
# Writes t.ini and d.img (up to 516 MB) into the current directory.
import os, subprocess, sys

BIN = os.path.abspath(sys.argv[1]) + '/'
bad = 0

def go(sim, cmds, spt, ss, blocks):
    """sim: simulator, cmds: SIMH commands, spt: sectors per track,
    ss: bytes per sector, blocks: sectors of the whole disk"""
    global bad
    if os.path.exists('d.img'):
        os.remove('d.img')
    with open('t.ini', 'w') as f:
        f.write('\n'.join(cmds) + '\nexit\n')
    subprocess.run([BIN + sim, 't.ini'], capture_output=True, timeout=120)
    with open('d.img', 'rb') as f:
        size = f.seek(0, 2)
        f.seek((blocks - spt - 1) * ss)
        before = f.read(ss)                     # the sector before the track
        track = [f.read(ss) for i in range(spt)]
    ok = sum(1 for x in track
             if len(x) == ss and x[4:8] == b'\0' * 4 and set(x[8:]) == {255} and not x[3] & 0x80)
    good = (ok == spt and size == blocks * ss and not any(before) and
            len({x[:4] for x in track}) == 1)
    bad += not good
    print('%-4s %-8s %-40s %2d of %2d sectors valid' % ('ok' if good else 'BAD', sim, '; '.join(cmds[-2:]), ok, spt))

T = [('hk0', 'rk06', 22, 512, 27126),   ('hk0', 'rk07', 22, 512, 53790),
     ('rl0', 'rl01', 40, 256, 20480),   ('rl0', 'rl02', 40, 256, 40960),
     ('rp0', 'rm03', 32, 512, 131680),  ('rp0', 'rm80', 31, 512, 242606),
     ('rp0', 'rm05', 32, 512, 500384),  ('rp0', 'rp07', 50, 512, 1008000)]
for u, t, spt, ss, n in T:
    go('vax780', ['set %s %s' % (u, t), 'attach %s d.img' % u], spt, ss, n)
for u, t, spt, ss, n in T[:5]:
    go('pdp11', ['set %s enabled' % u[:2], 'set %s %s' % (u, t), 'attach %s d.img' % u], spt, ss, n)
go('vax730', ['set rb1 rb02', 'attach rb1 d.img'], 40, 256, 40960)
go('vax730', ['set rb0 rb80', 'attach rb0 d.img'], 31, 512, 242606)
go('vax8600', ['attach cs d.img'], 40, 256, 40960)
os.remove('d.img')
print('PASS' if not bad else 'FAIL: %d disk types' % bad)
sys.exit(bad != 0)
