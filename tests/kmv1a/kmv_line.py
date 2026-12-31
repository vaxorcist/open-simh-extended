# open-simh-extended/tests/kmv1a/kmv_line.py  v1, 2026-12-31
# Two KMV1As in one PDP-11, connected with each other over TCP or UDP, exchange
# messages with the test firmware kmvline.mac: HDLC, asynchronous, monosync.
#   PDP11=.../BIN/pdp11 MACRO11=.../macro11 python3 kmv_line.py
import os, subprocess, tempfile, re, sys
HERE = os.path.dirname(os.path.abspath(__file__)); SIM = os.path.abspath(os.environ['PDP11']); M11 = os.environ['MACRO11']
def asm(name):                                  # absolute sections only: {address: byte}
    o = os.path.join(T, name + '.obj'); r = subprocess.run([M11, '-o', o, os.path.join(HERE, name + '.mac')], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout + r.stderr
    d = open(o, 'rb').read(); m = {}; i = 0
    while i < len(d):
        if d[i] == 0: i += 1; continue
        n = d[i+2] | d[i+3] << 8; x = d[i+4:i+n]; i += n + 1
        if x[0] == 4 and any(t & 0o177 not in (7, 8, 0) for t in x[2:3]): sys.exit('relocation in ' + name)
        if x[0] == 3:
            a = x[2] | x[3] << 8
            for b in x[4:]: m[a] = b; a += 1
    lo, hi = min(m), max(m) + 2
    return lo, [m.get(a, 0) | m.get(a + 1, 0) << 8 for a in range(lo, hi & ~1, 2)]
T = tempfile.mkdtemp()
h0, host = asm('kmvhost'); f0, fw = asm('kmvline')
def run(proto, n, speed, udp='', steps=60000000, a=('kmv0', 'kmv1')):
    s = ['set cpu 11/73', 'set cpu 256k', 'set all disabled', 'set kmv enable', 'set kmv devices=2', 'set kmv selftest=off', 'set kmv csr=17760420', 'set kmv vector=300',
         'set throttle 5000/1', 'set kmv0 speed=%d' % speed, 'set kmv1 speed=%d' % speed,
         'att -q kmv0 31201%s,connect=localhost:31202' % udp, 'att -q kmv1 31202%s,connect=localhost:31201' % udp]
    s += ['dep %o %o' % (h0 + 2*i, w) for i, w in enumerate(host)] + ['dep %o %o' % (0o10000 + 2*i, w) for i, w in enumerate(fw)]
    for csr in (0o160420, 0o160440): s += ['dep r1 %o' % csr, 'dep r2 %o' % proto, 'dep r3 %o' % n, 'dep r4 %o' % len(fw), 'go 1000']
    s += ['dep 2000 777', 'dep pc 2000', 'step 20000000', 'dep 17760420 1', 'dep 17760440 1', 'step %d' % steps, 'ex 17760430-17760436', 'ex 17760450-17760456', 'q']
    p = os.path.join(T, 'i'); open(p, 'w').write('\n'.join(s) + '\n')
    o = subprocess.run([SIM, p], capture_output=True, text=True, timeout=600).stdout
    v = [int(x, 8) for x in re.findall(r'177604[35][0246]:\s+(\d+)', o)]
    if len(v) != 8: print(o[-600:]); return
    ok = v == [n, n, 0, 0] * 2
    print('%-22s %6d bit/s%-4s  sent %d %d  received %d %d  bad %d %d (%03o %03o)  %s' % (
        ['HDLC', 'asynchronous 8N1', 'monosync CRC-16', 'asynchronous 7E1'][proto], speed, udp[1:], v[0], v[4], v[1], v[5], v[2], v[6], v[3], v[7], 'ok' if ok else 'FAILED'), flush=True)
if __name__ == '__main__':
    run(0, 200, 19200); run(0, 200, 19200, ',udp')
    run(1, 100, 19200); run(3, 100, 9600); run(2, 100, 19200)
