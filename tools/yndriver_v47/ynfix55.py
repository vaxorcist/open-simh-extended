# open-simh-extended/tools/yndriver_v47/ynfix55.py  v1 (2026-12-30)
# Corrects six kinds of error in DEC's YNDRIVER.EXE V2.0 (KMS11-HDLC) for
# VMS V5; the driver stays a VMS V5 driver.  Contains no DEC code.  The errors
# are described in docs/YNDRIVER_V47_backport.md, section 2.
# Usage: python3 -I ynfix55.py <YNDRIVER.EXE V2.0, unpatched> <output>
import struct, sys
d = bytearray(open(sys.argv[1], 'rb').read())
HDR = 512                                     # the image section follows one block of header
assert d[HDR+0x24:HDR+0x2D] == b'\x08YNDRIVER' and struct.unpack_from('<H', d, HDR+8)[0] == 0x2D80, 'not YNDRIVER V2.0'
L = lambda x: struct.pack('<I', x & 0xFFFFFFFF)
ABORTIO, CREDIT = 0x80002138, 0x800033B8      # fixed entry points of VMS V5: EXE$ABORTIO, EXE$CREDIT_BYTCNT
n = 0
def put(a, old, new, why):
    """Replace old by new at driver address a, after checking old."""
    global n
    assert len(old) == len(new) and d[HDR+a:HDR+a+len(old)] == old, '%X: unexpected contents (already patched?)' % a
    d[HDR+a:HDR+a+len(new)] = new; n += 1; print('%04X %s' % (a, why))
put(0x2C86, b'\xD0\xA9\x0B', b'\x90\xA9\x0B', 'MOVL -> MOVB: overwrote the error routine')
for a in (0x314, 0x34F, 0x37B, 0x39B, 0x3BB, 0x3DB, 0x447, 0x4AC, 0x545):
    put(a, b'\x17\xEF' + L(ABORTIO - (a + 6)), b'\x17\x9F' + L(ABORTIO), 'JMP EXE$ABORTIO: relative -> absolute')
put(0x2012, b'\x3C\xEF' + L(1 - 0x2018) + b'\x50', b'\x3C\x8F\x01\x00\x50\x01\x01', 'status: contents of address 1 -> constant 1')
for a, v in ((0xDF0, 0x1C), (0x124F, 0x838)):
    put(a, b'\x3C\xEF' + L(v - (a + 6)) + b'\x50', b'\x3C\x8F' + struct.pack('<H', v) + b'\x50\x01\x01', 'status: contents of address %X -> constant' % v)
put(0x19E0, b'\xD0\xA3\x54\x50', b'\xD0\xA3\x54\x59', 'IRP extension to R9 instead of R0')
put(0x2029, b'\x16\x9F' + L(CREDIT), b'\x01' * 6, 'no return of quota that was not charged')
open(sys.argv[2], 'wb').write(d); print(n, 'places changed')
