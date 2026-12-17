# open-simh-extended/tools/vmsimage/stbsyms.py  v1, 2026-12-17
# Dumps the symbol definitions (name = value) of a VAX/VMS object or symbol
# table file (.OBJ/.STB: variable length records; GSD records, type 1).
# Usage: python3 -I stbsyms.py FILE [REGEX]
import sys, struct, re
def records(b):
    i = 0
    while i + 2 <= len(b):
        n = struct.unpack_from("<H", b, i)[0]; i += 2
        if n == 0xffff or n == 0 and i > len(b) - 2:
            break
        yield b[i:i+n]; i += n + (n & 1)
pat = re.compile(sys.argv[2]) if len(sys.argv) > 2 else None
for r in records(open(sys.argv[1], "rb").read()):
    if not r or r[0] != 1:          # OBJ$C_GSD
        continue
    p = 1
    while p < len(r):
        t = r[p]
        if t == 1:                  # GSD$C_SYM: type, datatyp, flags(w), [psect], value, name
            flags = struct.unpack_from("<H", r, p+2)[0]
            if flags & 2:           # GSY$M_DEF: definition
                q = p + 4
                if flags & 0x20:
                    pass
                psect = r[q]; q += 1
                val = struct.unpack_from("<I", r, q)[0]; q += 4
                ln = r[q]; name = r[q+1:q+1+ln].decode("latin1"); q += 1 + ln
            else:                   # reference: type, datatyp, flags, name
                q = p + 4
                ln = r[q]; name = r[q+1:q+1+ln].decode("latin1"); q += 1 + ln; val = None
            if val is not None and (not pat or pat.search(name)):
                print("%-32s %08X" % (name, val))
            p = q
        elif t == 0:                # PSC: type, align, flags(w), alloc(l), name
            ln = r[p+8]; p += 9 + ln
        else:
            break
