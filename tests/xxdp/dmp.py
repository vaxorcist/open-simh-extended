# open-simh-extended/tests/xxdp/dmp.py  v1, 2026-12-29
# Example: DEC's functional tests (CZDMT) 8-34 on the DMP11, and on the DMV11 without
# the step that starts the board's firmware (patched in memory only).
#   XXDP=<disk> PDP11=<BIN/pdp11> python3 dmp.py
from drs import *
def hw(opt, csr): return [('SELECT OPTION', opt), ('CSR ADDR', csr), ('VECTOR ADDR', '300'), ('PRIORITY', '5'), ('TURNAROUND', '0'), ('INTERFACE TYPE', '2')]
fast = 'set cpu noidle'
drs('ZDMTC0', 'set dz disable\nset dmp enable\nset dmp vector=300\natt dmp0 loopback\n', hw('0', '160260'), 'set cpu 11/40 256k', t=170, show=99, tests='8-34', thr=fast)
drs('ZDMTC0', 'set dz disable\nset xq disable\nset dmv enable\nset dmv address=17760020\nset dmv vector=300\natt dmv0 loopback\n', hw('1', '160020'), 'set cpu 11/23+ 256k',
    t=170, show=99, tests='8-34', thr=fast, patch=('d 4740 000420',))
