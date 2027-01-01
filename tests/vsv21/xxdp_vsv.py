# open-simh-extended/tests/vsv21/xxdp_vsv.py  v1, 2027-01-01
# DEC's diagnostic CZVSWB0 on the VSV21, automatic tests. See README.txt.
# Environment: PDP11 (simulator), XXDP (disk), DISPLAY; INT=N without interrupts, PASSES, TESTS, FL (flags), INI (more SIMH commands)
import sys,os,re,shutil,pexpect,time,subprocess
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','xxdp'))
os.environ.setdefault('SDL_AUDIODRIVER','dummy')
import xh, drs as D
from xh import *
class XQ(xh.X):
    def __init__(s, ini, cpu='', tag='x', thr='set throttle 5000/1', sim=xh.B):
        d='run/%s'%tag; os.makedirs(d,exist_ok=True); shutil.copy(xh.DISK,d+'/d'); os.chmod(d+'/d',0o644); s.d=d
        open(d+'/i','w').write(cpu+'\n'+ini+'\nset rq enable\nset rq0 enable\nset rq0 rd51\natt -q rq0 d\n'+thr+'\nboot rq0\n')
        s.c=pexpect.spawn(sim,['i'],cwd=d,encoding='latin1',timeout=30); s.log=''; s.hdr=''
        for k in range(8):
            s.hdr+=s.ex([r'YY\) ?: *$',r'CR=Y\) *$',r'\? *$',r'\n\. *$'],20)
            if s.i>=3: break
            s.c.send('N\r' if s.i==1 else '\r')
D.X=XQ
CPU='set cpu 11/73\nset cpu 256k'
INI='set all disabled\nset vsv enable\nset vsv vector=320\nset vsv0 loopback\n'+os.environ.get('INI','')
HW=[('DEVICE ADD','172010'),('VECTOR','320'),('INTERRUPTS',os.environ.get('INT','Y'))]
if __name__=='__main__':
    D.drs('ZVSWB0',INI,HW,CPU,t=int(os.environ.get('T','60')),show=60,passes=int(os.environ.get('PASSES','1')),tests=os.environ.get('TESTS',''),flags=os.environ.get('FL','UAM'))
