# open-simh-extended/tools/yndriver_v47/ynport.py  v2 (2026-12-31; v2: YODRIVER, too)
# Backport of DEC's KMS11 drivers YNDRIVER.EXE (KMS11-HDLC V2.0) and YODRIVER.EXE
# (KMS11-X.25 V2.0), for VMS V5.0 and later, to VMS V4.7, by patching the binary.
# The program recognizes the driver by its name; the table DRV below holds the
# addresses that differ.
#
# The program contains no DEC code.  It reads the V5 driver, checks at every
# place that it finds what it expects, and writes the V4.7 image.
#
# Input (extracted from the user's own disks):
#   driver      YNDRIVER.EXE or YODRIVER.EXE V2.0, not patched before
#   sys55, sys47  SYS.MAP of VMS V5.5-2 and V4.7 as text (vms_varrec.py)
#   hdr47       any driver image of VMS V4.7 (its image header is the model)
#   sd47.txt    in the directory of sys47: SYSDEF.STB of V4.7 as text (vms_stb.py)
# Output: the driver for VMS V4.7, and a log of all changes on stdout.
# Usage: python3 -I ynport.py driver sys55 sys47 hdr47 out.exe
import collections, os, re, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'sidriver_v47'))
import vaxdis

exe, m55, m47, hdr47, out = sys.argv[1:6]
src = open(exe, 'rb').read()[512:]            # image section 1 is loaded at 0
# Addresses in each driver:
#   size    DPT$W_SIZE of V2.0
#   start   entry points that no table gives: two interrupt routines, controller and unit
#           init, device timeout, one-second timer, fork routine
#   const   MOVZWL n,R0 that should be MOVZWL #n,R0: the constant is used as an address
#   idb     instruction that takes the UCB list from the IDB in R3
#   emb     code that has the error log entry in R2; its device name length through R3; its size
#   phd     PCB$L_PHD (6C), not a CRB
DRV = {b'YNDRIVER': dict(size=0x2D80, start=(0x2080, 0x23EB, 0x1554, 0x1653, 0x0A0E, 0x12B2, 0x2C01),
                         const=((0xDF0, 0x1C), (0x124F, 0x838), (0x2012, 1)), idb=0x242D,
                         emb=(0x1CCA, 0x1D7F), embr3=0x1D59, embsize=0x1CC1, phd=(0xB8A, 0xFFA)),
       b'YODRIVER': dict(size=0x2F0C, start=(0x2178, 0x24E6, 0x15A3, 0x16A2, 0x0A11, 0x12F5, 0x2DC3),
                         const=((0xE40, 0x124), (0x210A, 1)), idb=0x2535,
                         emb=(0x1D4B, 0x1E01), embr3=0x1DDA, embsize=0x1D42, phd=(0xB8D, 0x104C))}
NAME = bytes(src[0x25:0x2D]); assert src[0x24] == 8 and NAME in DRV, 'neither YNDRIVER nor YODRIVER'
V = DRV[NAME]; SIZE = V['size']
assert struct.unpack_from('<H', src, 8)[0] == SIZE, 'not V2.0'
mem = bytearray(src[:(SIZE + 511) & ~511])

def load_map(fn):
    """Symbols of a SYS.MAP: {name: address}."""
    o = {}
    for l in open(fn):
        m = re.match(r'^([A-Z_$][\w$]*)\s+([0-9A-F]{8})(-R\S*)?\s', l)
        if m: o.setdefault(m.group(1), int(m.group(2), 16))
    return o
s55, s47 = load_map(m55), load_map(m47)
inv55 = collections.defaultdict(list)
for k, v in s55.items(): inv55[v].append(k)

L = lambda x: struct.pack('<I', x & 0xFFFFFFFF)
W = lambda a: struct.unpack_from('<H', src, a)[0]
D = lambda a: struct.unpack_from('<I', src, a)[0]
count = collections.Counter(); touched = {}
def put(a, new, old, why):
    """Replace old by new at a; no byte is patched twice."""
    assert len(new) == len(old), why
    assert bytes(mem[a:a+len(old)]) == bytes(old), '%05X %s: %s' % (a, why, mem[a:a+len(old)].hex())
    for x in range(a, a + len(new)):
        assert x not in touched, '%05X patched twice: %s, %s' % (x, touched[x], why)
        touched[x] = why
    mem[a:a+len(new)] = new
def note(s): print(s)

