# open-simh-extended/tools/yndriver_v47/yotest37.py  v1 (2026-12-31)
# DEC's test programs YN$TEST.EXE and YO$TEST.EXE (KMS11-HDLC, -X.25 V2.0) for VMS V3.7:
#   - image header version 0204 (V3) instead of 0205
#   - shared library VMSRTL (3-000) instead of LIBRTL (1-014), which V3 does not have
#   - the two library routines at their places in VMSRTL: LIB$GET_INPUT 508, LIB$TPARSE B58
#     (LIBRTL: 410, 530); SYSGEN.EXE of V3.7 uses the same offsets
#   - section descriptors and link flags in the header as V3's linker writes them
#   - entries of the list of shared libraries in the fixup section: 56 bytes, not 64
# The system service vectors that the programs use are at the same addresses in V3.7.
# Contains no DEC code.
# Usage: python3 -I yotest37.py <YO$TEST.EXE of V5> <output>
import struct,sys
d=bytearray(open(sys.argv[1],'rb').read())
def put(a,o,n): assert d[a:a+len(o)]==o and len(o)==len(n),hex(a); d[a:a+len(n)]=n
put(12,b'0205',b'0204'); put(0x20,b'\xA8',b'\x08')                  # link flags as V3's linker sets them
p=d.find(b'\x0ALIBRTL_001'); assert 0<p<512
d[p+11:p+20]=bytes(9)             # only zeros or fill follow the last descriptor
put(p-20,struct.pack('<H',0x1F),struct.pack('<H',0x24))      # length of this section descriptor
r=d.find(struct.pack('<I',0x60080)); assert 0<r<512; d[r+2]=0                              # flags unknown to V3
put(p+1,b'LIBRTL',b'VMSRTL'); put(p-4,struct.pack('<I',0x100000E),struct.pack('<I',0x1000BB8))
q=d.find(struct.pack('<IIII',2,1,0x410,0x530)); assert q>0
put(q+8,struct.pack('<II',0x410,0x530),struct.pack('<II',0x508,0xB58))
s=d.find(b'\x06LIBRTL\0',q); assert 0<s-q<512; put(s+1,b'LIBRTL',b'VMSRTL')
f=q-0x40                                  # fixup section: a V3 list entry has 56 bytes, a V5 one 64
assert s==f+0xB8 and d[f+0x70]==0x40; d[f+0x70]=0       # V3 has no size field
assert not any(d[f+0x60:f+0xB8]) and not any(d[f+0xBF:f+0xE0])
d[f+0x98:f+0xE0]=d[f+0xA0:f+0xE0]+bytes(8)
open(sys.argv[2],'wb').write(d)
