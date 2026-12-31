# open-simh-extended/tools/yndriver_v47/ynfix55.py  v2 (2026-12-31; v2: YODRIVER, too)
# Corrects the errors in DEC's KMS11 drivers YNDRIVER.EXE (KMS11-HDLC V2.0) and
# YODRIVER.EXE (KMS11-X.25 V2.0) for VMS V5; they stay VMS V5 drivers.  Contains
# no DEC code.  The errors are described in docs/YNDRIVER_V47_backport.md, section
# 2, and docs/YODRIVER_V47_backport.md, section 2.
# Usage: python3 -I ynfix55.py <YNDRIVER.EXE or YODRIVER.EXE V2.0, unpatched> <output>
import struct, sys
d = bytearray(open(sys.argv[1], 'rb').read())
HDR = 512                                     # the image section follows one block of header
NAME = bytes(d[HDR+0x25:HDR+0x2D]); SIZE = {b'YNDRIVER': 0x2D80, b'YODRIVER': 0x2F0C}.get(NAME)
assert struct.unpack_from('<H', d, HDR+8)[0] == SIZE, 'not YNDRIVER or YODRIVER V2.0, or already patched'
YN = NAME == b'YNDRIVER'
L = lambda x: struct.pack('<I', x & 0xFFFFFFFF)
ABORTIO, CREDIT = 0x80002138, 0x800033B8      # fixed entry points of VMS V5: EXE$ABORTIO, EXE$CREDIT_BYTCNT
n = 0
def put(a, old, new, why):
    """Replace old by new at driver address a, after checking old."""
    global n
    assert len(old) == len(new) and d[HDR+a:HDR+a+len(old)] == old, '%X: unexpected contents (already patched?)' % a
    d[HDR+a:HDR+a+len(new)] = new; n += 1; print('%04X %s' % (a, why))
for a in (0x314, 0x34F, 0x37B, 0x39B, 0x3BB, 0x3DB, 0x447, 0x4AC, 0x545):
    put(a, b'\x17\xEF' + L(ABORTIO - (a + 6)), b'\x17\x9F' + L(ABORTIO), 'JMP EXE$ABORTIO: relative -> absolute')
for a, v in ((0x2012, 1), (0xDF0, 0x1C), (0x124F, 0x838)) if YN else ((0x210A, 1), (0xE40, 0x124)):
    put(a, b'\x3C\xEF' + L(v - (a + 6)) + b'\x50', b'\x3C\x8F' + struct.pack('<H', v) + b'\x50\x01\x01', 'status: contents of address %X -> constant' % v)
put(0x2029 if YN else 0x2121, b'\x16\x9F' + L(CREDIT), b'\x01' * 6, 'no return of quota that was not charged')
if YN:
    put(0x2C86, b'\xD0\xA9\x0B', b'\x90\xA9\x0B', 'MOVL -> MOVB: overwrote the error routine')
    put(0x19E0, b'\xD0\xA3\x54\x50', b'\xD0\xA3\x54\x59', 'IRP extension to R9 instead of R0')
else:
    put(0x2D63, b'\xBA\x38\x05', b'\x31' + struct.pack('<h', 0x2DCF - 0x2D66), 'fork routine: go on with its queue instead of returning')
    # INIT answered by a connection: CLRB E6(R5) -> BSBW to an appended routine, which also
    # takes the request out of the UCB and stores its status
    r = b'\x94\xC5\xE6\x00\xD4\xC5\xC8\x00\xB0\xC5\x3A\x01\xA3\x40\x90\xC5\x36\x01\xA3\x40\x05'
    put(0x2807, b'\x94\xC5\xE6\x00', b'\x30' + struct.pack('<h', SIZE - 0x280A) + b'\x01', 'INIT answered by a connection: request out of the UCB, status set')
    put(SIZE, bytes(len(r)), r, 'appended routine')
    put(8, struct.pack('<H', SIZE), struct.pack('<H', (SIZE + len(r) + 3) & ~3), 'size of the driver')
open(sys.argv[2], 'wb').write(d); print(n, 'places changed')