# ------------------------------------------------------- 1. find all code
DDT = 0xE8
starts = list(V['start'])
for i in range(16):
    v = D(DDT + 4*i)
    if v < SIZE and i not in (2, 5, 10): starts.append(DDT + v)      # not FDT, error buffer, FDT size
p = DDT + D(DDT + 8); end = p + D(DDT + 0x28); p += 16
while p < end: starts.append(p + D(p + 8)); p += 12                  # FDT entries, self-relative
code = {}; work = starts
while work:
    pc = work.pop()
    while pc not in code:
        assert 0x250 <= pc < SIZE, hex(pc)
        i = vaxdis.decode(src, pc); assert not i.bad, hex(pc)
        code[pc] = i
        work += [o['value'] for o in i.ops if o['mode'] == 'branch' or
                 (o['mode'] == 'rel' and i.name in ('JSB', 'JMP') and o['value'] < SIZE)]
        if hasattr(i, 'case_base'): work += i.case_targets + [pc + i.length]      # and the default case
        if i.name in vaxdis.ENDS or (i.name == 'BUGW' and i.ops[0]['value'] & 4): break
        pc += i.length
        if i.name == 'JSB' and i.ops[0]['value'] == s55['IOC$WFIKPCH']: break   # inline word follows
covered = set()
for pc, i in code.items():
    covered.update(range(pc, pc + i.length))
gaps = []; a = 0x250
while a < SIZE:
    if a not in covered:
        b = a
        while b < SIZE and b not in covered: b += 1
        gaps.append('%X-%X' % (a, b - 1)); a = b
    a += 1
note('%d instructions; not reached: %s' % (len(code), ' '.join(gaps)))

# ------------------------------------------------- 2. errors of the V5 driver
for pc in sorted(code):
    i = code[pc]; o = i.ops
    if i.name == 'JMP' and o[0]['mode'] == 'rel' and o[0]['value'] >= 0x80000000:
        # position dependent jump to a system routine: only right at address 0
        n = inv55[o[0]['value']][0]
        put(pc, b'\x17\x9F' + L(s47[n]), src[pc:pc+6], 'JMP')
        note('%05X fix: JMP relative -> absolute, %s' % (pc, n)); i.done = True
for pc, val in V['const']:
    # the constant was used as an address
    put(pc, b'\x3C\x8F' + struct.pack('<H', val) + b'\x50\x01\x01', b'\x3C\xEF' + L(val - (pc + 6)) + b'\x50', 'MOVZWL')
    note('%05X fix: MOVZWL %X,R0 -> MOVZWL #%X,R0' % (pc, val, val))
if NAME == b'YNDRIVER':
    put(0x2C86, b'\x90', b'\xD0', 'MOVL'); note('02C86 fix: MOVL -> MOVB, overwrote the error routine')
    put(0x19E3, b'\x59', b'\x50', 'reg'); assert code[0x19E0].length == 4
    note('019E0 fix: IRP extension to R9, which the next instruction uses, not R0')
else:
    # POPR #38; RSB -> BRW 2DCF: the fork routine ended here with requests still in its queue
    put(0x2D63, b'\x31' + struct.pack('<h', 0x2DCF - 0x2D66), b'\xBA\x38\x05', 'fork')
    note('02D63 fix: go on with the queue of the fork routine instead of returning')
    # INIT that ends with a connection: the request stayed in the UCB, its status was not set.
    # CLRB E6(R5) -> BSBW to an appended routine (section 7)
    INITFIX = SIZE + 36
    put(0x2807, b'\x30' + struct.pack('<h', INITFIX - 0x280A) + b'\x01', b'\x94\xC5\xE6\x00', 'init')
    note('02807 fix: INIT answered by a connection: request removed from the UCB, status set')

# --------------------------------------------------------- 3. system symbols
ALO = SIZE                                    # appended routine, section 7
for pc, i in sorted(code.items()):
    for o in i.ops:
        if o['mode'] != 'abs': continue
        v = o['value']; at = pc + o['disp_off']
        names = inv55[v]; assert names, '%05X %08X' % (pc, v)
        if any(n.startswith('SMP$') for n in names): continue          # section 4
        if 'EXE$DEBIT_BYTCNT_ALO' in names:
            put(pc, b'\x16\xEF' + L(ALO - (pc + 6)), src[pc:pc+6], 'quota'); count['quota routine'] += 1
        elif 'EXE$CREDIT_BYTCNT' in names:                             # returned quota never taken
            put(pc, b'\x01' * 6, src[pc:pc+6], 'credit'); note('%05X fix: quota returned that was not charged' % pc)
        elif 'MMG$AR_SYSPCB' in names:                                 # pointer to the PCB -> the PCB
            put(pc, b'\xDE\x9F' + L(s47['MMG$AL_SYSPCB']), src[pc:pc+6], 'SYSPCB'); count['SYSPCB'] += 1
        else:
            n = [n for n in names if n in s47]; assert n, '%05X %s' % (pc, names)
            put(at, L(s47[n[0]]), L(v), n[0]); count['system address'] += 1

