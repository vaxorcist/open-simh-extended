# open-simh-extended/tools/yndriver_v47/mktape37.py  v1 (2026-12-31)
# Writes the ANSI-labelled SIMH tape YOV37 with the KMS11-X.25 files for VMS V3.7.
# VMS V3 allows file names of 9 letters and digits, so DEC's files get new names.
# Usage: python3 -I mktape37.py out.tap yodriver37 x25.tsk yotest37 yo$result.dat
#   yodriver37   YODRIVER.EXE made by ynport.py with the target 3.7
#   x25.tsk      firmware X25.TSK of the kit
#   yotest37     test program made by yotest37.py
#   yo$result.dat  expected output of DEC's test, as extracted (with record lengths)
import os, struct, sys
out, drv, fw, tst, res = sys.argv[1:6]; o = []
here = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'vms37')
def rec(b): o.append(struct.pack('<I', len(b)) + b + b'\0' * (len(b) & 1) + struct.pack('<I', len(b)))
def mark(): o.append(bytes(4))
def label(s): assert len(s) <= 80, s; rec(s.encode().ljust(80))
seq = 0
def add(name, recs=None, data=None):
    """One tape file: records of variable length (D), or 512-byte records (F)."""
    global seq; seq += 1; BL = 2048
    if recs is not None:
        fmt, rl, blk, cur = 'D', 255, [], b''
        for r in recs:
            r = b'%04d' % (len(r) + 4) + r
            if len(cur) + len(r) > BL: blk.append(cur.ljust(BL, b'^')); cur = b''
            cur += r
        blk.append(cur.ljust(BL, b'^'))
    else:
        fmt, rl = 'F', 512; data += bytes(-len(data) % 512)
        blk = [data[i:i+BL] for i in range(0, len(data), BL)]
    h = f'{name:<17}YOV37 {1:04d}{seq:04d}{1:04d}00 84365 99365 '; h2 = f'{fmt}{BL:05d}{rl:05d}' + ' ' * 21 + (' ' if recs is not None else 'M') + ' ' * 13 + '00'
    label('HDR1' + h + '000000' + 'DECFILE11B'.ljust(13)); label('HDR2' + h2); mark()
    for b in blk: rec(b)
    mark(); label('EOF1' + h + f'{len(blk):06d}' + 'DECFILE11B'.ljust(13)); label('EOF2' + h2); mark()
def text(n): return open(os.path.join(here, n), 'rb').read().splitlines()
def var(fn):
    """Records of an extracted variable-length file."""
    d = open(fn, 'rb').read(); p = 0; r = []
    while p + 2 <= len(d):
        n, = struct.unpack_from('<H', d, p)
        if n == 0xFFFF: p = (p + 511) & ~511; continue
        r.append(d[p+2:p+2+n]); p += 2 + n + (n & 1)
    return r
label('VOL1YOV37 ' + ' ' * 27 + ' ' * 14 + ' ' * 28 + '3')
add('YOINSTAL.COM', recs=text('YOINSTAL.COM'))
add('YODRIVER.EXE', data=open(drv, 'rb').read()); add('X25.TSK', data=open(fw, 'rb').read())
add('YOSTART.COM', recs=text('YOSTART.COM')); add('YOIVP.COM', recs=text('YOIVP.COM'))
add('YOTEST.EXE', data=open(tst, 'rb').read()); add('YORESULT.DAT', recs=var(res)); add('YOCMDS.DAT', recs=text('YOCMDS.DAT'))
mark(); open(out, 'wb').write(b''.join(o)); print(seq, 'files')
