# open-simh-extended/tests/xxdp/xh.py  v2, 2026-12-30 (v2: works after SET ALL DISABLED)
# Harness for DEC's XXDP+ diagnostics: boots the disk $XXDP (RL02 image, not in this
# repository; it is copied, never changed) on $PDP11, runs a program and talks to it.
# Needs pexpect.
import pexpect,shutil,time,re,os,sys
B=os.path.abspath(os.environ['PDP11']); DISK=os.environ['XXDP']
class X:
    def __init__(s,ini,cpu='set cpu 11/40 248k',tag='x',thr='set throttle 2000/1',sim=B):
        d='run/%s'%tag; os.makedirs(d,exist_ok=True); shutil.copy(DISK,d+'/d'); os.chmod(d+'/d',0o644); s.d=d
        open(d+'/i','w').write(cpu+'\n'+ini+'\nset rl enable\nset rl0 enable\nset rl0 rl02\natt -q rl0 d\n'+thr+'\nboot rl0\n')
        s.c=pexpect.spawn(sim,['i'],cwd=d,encoding='latin1',timeout=30); s.log=''
        s.hdr=''
        for k in range(6):
            s.hdr+=s.ex([r'YY\) ?: *$',r'CR=Y\) *$',r'\n\. *$'],20)
            if s.i>=2: break
            s.c.send('N\r' if s.i==1 else '\r')
    def ex(s,p,t=30):
        s.i=s.c.expect(p+[pexpect.TIMEOUT,pexpect.EOF],timeout=t); s.to=s.i>=len(p)
        o=s.c.before+('' if s.to else str(s.c.after)); o=o.replace('\r','').replace('\0',''); s.log+=o
        if s.to: s.c.expect([r'(?s).+',pexpect.TIMEOUT],timeout=.1)
        return o
    def run(s,name): s.c.send('R %s\r'%name)
    def send(s,x): s.c.send(x+'\r')
    def sim(s,*cmds):
        s.c.send('\x05'); s.ex(['sim> '],8); o=''
        for x in cmds: s.c.sendline(x); o+=s.ex(['sim> '],8)
        return o
    def quit(s): s.c.close(force=True)
def summary(o,maxl=30):
    # collapse repeated lines, keep the order of first appearance
    n={}; 
    for l in o.split('\n'):
        l=re.sub(r'\s+',' ',l).strip()
        if l: n[l]=n.get(l,0)+1
    return '\n'.join('   %4dx %s'%(c,l[:110]) if c>1 else '        %s'%l[:110] for l,c in list(n.items())[:maxl])
def one(prog,ini,end=r'(?i)END[^\n]{0,12}PASS[^\n]*\n',t=60,answers=(),dis=(),maxl=30,**k):
    x=X(ini,tag=prog,**k); x.run(prog); o=''
    if answers:
        for p,a in answers: o+=x.ex([p],15); x.send(a)
    o+=x.ex([end],t); r='END OF PASS' if not x.to else 'NO END OF PASS in %ds'%t
    print('=== %s: %s'%(prog,r)); print(summary(o,maxl)); 
    if x.to or dis: print(re.sub(r'\n+','\n',x.sim('ex pc,psw',*['ex -m %s'%d for d in dis]))[:2600])
    x.quit(); return o