# ------------------------------------------------------------------- 4. SMP
flags = s55['SMP$GL_FLAGS']
DIPL = 0x15                                   # UCB$B_DIPL from the init table, BR5
for pc, i in sorted(code.items()):
    raw = src[pc:pc+i.length]
    if i.name == 'BLBC' and i.ops[0]['mode'] == 'abs':
        assert i.ops[0]['value'] == flags
        put(pc, b'\x31' + struct.pack('<h', i.ops[1]['value'] - (pc + 3)) + b'\x01' * (i.length - 3), raw, 'BLBC'); count['SMP branch'] += 1
    elif raw == b'\xDA\xA0\x01\x12':          # MTPR 1(R0),#IPL: IPL of the device lock
        put(pc, bytes([0xDA, DIPL, 0x12, 0x01]), raw, 'IPL'); count['device IPL'] += 1

# ------------------------------------------------------- 5. structure offsets
UCB = {0x24:0x24, 0x2C:0x28, 0x30:0x2C, 0x3C:0x38, 0x4C:0x40, 0x4D:0x41, 0x4E:0x42, 0x68:0x54, 0x6C:0x58,
       0x72:0x5E, 0x78:0x64, 0x7C:0x68, 0x84:0x70, 0x8C:0x78, 0x90:0x7C, 0x92:0x7E, 0x96:0x82, 0xB:0xB}
CRB = {0x54:0x28, 0x58:0x2C, 0x5C:0x30, 0x60:0x34, 0x62:0x36, 0x68:0x3C, 0x6C:0x10, 0x8C:0x4C}
EMBLO, EMBHI = V['emb']                       # R2 is the error log entry here
# V5.0's entry has a header 20 (hex) bytes longer, and a 32 byte device name instead of 16
def disp(pc, o, new, kind):
    n = o['disp_len']; lim = {1: 0x7F, 2: 0x7FFF, 4: 0x7FFFFFFF}[n]; assert 0 <= new <= lim
    if new != o['value']:
        put(pc + o['disp_off'], new.to_bytes(n, 'little'), o['value'].to_bytes(n, 'little', signed=True), kind)
        count[kind + ' offset'] += 1
crbreg = {}                                   # crude: last MOVL 24(R5),Rn within a routine
for pc, i in sorted(code.items()):
    for k, o in enumerate(i.ops):
        if o['mode'] not in ('disp', 'dispdef'): continue
        r, x = o['reg'], o['value']
        if o['index'] is not None and x == 0x1C or pc == V['idb'] and r == 3:
            disp(pc, o, 0x18, 'IDB')
        elif r == 5 and 0 <= x < 0xA4:
            if x == 0x28: count['UCB$L_DLCK (unused)'] += 1; continue
            disp(pc, o, UCB[x], 'UCB')
        elif r == 2 and EMBLO <= pc <= EMBHI: disp(pc, o, 4 if x == 0x24 else x - 0x20, 'EMB')
        elif r == 3 and pc == V['embr3']: disp(pc, o, 0x4E, 'EMB')
        elif r == 8 and x == 0x6C or pc - crbreg.get(r, -999) < 0x40 and x in CRB:
            if pc in V['phd']: assert x == 0x6C; continue           # PCB$L_PHD, same
            disp(pc, o, CRB[x], 'CRB'); note('%05X CRB+%X: %r' % (pc, x, i))
    # registers written: they no longer point to the CRB
    if i.ops and i.ops[-1]['mode'] == 'reg':
        crbreg.pop(i.ops[-1]['reg'], None)
        if i.name == 'MOVL' and i.ops[0]['mode'] == 'disp' and i.ops[0]['reg'] == 5 and i.ops[0]['value'] == 0x24:
            crbreg[i.ops[1]['reg']] = pc
put(V['embsize'], b'\xC6', b'\xF6', 'EMB size')     # MOVZWL #F6,R1: size of the entry

