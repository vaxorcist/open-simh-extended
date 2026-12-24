# open-simh-extended/tools/ansitape.py  v1, 2026-12-24
# Writes text files onto an ANSI-labelled tape image in SIMH's .tap format,
# so that a VMS guest can copy them in without typing them:
#     $ MOUNT MUA0: label            (or MOUNT/OVERRIDE=IDENTIFICATION)
#     $ COPY MUA0:*.* []
#     $ DISMOUNT MUA0:
# Usage:  python3 -I ansitape.py OUT.tap LABEL FILE [FILE ...]
#   LABEL  volume label, up to 6 characters (A-Z, 0-9)
#   FILE   text files; each becomes one tape file named after its base
#          name (upper case, at most 17 characters), lines as records
#
# Layout (ANSI X3.27 level 3, as VMS reads it):
#   VOL1, then per file: HDR1 HDR2 * data blocks * EOF1 EOF2 *, then a
#   second tape mark (* = tape mark).  Records are variable length ('D'
#   format: each record starts with its length, 4 ASCII digits including
#   the 4), blocks of up to 2048 bytes padded with '^'; HDR2 carriage
#   control blank: implied (each record is a line).
# SIMH .tap: each block is a 4-byte little-endian length, the data (padded
# to an even length), the length again; a tape mark is a zero length.
import os, struct, sys, time

BLK = 2048                                  # block length
RECMAX = 512                                # longest record allowed

def tap_block(f, data):
    """one SIMH tape record"""
    n = len(data)
    f.write(struct.pack('<I', n) + data + (b'\0' if n & 1 else b'') + struct.pack('<I', n))

def tap_mark(f):
    f.write(struct.pack('<I', 0))

def field(s, n):
    """a left-justified label field of n characters"""
    s = s.encode('ascii')[:n]
    return s + b' ' * (n - len(s))

def julian():
    """creation date: blank, yy, ddd"""
    t = time.localtime()
    return ' %02d%03d' % (t.tm_year % 100, t.tm_yday)

def hdr1(kind, name, seq, blocks):
    """HDR1/EOF1: file identifier, file set, section 1, sequence, generation
    1 version 0, creation and expiration date, access blank, block count,
    implementation identifier"""
    s = (kind.encode() + field(name, 17) + field(LABEL, 6) + b'0001' +
         ('%04d' % seq).encode() + b'0001' + b'00' + julian().encode() +
         b' 00000' + b' ' + ('%06d' % blocks).encode() + field('DECFILE11A', 13) +
         b' ' * 7)
    assert len(s) == 80
    return s

def hdr2(kind):
    """HDR2/EOF2: record format D, block length, maximum record length,
    system part blank (implied carriage control), buffer offset 00"""
    s = (kind.encode() + b'D' + ('%05d' % BLK).encode() + ('%05d' % RECMAX).encode() +
         b' ' * 35 + b'00' + b' ' * 28)
    assert len(s) == 80
    return s

if len(sys.argv) < 4:
    sys.exit(__doc__ if __doc__ else 'usage: ansitape.py OUT.tap LABEL FILE...')
out, LABEL, files = sys.argv[1], sys.argv[2].upper()[:6], sys.argv[3:]
with open(out, 'wb') as f:
    vol1 = b'VOL1' + field(LABEL, 6) + b' ' + b' ' * 13 + field('DECFILE11A', 13) + \
           b' ' * 14 + b' ' * 28 + b'3'
    assert len(vol1) == 80
    tap_block(f, vol1)
    for seq, path in enumerate(files, 1):
        name = os.path.basename(path).upper()
        blocks, cur = [], b''
        for line in open(path, 'rb').read().decode('latin-1').splitlines():
            rec = line.encode('latin-1')
            if len(rec) > RECMAX - 4:
                sys.exit('%s: a line longer than %d characters' % (path, RECMAX - 4))
            rec = ('%04d' % (len(rec) + 4)).encode() + rec
            if len(cur) + len(rec) > BLK:           # a record is not split
                blocks.append(cur + b'^' * (BLK - len(cur)))
                cur = b''
            cur += rec
        if cur:
            blocks.append(cur + b'^' * (BLK - len(cur)))
        tap_block(f, hdr1('HDR1', name, seq, 0))
        tap_block(f, hdr2('HDR2'))
        tap_mark(f)
        for b in blocks:
            tap_block(f, b)
        tap_mark(f)
        tap_block(f, hdr1('EOF1', name, seq, len(blocks)))
        tap_block(f, hdr2('EOF2'))
        tap_mark(f)
    tap_mark(f)                                     # end of the volume
print('%s: volume %s, %d file(s)' % (out, LABEL, len(files)))
