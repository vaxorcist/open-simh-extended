#!/usr/bin/env python3
# open-simh-extended/tests/xxdp/sync.py  v1, 2026-12-29
# DEC's XXDP+ diagnostics on all synchronous interfaces (replaces dmp.py).
#   XXDP=<RL02 image> PDP11=<BIN/pdp11> python3 sync.py [du duv dmc dmr dmp dmv dup dpv kmc]
# Prints PASS or FAIL per program.  The XXDP+ disk is DEC software and not in this repository.
import sys, io, contextlib
from drs import *

U, Q, FAST = 'set cpu 11/40 256k', 'set cpu 11/23+ 256k', 'set cpu noidle'
bad = 0

def res(name, ok, text=''):
    global bad
    bad += not ok
    print('%s  %s %s' % ('PASS' if ok else 'FAIL', name, text), flush=True)

# Old programs: they start by themselves; with the software switch register 1 they ask first
def old(name, prog, ini, cpu, answers=(), end=r'(?i)END[^\n]{0,12}PASS[^\n]*', t=120):
    x = X(ini + ('dep sr 1\n' if answers else ''), cpu=cpu, tag=prog, thr=FAST)
    x.run(prog); o = ''
    for k in range(20):
        o += x.ex([r'(ADRS|\(Y OR N\)|\(4 TO 7\)|OCTAL\))\s*$', end, r'sim> $'], t)
        if x.to or x.i: break
        l = o.strip().split('\n')[-1]; a = next((v for q, v in answers if re.search(q, l)), '')
        if 'SEC RX' in l or 'DEFAULT JUMP' in l: x.sim('dep sr 0'); x.c.sendline('c'); time.sleep(.1)   # last question
        x.send(a)
    ended = not x.to and x.i == 1; x.quit()
    errors = len(re.findall(r'ERROR PC|TEST NO: *\d+ +PC', o))
    res('%s %s' % (name, prog), ended and not errors, '' if ended and not errors else '(%d errors%s)' % (errors, '' if ended else ', no end'))

# Programs with the DR> prompt; "allowed": tests that need the board's own ROM or firmware
def new(name, prog, ini, cpu, hw, tests='', allowed=(), **k):
    b = io.StringIO()
    with contextlib.redirect_stdout(b): o = drs(prog, ini, hw, cpu, tests=tests, t=300, show=0, **dict({'thr': FAST}, **k))
    f = sorted(set(int(n) for n in re.findall(r'ERR +\d+ +ON +UNIT +\d+ +TST +(\d+)', o)))
    ok = 'EOP' in o and not set(f) - set(allowed)
    res('%s %s' % (name, prog), ok, 'errors in tests %s%s' % (f, '' if 'EOP' in o else ', no end') if f or not ok else '')

def du():
    for p in ('ZDUAE0', 'ZDUBD0', 'ZDUCD0', 'ZDUDD0', 'ZDUED0', 'ZDUFD0'):
        old('DU11', p, 'set du enable\nset du lines=1\nset du vector=770\natt du0 loopback\n', U)
def duv():      # these ask in their own way
    A = [('SWR=|NEW=', '1'), ('VEC ADD', '300'), ('1ST DEV|LAST DEV', '160040'), ('MULT DEV', 'N'), ('SELECT TO RUN', '1'), ('SYNC CHARS', '2'),
         ('E55-', 'Y'), ('H315', 'Y'), ('LOCK ON', 'N'), ('', '')]
    for p in ('ZDUQC0', 'ZDURB1', 'ZDUSB1', 'ZDUTB1', 'ZDUUB1', 'ZDUVB1'):
        x = X('set duv enable\nset duv0 connector=h315\natt duv0 loopback\n', cpu=Q, tag=p, thr=FAST); x.run(p); o = ''
        for k in range(30):
            o += x.ex([r'(?i)END[^\n]{0,12}PASS', r'NEW= *$', r'(-|\?|\)-?|@ACTREG) *$', r'sim> $'], 90)
            if x.to or x.i in (0, 3): break
            x.send(next(v for q, v in A if re.search(q, o.strip().split('\n')[-1])))
        e = len(re.findall(r'ERROR PC\s+\d{6}|\n\d{6}\s+\d{6}\s+\d{6}', o)); ok = not x.to and x.i == 0 and not e; x.quit()
        res('DUV11 %s' % p, ok, '' if ok else '(%d errors)' % e)
