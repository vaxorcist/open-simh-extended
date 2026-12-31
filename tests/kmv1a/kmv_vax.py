# open-simh-extended/tests/kmv1a/kmv_vax.py  v1, 2026-12-31
# KMV1A on a Q-bus VAX without an operating system: micro tests of the ROM with DMA
# through the Q22 map, a transfer that must time out, and both interrupts.
#   python3 kmv_vax.py .../BIN/microvax2 [.../BIN/microvax3900 ...]
import sys, os, re, subprocess, tempfile, struct
L = lambda x: struct.pack('<I', x)
def run(sim):
    ka610 = 'microvax1' in sim                                                  # has no map: addresses are physical
    ini = ['set cpu %s' % ('2m' if ka610 else '16m'), 'set all disabled', 'set kmv enable', 'set kmv selftest=off', 'set kmv csr=20000110', 'set kmv vector=c0']
    csr, scb, cnt, mem = 0x20000110, 0x10000, 0x12000, 0x20000
    wr = lambda reg, v, op=b'\xb0': op + b'\x8f' + (struct.pack('<H', v) if op == b'\xb0' else bytes([v])) + b'\x9f' + L(csr + reg)
    dl = b'\xd0\x8f' + L(400000) + b'\x50' + b'\xf5\x50\xfd'                    # MOVL #n,R0; SOBGTR R0,.
    def test(n): return wr(0, n, b'\x90') + dl
    save = lambda k: b'\xb0\x9f' + L(csr) + b'\x9f' + L(cnt + 0x100 + 2*k)      # MOVW csr,result
    c = b'\xd0\x8f' + L(0x1f000) + b'\x5e' + b'\xda\x8f' + L(scb) + b'\x11'     # SP, SCBB
    if not ka610: c += b'\xd0\x8f' + L(0x80000000 | (mem >> 9)) + b'\x9f' + L(0x20088000)      # map register 0; 1 stays invalid
    c += b'\xda\x00\x12'                                                        # IPL 0
    c += wr(0, 0o44000) + dl + save(0)                                          # test monitor
    c += wr(8, mem >> 16 if ka610 else 0) + wr(10, 0) + wr(12, 200) + test(0o20) + save(1)               # DMA out: 0, 1, 2 ...
    c += test(0o16) + save(2)                                                   # DMA in, compares
    c += (wr(8, 0x3f) if ka610 else wr(10, 0x200)) + test(0o16) + save(3)                                   # map register 1: timeout
    c += test(0o23) + test(0o24) + test(0o24) + save(4) + b'\x00'                # interrupts; HALT
    h = lambda k: b'\xd6\x9f' + L(cnt + 4*k) + b'\x02'                          # INCL count; REI
    m = {0x14000 + i: b for i, b in enumerate(c)}
    for k in (0, 1):
        m.update({0x13000 + 0x40*k + i: b for i, b in enumerate(h(k))})
        m.update({scb + 0x200 + 0xc0 + 4*k + i: b for i, b in enumerate(L(0x13000 + 0x40*k))})
    ini += ['dep -b %x %x' % x for x in m.items()] + ['dep pc 14000', 'dep psl 1f0000', 'step 60000000', 'ex pc', 'ex -l 12000-12007', 'ex -w 12100-12109', 'ex -w 20000-2018f', 'q']
    f = tempfile.mktemp('.ini'); open(f, 'w').write('\n'.join(ini) + '\n')
    o = subprocess.run([sim, f], capture_output=True, text=True, timeout=600).stdout
    v = lambda a, z: [int(x, 16) for x in re.findall(r'(?m)^%s:\s+([0-9A-F]+)' % a, o)][:z]
    i = v('1200[04]', 2); r = v('1210[02468]', 5); d = [int(x, 16) for x in re.findall(r'(?m)^20[01][0-9A-F]{2}:\s+([0-9A-F]+)', o)]
    ok = i == [1, 2] and r == [0x800, 0x800, 0x800, 0x880, 0x800] and d == list(range(200))
    print(os.path.basename(sim), 'interrupts', i, 'SEL0', ['%04X' % x for x in r], 'memory', 'ok' if d == list(range(200)) else d[:8], '->', 'ok' if ok else 'FAILED')
    if not ok: print("\n".join([x for x in o.split("\n") if not re.match("20[01]", x)][:40]))
for s in sys.argv[1:]: run(s)
