# open-simh-extended/tests/vax_mp/mkt2.py  v1
# Builds t2.bin (the T2 test: code for up to six CPUs at 10000 + n*1000,
# data at 20000) for docs/SIMH_MP_processes_design.md step S2.
# Usage: python3 mkt2.py [cpus [N [NLOCK [NQUEUE]]]]; prints the expected values.
# Build the T2 test image (VAX code for 6 CPUs + data) and the expected values
import struct, sys
NCPU = int(sys.argv[1]) if len(sys.argv) > 1 else 6
N  = int(sys.argv[2]) if len(sys.argv) > 2 else 20000     # INCW/ADAWI loop
NL = int(sys.argv[3]) if len(sys.argv) > 3 else 20000     # spin lock loop
NQ = int(sys.argv[4]) if len(sys.argv) > 4 else 20000     # queue loop
WORDS, ADA, LOCK, CNT, FLAGS, QH, ENT = 0x20000, 0x20010, 0x20020, 0x20028, 0x20030, 0x20040, 0x21000
NENT = 16
img = bytearray(0x22000)

def asm(base, prog):
    # two passes: items are bytes, ('lab',name) or ('br',opcode_bytes,label) (byte displacement)
    labs = {}
    for p in range(2):
        out = bytearray(); 
        for it in prog:
            if isinstance(it, tuple) and it[0] == 'lab':
                labs[it[1]] = base + len(out)
            elif isinstance(it, tuple) and it[0] == 'br':
                out += bytes(it[1])
                tgt = labs.get(it[2], base)
                d = tgt - (base + len(out) + 1)
                if p == 1: assert -128 <= d <= 127, it
                out.append(d & 0xFF)
            else:
                out += bytes(it)
    return out

def imm(v): return [0x8F] + list(struct.pack('<I', v))
def movl_imm(v, r): return [0xD0] + imm(v) + [0x50 | r]

for c in range(NCPU):
    base = 0x10000 + c * 0x1000
    prog = [
      movl_imm(N, 0), movl_imm(WORDS + 2 * c, 1), movl_imm(ADA, 2),
      ('lab','La'), [0xB6, 0x61],              # INCW (R1)
      [0x58, 0x01, 0x62],                      # ADAWI #1,(R2)
      ('br',[0xF5,0x50],'La'),                 # SOBGTR R0,La
      movl_imm(NL, 0), movl_imm(LOCK, 4), movl_imm(CNT, 5),
      ('lab','L1'), ('br',[0xE6,0x00,0x64],'L2'),   # BBSSI #0,(R4),L2 (busy)
      ('br',[0x11],'L3'),                      # BRB L3
      ('lab','L2'), ('br',[0x11],'L1'),        # BRB L1
      ('lab','L3'), [0xC0, 0x01, 0x65],        # ADDL2 #1,(R5) (plain RMW)
      ('br',[0xE7,0x00,0x64],'L4'),            # BBCCI #0,(R4),L4
      ('lab','L4'), ('br',[0xF5,0x50],'L1'),   # SOBGTR R0,L1
      movl_imm(NQ, 0), movl_imm(QH, 6),
      ('lab','Lq'), [0x5E, 0x66, 0x57],        # REMQHI (R6),R7
      ('br',[0x1D],'Lq'),                      # BVS Lq (busy or empty)
      ('lab','Li'), [0x5D, 0x67, 0x66],        # INSQTI (R7),(R6)
      ('br',[0x1F],'Li'),                      # BCS Li (busy)
      ('br',[0xF5,0x50],'Lq'),                 # SOBGTR R0,Lq
      movl_imm(FLAGS + c, 3), [0x90, 0x01, 0x63],   # MOVB #1,(R3)
    ]
    if c == 0:
        for k in range(1, NCPU):
            prog += [movl_imm(FLAGS + k, 3), ('lab','W%d'%k), [0x95, 0x63], ('br',[0x13],'W%d'%k)]  # TSTB (R3); BEQL
        prog += [[0x00]]                        # HALT
    else:
        prog += [('lab','Z'), ('br',[0x11],'Z')]   # BRB .
    code = asm(base, prog)
    img[base:base+len(code)] = code
# queue: header + NENT entries, self-relative links
ents = [ENT + 16 * k for k in range(NENT)]
def wl(a, v): img[a:a+4] = struct.pack('<i', v)
wl(QH, ents[0] - QH); wl(QH + 4, ents[-1] - QH)
for k, e in enumerate(ents):
    nxt = ents[k+1] if k + 1 < NENT else QH
    prv = ents[k-1] if k > 0 else QH
    wl(e, nxt - e); wl(e + 4, prv - e)
open('t2.bin','wb').write(img)
print("expect: words %d each, ADA %d, CNT %d, queue %d entries" % (N & 0xFFFF, (N*NCPU) & 0xFFFF, NL*NCPU, NENT))
