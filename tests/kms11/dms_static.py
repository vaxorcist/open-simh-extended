# open-simh-extended/tests/kms11/dms_static.py  v3, 2026-12-31 (v2: next frame after TEOM at every position in the flag)
# Static test of the DMS11-DA line unit of the simulated KMS11-B, by the option
# description YM-C061C-00 and the COM 5025 data sheet in it.  It works like DEC's
# static diagnostic as that manual describes it (which was not available): single
# microinstructions executed through the maintenance register of the KMC11, and a
# line clock that the test steps itself.
#
#   PDP11=.../BIN/pdp11 python3 dms_static.py
import os, re, subprocess, sys
SIM = os.path.abspath(os.environ['PDP11']); os.makedirs('run', exist_ok=True)
BASE = 0o17760000 + 0o440                               # CSR of the KMS11 (set below)
class T:
    """Collects SIMH commands and what each EXAMINE means."""
    def __init__(s, *setup): s.c = list(setup); s.n = []
    def step(s, i):                                     # one microinstruction: ROM I, then STEP too
        s.c += ['dep %o %o' % (BASE, 0x200), 'dep %o %o' % (BASE+6, i), 'dep %o %o' % (BASE, 0x300)]
    def wr(s, reg, v):                                  # BRG <- v; OBUS reg <- BRG
        s.step(1 << 8 | (v & 255)); s.step(3 << 13 | 4 << 8 | 0o11 << 4 | reg)
    def rd(s, reg, name):                               # BRG <- IBUS reg; OUTBUS* 2 <- BRG
        s.step(1 << 13 | 1 << 8 | reg << 4); s.step(3 << 13 | 2 << 8 | 0o11 << 4 | 2)
        s.c.append('ex %o' % (BASE+2)); s.n.append(name)
    def chip(s, r, v): s.wr(0o12, r << 5 | 0o20); s.wr(0o10, v)
    def get(s, r, name): s.wr(0o12, r << 5); s.rd(0o10, name)
    def run(s):
        open('run/dms.ini', 'w').write('\n'.join(s.c + ['exit', '']))
        o = subprocess.run([SIM, 'run/dms.ini'], capture_output=True, text=True, timeout=120).stdout
        v = [int(x, 8) & 255 for x in re.findall(r'^%o:\s+(\d+)' % (BASE+2), o, re.M)]
        assert len(v) == len(s.n), o[-600:]
        return dict(zip(s.n, v))
SET = ['set cpu 11/70', 'set kms enable', 'set kms model=kms11-b', 'set kms csr=%o' % BASE,
       'dep 1000 777', 'dep pc 1000', 'dep psw 340', 'step 1']         # so that the bus addresses exist
bad = 0
def ck(what, got, want):
    global bad
    if got != want: bad += 1
    print('%-66s %s' % (what, 'ok' if got == want else 'FAILED: %s, not %s' % (got, want)))

# --- registers after a line reset, and what can be read back
t = T(*SET); t.wr(0o11, 0o377); t.rd(0o11, 'r11'); t.wr(0o11, 0o60); t.wr(0o12, 1)
for r in (0o12, 0o13, 0o14, 0o16, 0o17): t.rd(r, 'r%o' % r)
for m in range(8): t.wr(0o14, m << 5 | 0o21); t.rd(0o14, m)
t.wr(0o12, 0o367); t.rd(0o12, 'sel'); t.wr(0o12, 1); t.rd(0o14, 'after')
r = t.run()
ck('line select: only bits 6-4', r['r11'], 0o160)
ck('line reset: secondary select 0', r['r12'], 0); ck('line reset: status is TBMT only', r['r13'], 0o20)
ck('line reset: line control 0', r['r14'], 0)
ck('transmit status of all lines: buffers empty', r['r16'], 0o377); ck('receive status of all lines: nothing', r['r17'], 0)
ck('maintenance select and enables read back', [r[m] for m in range(8)], [m << 5 | 0o21 for m in range(8)])
ck('secondary select: bits 7-4 read back, not the reset', r['sel'], 0o360); ck('line reset: line control 0 again', r['after'], 0)

# --- a frame, clock by clock
def frame(data, hi, lo, plug, length=0, mode=0, abort=False):
    """hi, lo: maintenance select for the two clock levels; returns status by clock and characters."""
    t = T(*SET, *(['set kms3 loopback'] if plug else []))
    en = 0o21
    t.wr(0o11, 0o60); t.wr(0o12, 1); t.chip(5, mode); t.chip(7, length); t.wr(0o14, lo << 5 | en); t.chip(3, 1)
    t.rd(0o13, 'tsom')
    n = 0
    def clock(k):
        nonlocal n
        for _ in range(k):
            n += 1; t.wr(0o14, hi << 5 | en); t.wr(0o14, lo << 5 | en)
            t.rd(0o13, ('s', n)); t.get(1, ('st', n)); t.get(0, ('d', n))
    clock(4); t.chip(3, 0); t.rd(0o13, 'off'); t.chip(2, data[0]); clock(4)     # opening flag
    for x in data[1:]: clock(4); t.rd(0o13, ('e', x)); t.chip(2, x); clock(4)
    clock(4)
    if abort: clock(4 + 24); t.rd(0o13, 'under'); t.rd(0o16, 'mux')
    else:
        t.chip(3, 2); t.rd(0o13, 'teom'); clock(4 + 4); t.chip(3, 0); clock(12 + 8 + 14)
    return t.run(), n