def dmc():
    old('DMC11', 'ZDMHC0', 'set dz disable\nset dmc enable\natt dmc0 loopback\n', U)
def dmr():      # test 8 subtest 1 loops for ever with this monitor (R0): skipped with two NOPs; test 10 measures time
    for c in '035':
        new('DMR11 configuration %s' % c, 'ZDMID0', 'set dz disable\nset dmc enable\nset dmc0 type=dmr\natt dmc0 loopback\n', U,
            [('CSR ADDR', '160070'), ('VECTOR ADDR', '300'), (r'\(O\) +5 \?', c)], '1-19', (2,), thr='set throttle 1000/1', patch=('d 31444 000240', 'd 31446 000240'))
def hw(opt, csr): return [('SELECT OPTION', opt), ('CSR ADDR', csr), ('VECTOR ADDR', '300'), ('PRIORITY', '5'), ('TURNAROUND', '0'), ('INTERFACE TYPE', '2')]
def dmp():      # test 11 takes the vectors' PSW from a wrong address: corrected in memory
    new('DMP11', 'ZDMTC0', 'set dz disable\nset dmp enable\nset dmp vector=300\natt dmp0 loopback\n', U, hw('0', '160260'), '8-34',
        brk=('20404',) + sum((('d %o 012746' % a, 'd %o 340' % (a + 2)) for a in (0o20404, 0o20432, 0o20530, 0o20556)), ()) + ('nobr all',))
def dmv():      # without the step that starts the board's firmware
    new('DMV11', 'ZDMTC0', 'set dz disable\nset xq disable\nset dmv enable\nset dmv address=17760020\nset dmv vector=300\natt dmv0 loopback\n',
        Q, hw('1', '160020'), '1-34', (8, 9), patch=('d 4740 000420',))
def dup():
    a = [('OCTAL', '1'), ('CSR ADRS', '160050'), ('VEC ADRS', '300'), ('ANALOG', 'N'), ('CLR JMPR', 'Y'), ('H325', 'Y'), ('PRIORITY', '5'), ('SEC TX', 'Y'), ('SEC RX', 'Y'), ('DEFAULT JUMP', 'Y')]
    for p in ('ZDPBC0', 'ZDPCD0', 'ZDPDD0', 'ZDPEB0'):
        old('DUP11', p, 'set dz disable\nset dup enable\nset dup vector=300\natt dup0 loopback\n', U, a)
def dpv():      # 0 internal loop, 1 RS423 connector, 2 RS422 connector
    for c in '012':
        new('DPV11 loopback %s' % c, 'VDPVB1', 'set dz disable\nset xq disable\nset dpv enable\nset dpv vector=300\natt dpv0 loopback\n', Q,
            [('ADDRESS', '160270'), ('VECTOR', '300'), (r'\(O\) +1 \?', c)])
def kmc():      # only up to test 26: the rest needs the board's microprocessor
    x = X('set dz disable\nset kdp enable\nset dup enable\n', cpu=U, tag='kmc', thr=FAST); x.run('ZKCCA0')
    o = x.ex([r'(?i)END[^\n]{0,12}PASS'], 60); x.quit(); f = [int(n, 8) for n in re.findall(r'TEST NO: *(\d+)', o)]
    res('KMC11 ZKCCA0 tests 1-26 (octal)', bool(f) and min(f) > 0o26, 'first failing test %o' % min(f) if f else 'no output')

for n in sys.argv[1:] or ('du', 'duv', 'dmc', 'dmr', 'dmp', 'dmv', 'dup', 'dpv', 'kmc'): globals()[n]()
sys.exit(bad != 0)
