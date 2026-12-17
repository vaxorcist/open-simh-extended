# open-simh-extended/tools/vmsimage/loavec.py  v1, 2026-12-17
# Lists the SYSLOAxxx vector entries (EXE$AL_LOAVEC) with the SYS.STB names:
# type 02 entries fill 8-byte slots from EXE$AL_LOAVEC, type 03 entries
# 6-byte JMP slots after them.  Usage: loavec.py SYSLOA.EXE SYS.STB
import sys, struct, subprocess, os
b = open(sys.argv[1], 'rb').read()
out = subprocess.run(['python3', '-I', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'stbsyms.py'), sys.argv[2]],
                     capture_output=True, text=True).stdout.split('\n')
names = {}
for l in out:
    if l.strip():
        n, v = l.split(); names.setdefault(int(v, 16), []).append(n)
base = [a for a, n in names.items() if 'EXE$AL_LOAVEC' in n][0]
p = b.index(b'SYSLOAVEC') + 15
addr = base
while b[p] in (2, 3):
    t = b[p]; v = struct.unpack_from('<I', b, p + 1)[0]
    print('%08X  %-28s type %d  -> %08X' % (addr, ','.join(names.get(addr, ['?'])), t, v))
    addr += 8 if t == 2 else 6
    p += 5