# -------------------------------------------- 6. DPT, init table, DDT
new = bytearray(0x38)
struct.pack_into('<HBBBBH', new, 8, 0, src[0xA], 0, src[0xC], src[0x10] & 7, W(0xE))   # size: section 7
struct.pack_into('<8H', new, 0x10, W(0x14), W(0x16), W(0x18), W(0x1A), 4, W(0x1E), W(0x20), W(0x22))
new[0x20:0x2C] = src[0x24:0x30]; new[0x2C:0x34] = src[0x30:0x38]; new[0x34:0x38] = src[0x38:0x3C]
mem[0:0x82] = bytes(0x82); mem[0:0x38] = new
p = W(0x14)
while src[p]:
    st, off, op = src[p:p+3]; n = {0: 1, 1: 2, 2: 2, 3: 4}[op]; val = src[p+3:p+3+n]
    if st == 2:                               # UCB
        s2, o2 = 0x10, UCB[off] if off < 0xA4 else off
        if off == 0xB: assert val == b'\x34'; val = b'\x08'            # lock IOLOCK8 -> fork IPL 8
    elif st == 4: s2, o2 = 6, off             # DDB
    else: assert st == 5; s2, o2 = 5, CRB[off]
    if p == 0x86: assert val[0] == DIPL and off == 0x72
    put(p, bytes([s2, o2, op]) + val, src[p:p+3+n], 'init table'); p += 3 + n
for i in range(16):
    v = D(DDT + 4*i)
    if v >= 0x80000000:
        n = [x for x in ('IOC$RETURN', 'IOC$MNTVER') if s55[x] == v][0]
        put(DDT + 4*i, L(s47[n]), L(v), n); count['DDT entry'] += 1

# ------------------------------------------------------ 7. appended routine
# For EXE$DEBIT_BYTCNT_ALO: R1 = size, R4 = PCB; gives R0 = status, R1, R2 = buffer;
# checks the byte count quota, allocates the buffer and charges the quota.
JIB, BYTCNT = 0x80, None
for l in open(os.path.join(os.path.dirname(os.path.abspath(m47)), 'sd47.txt')):   # SYSDEF.STB of V4.7
    n, v = l.split()
    if n == 'PCB$L_JIB': JIB = int(v, 16)
    if n == 'JIB$L_BYTCNT': BYTCNT = int(v, 16)
r = b'\x16\x9F' + L(s47['EXE$BUFFRQUOTA']) + b'\xE9\x50\x00'      # JSB; BLBC R0,ret
r += b'\x16\x9F' + L(s47['EXE$ALLOCBUF']) + b'\xE9\x50\x00'       # JSB; BLBC R0,ret
r += b'\xDD\x50' + b'\xD0\xC4' + struct.pack('<H', JIB) + b'\x50'  # PUSHL R0; MOVL W^JIB(R4),R0
r += b'\xC2\x51\xC0' + struct.pack('<H', BYTCNT) + b'\xD0\x8E\x50\x05'   # SUBL2 R1,W^BYTCNT(R0); MOVL (SP)+,R0; RSB
for q in (6, 15):
    b = bytearray(r) if q == 6 else b
    b[q+2] = len(r) - 1 - (q + 3)             # both branches go to the RSB
r = bytes(b)
if NAME == b'YODRIVER':
    r += bytes([1] * (INITFIX - SIZE - len(r)))                    # NOPs to the entry point used in section 2
    r += b'\x94\xC5\xE6\x00' + b'\xD4\xC5\xC8\x00'                 # CLRB E6(R5); CLRL C8(R5)
    r += b'\xB0\xC5\x3A\x01\xA3\x40' + b'\x90\xC5\x36\x01\xA3\x40\x05'  # MOVW 13A(R5),40(R3); MOVB 136(R5),40(R3); RSB
mem += bytes(0x3000 - len(mem)); mem[SIZE:SIZE+len(r)] = r
size = (SIZE + len(r) + 3) & ~3; struct.pack_into('<H', mem, 8, size)
note('appended routine at %X, driver size %X' % (SIZE, size))
for k, v in sorted(count.items()): note('%4d %s' % (v, k))

# ------------------------------------------------------------ 8. image file
h = bytearray(open(hdr47, 'rb').read()[:512]); hs = struct.unpack_from('<H', h, 0)[0]
npag = (size + 511) // 512
struct.pack_into('<H', h, hs + 2, npag); struct.pack_into('<I', h, hs + 12, 2)   # ISD: pages, VBN
idn = struct.unpack_from('<H', h, 6)[0]; h[idn:idn+9] = b'\x08' + NAME
open(out, 'wb').write(bytes(h) + bytes(mem[:npag * 512]))
