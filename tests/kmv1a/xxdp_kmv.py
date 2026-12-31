# open-simh-extended/tests/kmv1a/xxdp_kmv.py  v1, 2026-12-31
# DEC's XXDP diagnostics on the simulated KMV1A.  Needs pexpect and a disk image
# (MSCP) with XXDP V2.5, not in this repository; it is copied, never changed:
#   PDP11=.../BIN/pdp11 XXDP=.../xxdp-v25-du.dsk python3 xxdp_kmv.py [program ...]
# VKMA  logic: registers, RAM, DMA, interrupts    VKMB  line controller, clocks, modem signals
# VKMC  functional: HDLC and SDLC frames with DEC's own firmware for the board
import sys, os, re, shutil, pexpect
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'xxdp'))
import xh, drs as D
from xh import *

class XQ(xh.X):                                 # boots from RQ0
    def __init__(s, ini, cpu='', tag='x', thr='set throttle 5000/1', sim=xh.B):
        d = 'run/%s' % tag; os.makedirs(d, exist_ok=True); shutil.copy(xh.DISK, d+'/d'); os.chmod(d+'/d', 0o644); s.d = d
        open(d+'/i', 'w').write(cpu+'\n'+ini+'\nset rq enable\nset rq0 enable\nset rq0 rd51\natt -q rq0 d\n'+thr+'\nboot rq0\n')
        s.c = pexpect.spawn(sim, ['i'], cwd=d, encoding='latin1', timeout=30); s.log = ''; s.hdr = ''
        for k in range(8):
            s.hdr += s.ex([r'YY\) ?: *$', r'CR=Y\) *$', r'\? *$', r'\n\. *$'], 20)
            if s.i >= 3: break
            s.c.send('N\r' if s.i == 1 else '\r')
D.X = XQ
CPU = 'set cpu 11/73\nset cpu 256k'
INI = 'set all disabled\nset kmv enable\nset kmv csr=17760420\nset kmv vector=300\nset kmv0 loopback\nset kmv rate=%s' % os.environ.get('RATE', '12')
HW = [('VECTOR', '300'), ('PRIORITY', '4'), ('CSR', '160420'), (r'PDP11/23|^0=NO,1=YES', '0'), (r'LOOP ?BACK', '1')]
if __name__ == '__main__':
    for p in sys.argv[1:] or ('VKMAC0', 'VKMBC0', 'VKMCA1'):
        D.drs(p, INI, HW, CPU, t=500, show=60, passes=int(os.environ.get('PASSES', '1')))
