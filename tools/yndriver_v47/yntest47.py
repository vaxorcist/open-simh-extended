# open-simh-extended/tools/yndriver_v47/yntest47.py  v2 (2026-12-31; v2: also for YO$TEST.EXE of KMS11-X.25 V2.0)
# DEC's test programs YN$TEST.EXE and YO$TEST.EXE (KMS11-HDLC, -X.25 V2.0) for VMS V4.7: the image
# asks for LIBRTL 1.14 (VMS V5) or later; V4.7 has 1.13.  It calls only two
# routines of LIBRTL, at offsets 410 and 530, which V4.7 has as well, so the
# minor identification in its global image section descriptor is lowered.
# Usage: python3 -I yntest47.py <YN$TEST.EXE of V5> <output>
import struct, sys
d = bytearray(open(sys.argv[1], 'rb').read())
p = d.find(b'\x0ALIBRTL_001'); assert 0 < p < 512, 'no LIBRTL section'
assert struct.unpack_from('<I', d, p - 4)[0] == 0x0100000E, 'other version'
struct.pack_into('<I', d, p - 4, 0x0100000D)
open(sys.argv[2], 'wb').write(d); print('LIBRTL identification at byte %X: 1.14 -> 1.13' % (p - 4))
