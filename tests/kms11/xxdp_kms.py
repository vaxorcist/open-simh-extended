# open-simh-extended/tests/kms11/xxdp_kms.py  v1, 2026-12-30
# DEC's XXDP+ diagnostics on the simulated KMS11.  Needs pexpect and an RL02 image
# with XXDP+ (not in this repository; it is copied, never changed):
#   PDP11=.../BIN/pdp11 XXDP=.../xxdp.rl02 python3 xxdp_kms.py
# CZDMR, CZDMS  M8203 line unit, static tests 1 and 2 (named in the KMS11-P manual)
# CZKCA, C, D   KMC11: registers, memories, NPR, interrupts, control memory, jumps
import sys,os,re
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','xxdp'))
from drs import *
CPU='set cpu 11/40\nset cpu 248k'; INI='set all disabled\nset kms enable\nset kms model=%s'
for p in ('ZDMRE0','ZDMSD0'):
    drs(p,INI%'kms11-p'+'\nset kms0 loopback',[('CSR','160360'),('VECTOR','300'),('PRIORITY','5'),('RUN SWITCH','1')],CPU,t=100,show=0)
for p in ('ZKCAA0','ZKCCA0','ZKCDA0'):
    x=X(INI%'kmc11-a'+'\nset kms vector=300',cpu=CPU,tag=p); x.run(p); o=x.ex([r'(?i)END[^\n]*PASS[^\n]*',r'HALT.*'],60); x.quit()
    print('=====',p,'END PASS' if x.i==0 else 'NO END PASS','| errors in tests:',re.findall(r'TEST NO: (\d+)',o),flush=True)
