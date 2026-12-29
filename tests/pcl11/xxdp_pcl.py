#!/usr/bin/env python3
# notes/tests/pcl11/xxdp_pcl.py  v1
# DEC's PCL11 diagnostics from an XXDP+ RL02 disk (not in this repository):
#   python3 xxdp_pcl.py <path>/BIN/pdp11 <xxdp.rl02> alone [seconds]      CZPLBC0, stand-alone, tests 1, 2, 3
#   python3 xxdp_pcl.py <path>/BIN/pdp11 <xxdp.rl02> net N [seconds]      CZPLAC0, exerciser on N simulators
# Needs pexpect.  The disk is copied, the original is not changed.
import pexpect, sys, shutil, time, os, tempfile, re
SIM, DISK, MODE = os.path.abspath(sys.argv[1]), sys.argv[2], sys.argv[3]
D = tempfile.mkdtemp(); PROMPT = 'PCL>'

def boot(n, ini, prog):
    shutil.copy(DISK, '%s/d%d' % (D, n)); os.chmod('%s/d%d' % (D, n), 0o644)
    # 500 instructions per ms: the programs measure time by counting loops
    open('%s/%d.ini' % (D, n), 'w').write('set cpu 11/44 256k\nset pcl enable\nset -q pcl vector=170\n' + ini +
        'set rl enable\nset rl0 rl02\nattach -q rl0 d%d\nset throttle 500/1\nboot rl0\n' % n)
    c = pexpect.spawn(SIM, ['%d.ini' % n], cwd=D, encoding='latin1', timeout=30)
    c.expect('YY\\): '); c.send('\r'); c.expect(r'\n\.$'); c.send('R %s\r' % prog)
    return c

if MODE == 'alone':
    secs = int(sys.argv[4]) if len(sys.argv) > 4 else 40; bad = 0
    for test, name in (('1', 'transmitter'), ('2', 'receiver'), ('3', 'loop')):
        c = boot(1, 'set pcl0 address=1\ndeposit sr 1000\n', 'ZPLBC0')      # switch 09: no scope loop
        while c.expect([r'SELECT TEST[^\n]*\.\.$', r':\s*$']) == 1: c.send('\r')
        c.send(test + '\r'); c.expect(['HALT', pexpect.TIMEOUT], timeout=secs)
        out = c.before; e = re.findall(r'ERROR[^\r\n]*', out); p = re.findall(r'END PASS #(\d+)', out)
        ok = p and not e; bad += not ok
        print('%s  CZPLBC0 test %s (%s): %s' % ('PASS' if ok else 'FAIL', test, name, e[0] if e else 'passes without error: %s' % (p[-1] if p else 0)))
        c.close(force=True)
    sys.exit(bad != 0)

N = int(sys.argv[4]); secs = int(sys.argv[5]) if len(sys.argv) > 5 else 60; port = 20000 + os.getpid() % 900 * 40
def cmd(c, x, t=8):
    c.send(x + '\r'); c.expect([PROMPT, pexpect.TIMEOUT], timeout=t); return c.before.replace('\r', '')
m = []
for i in range(1, N + 1):
    c = boot(i, 'set pcl0 address=%d\n%sattach pcl0 %d\n' % (i, 'set pcl0 master\n' if i == 1 else '', port), 'ZPLAC0'); c.expect(PROMPT); m.append(c)
for c in m:
    for j in range(1, N + 1): cmd(c, 'ADD %o' % j)
    cmd(c, 'RIB SET')
for c in m: c.send('GO\r')
end = time.time() + secs
while time.time() < end:
    for c in m:
        try: c.read_nonblocking(4000, timeout=.5)
        except pexpect.TIMEOUT: pass
bad = 0
for i, c in enumerate(m, 1):
    c.send('\x03'); c.expect(PROMPT); s = cmd(c, 'STATUS'); e = cmd(c, 'ERRORS'); ok = 'NO ERRORS' in e; bad += not ok
    print('%s  unit %d\n%s%s' % ('PASS' if ok else 'FAIL', i, s[s.find('RCVR'):], e))
for c in m: c.close(force=True)
sys.exit(bad != 0)
