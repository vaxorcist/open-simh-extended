# open-simh-extended/tools/yndriver_v47/mktape37.py  v2 (2026-12-31; v2: YNDRIVER, too)
# Writes the ANSI-labelled SIMH tape YOV37 or YNV37 with the KMS11-X.25 or KMS11-HDLC files for
# VMS V3.7.  The driver decides which; the procedures in vms37 are those of YODRIVER, and
# for YNDRIVER the names in them are changed here (its test has its own command file YNCMDS.DAT).
# VMS V3 allows file names of 9 letters and digits, so DEC's files get new names.
# Usage: python3 -I mktape37.py out.tap driver37 firmware test37 result.dat
#   driver37     YODRIVER.EXE or YNDRIVER.EXE made by ynport.py with the target 3.7
#   firmware     X25.TSK (YO) or KMUX.TSK (YN) of the kit
#   test37       test program made by yotest37.py
#   result.dat   YO$RESULT.DAT or YN$RESULT.DAT: expected output of DEC's test, as extracted (with record lengths)
import os, re, struct, sys
out, drv, fw, tst, res = sys.argv[1:6]; o = []
here = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'vms37')
def rec(b): o.append(struct.pack('<I', len(b)) + b + b'\0' * (len(b) & 1) + struct.pack('<I', len(b)))
def mark(): o.append(bytes(4))
def label(s): assert len(s) <= 80, s; rec(s.encode().ljust(80))
Y = 'YN' if b'YNDRIVER' in open(drv, 'rb').read(2048) else 'YO'; FW = 'KMUX.TSK' if Y == 'YN' else 'X25.TSK'; VOL = Y + 'V37'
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
    h = f'{name:<17}{VOL} {1:04d}{seq:04d}{1:04d}00 84365 99365 '; h2 = f'{fmt}{BL:05d}{rl:05d}' + ' ' * 21 + (' ' if recs is not None else 'M') + ' ' * 13 + '00'
    label('HDR1' + h + '000000' + 'DECFILE11B'.ljust(13)); label('HDR2' + h2); mark()
    for b in blk: rec(b)
    mark(); label('EOF1' + h + f'{len(blk):06d}' + 'DECFILE11B'.ljust(13)); label('EOF2' + h2); mark()
def text(n):
    """Lines of a procedure; for YNDRIVER with its names."""
    t = open(os.path.join(here, n), 'rb').read()
    if Y == 'YN' and n.endswith('.COM'):
        for a, b in ((b'YODRIVER', b'YNDRIVER'), (b'KMS11-X.25', b'KMS11-HDLC'), (b'X.25 Link Level', b'HDLC Frame Level'), (b'YO$', b'YN$'),
                     (b'YOV37', b'YNV37'), (b'X25.TSK', b'KMUX.TSK')): t = t.replace(a, b)
        t = re.sub(rb'\bYO(?=[A-Z_])', b'YN', t)
    return t.splitlines()
def var(fn):
    """Records of an extracted variable-length file."""
    d = open(fn, 'rb').read(); p = 0; r = []
    while p + 2 <= len(d):
        n, = struct.unpack_from('<H', d, p)
        if n == 0xFFFF: p = (p + 511) & ~511; continue
        r.append(d[p+2:p+2+n]); p += 2 + n + (n & 1)
    return r
label('VOL1' + VOL + ' ' + ' ' * 27 + ' ' * 14 + ' ' * 28 + '3')
def com(n): add(Y + n + '.COM', recs=text('YO' + n + '.COM'))
com('INSTAL'); add(Y + 'DRIVER.EXE', data=open(drv, 'rb').read()); add(FW, data=open(fw, 'rb').read())
com('START'); com('IVP')
add(Y + 'TEST.EXE', data=open(tst, 'rb').read()); add(Y + 'RESULT.DAT', recs=var(res)); add(Y + 'CMDS.DAT', recs=text(Y + 'CMDS.DAT'))
mark(); open(out, 'wb').write(b''.join(o)); print(seq, 'files')