def chars(r, n):
    out = []
    for i in range(1, n+1):
        if r['s', i] & 1: out.append((r['d', i], r['st', i]))
    return out
D = [0o104, 0o103, 0o252, 0o1]                          # no inserted zeros
for hi, lo, plug, what in ((7, 6, False, 'loop in the USYRT (6, 7)'), (3, 2, True, 'test connector (2, 3)')):
    r, n = frame(D, hi, lo, plug)
    ck(what + ': data', [c[0] for c in chars(r, n)], D)
    ck(what + ': status RSOM, 0, 0, REOM without CRC error', [c[1] for c in chars(r, n)], [1, 0, 0, 2])
    ck(what + ': TBMT off after TSOM, after taking it down and after TEOM', [r[k] & 0o20 for k in ('tsom', 'off', 'teom')], [0, 0, 0])
    ck(what + ': no underrun', any(r['s', i] & 0o200 for i in range(1, n+1)), False)
    f = [i for i in range(1, n+1) if r['s', i] & 0o10]
    ck(what + ': sync/flag on for 9 clocks after each flag', len(f), 18)
    a = [i for i in range(1, n+1) if r['s', i] & 0o4]
    ck(what + ': receiver active from the first character to the closing flag', (a[0] == min(i for i in range(1, n+1) if r['s', i] & 1), a[-1] + 1 == f[9]), (True, True))
r, n = frame(D, 3, 2, False)
ck('2, 3 without the test connector: nothing received', chars(r, n), [])
r, n = frame(D, 7, 6, False, abort=True)
ck('no more data: underrun (TSA), also in register 16', (r['under'] & 0o200, r['mux'] & 0o20), (0o200, 0o20))
ck('no more data: abort received', chars(r, n)[-1][1] & 6 if chars(r, n) else None, 6)
# extended address and control: 4 bit characters only after the header
H = [0o102, 0o101, 0o41, 0o42, 0o123, 0o45]
for ln, k, what in ((0o24, 3, 'extended address'), (0o34, 4, 'extended address and control'), (0o14, 3, 'extended control'), (0o4, 2, 'none')):
    h = H if ln & 0o20 else [0o101] + H[1:]
    r, n = frame(h, 7, 6, False, length=ln, mode=1)
    want = h[:k]
    for x in h[k:]: want += [x & 15, x >> 4]
    ck('%s: %d header bytes of 8 bits, then 4 bits' % (what, k), [c[0] for c in chars(r, n)], want)
# --- next frame after flags for TEOM: TEOM off, the first character one bit time later, at
#     every position within the flag; the end of the flag may lie between the two
def second(pos, late):
    t = T(*SET); en = 0o21; n = 0; t.wr(0o11, 0o60); t.wr(0o12, 1); t.wr(0o14, 6 << 5 | en); t.chip(3, 1)
    def clock(k, what):
        nonlocal n
        for _ in range(k):
            n += 1; t.wr(0o14, 7 << 5 | en); t.wr(0o14, 6 << 5 | en)
            t.rd(0o13, (what, n)); t.get(1, ('st', n)); t.get(0, ('d', n))
    clock(4, 'a'); t.chip(3, 0); t.chip(2, 1); clock(8, 'a'); t.chip(2, 0o57); clock(8, 'a'); t.chip(3, 2)
    clock(8 + 16 + 8 + 8 + pos, 'a')                    # rest of the frame, CRC, flags
    t.chip(3, 0); clock(late, 'b'); t.chip(2, 1); clock(8, 'b'); t.chip(2, 0o143); clock(8, 'b'); t.chip(3, 2); clock(60, 'b')
    r = t.run()
    return [r['d', i] for i in range(1, n+1) if r.get(('b', i), 0) & 1], any(r.get(('b', i), 0) & 0o200 for i in range(1, n+1))
ck('TEOM off, first character 1 bit time later, all 8 positions', [second(p, 1) for p in range(8)], [([1, 0o143], False)] * 8)
ck('TEOM off, first character 17 bit times later: abort, frame lost', [second(p, 17)[0] for p in range(8)], [[]] * 8)
# --- status that arrives between the selection of register 1 and its reading (as DEC's HDLC
#     firmware does it: select, look at the signals, read): not cleared, the next reading has it
def late(data):
    t = T(*SET); en = 0o21; t.wr(0o11, 0o60); t.wr(0o12, 1); t.wr(0o14, 6 << 5 | en); t.chip(3, 1); n = 0
    tx = {4: [(3, 0), (2, data[0])]}
    for i, x in enumerate(data[1:]): tx[12 + 8*i] = [(2, x)]
    tx[4 + 8*len(data)] = [(3, 2)]
    for n in range(1, 8*len(data) + 70):
        for r, v in tx.get(n, []): t.chip(r, v)
        t.wr(0o12, 1 << 5); t.rd(0o13, ('s', n))        # select the status, signals
        t.wr(0o14, 7 << 5 | en); t.wr(0o14, 6 << 5 | en)  # one bit
        t.rd(0o10, ('st', n))
        t.wr(0o12, 1 << 5); t.rd(0o13, ('s2', n)); t.rd(0o10, ('st2', n)); t.get(0, ('d', n))
    r = t.run()
    return [(r['d', i], r['st', i], r['st2', i]) for i in range(1, n+1) if r['s2', i] & 1]
ck('status arrives after the selection of its register: read twice', late(D), list(zip(D, [1, 0, 0, 2], [1, 0, 0, 2])))
print('all passed' if not bad else '%d FAILED' % bad); sys.exit(bad != 0)
