# open-simh-extended/tests/kmv1a/kmvrom.py  v1, 2026-12-31
# Makes PDP11/pdp11_kmv_rom.h from the object file of PDP11/pdp11_kmv_rom.mac:
#   macro11 -o kmvrom.obj -l kmvrom.lst pdp11_kmv_rom.mac
#   python3 kmvrom.py kmvrom.obj pdp11_kmv_rom.h
# The last word of the ROM becomes the checksum: the sum of all words is 0.
import sys
d = open(sys.argv[1], 'rb').read()
rom = [0] * 4096                                # words from 160000 (octal)
i = 0
while i < len(d):
    if d[i] == 0:                               # filler between records
        i += 1
        continue
    n = d[i + 2] | (d[i + 3] << 8)              # record: 1, 0, length, type, data, checksum
    r = d[i + 4:i + n]
    i += n + 1
    if r[0] == 4:                               # RLD: must hold nothing but location counters
        k = 2
        while k < len(r):
            t = r[k] & 0o177
            if t == 0o7:   k += 8
            elif t == 0o10: k += 4
            else: sys.exit('relocation type %o: the code is not absolute' % t)
    if r[0] != 3:                               # TXT: address, bytes
        continue
    a = r[2] | (r[3] << 8)
    for b in r[4:]:
        if a < 0o160000: sys.exit('address %o is not in the ROM' % a)
        w = (a - 0o160000) >> 1
        rom[w] |= b << (8 * (a & 1))
        a += 1
if rom[4095]: sys.exit('no room for the checksum')
rom[4095] = -sum(rom) & 0o177777
o = ['/* open-simh-extended/PDP11/pdp11_kmv_rom.h  v1', '',
     '   pdp11_kmv_rom.h: root firmware of the simulated KMV1A, 160000 to 177777', '',
     '   Copyright (c) 2026, Ulli and Claude (Anthropic); the license is in', '   pdp11_kmv_rom.mac.', '',
     '   Made from pdp11_kmv_rom.mac by tests/kmv1a/kmvrom.py; do not edit it.', '',
     '   31-Dec-26    Ulli    Initial implementation', '*/', '',
     '#ifndef PDP11_KMV_ROM_H_', '#define PDP11_KMV_ROM_H_        0', '',
     'static const uint16 kmv_rom[4096] = {']
for k in range(0, 4096, 8):
    o.append('    ' + ', '.join('0%06o' % x for x in rom[k:k + 8]) + (',' if k < 4088 else ''))
o += ['    };', '', '#endif', '']
open(sys.argv[2], 'w', newline='').write('\r\n'.join(o))
print('%d words used' % sum(1 for x in rom if x))
