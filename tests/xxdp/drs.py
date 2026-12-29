# open-simh-extended/tests/xxdp/drs.py  v2, 2026-12-29 (v2: brk=(address, commands...): corrections at a breakpoint)
# Runs programs with DEC's run-time services (prompt DR>)
from xh import *
import collections
def drs(p,ini,hw,cpu,flags='',t=90,passes=1,sw='N',show=26,tests='',patch=(),brk=None,**k):
    k.pop('n',None)
    x=X(ini,cpu=cpu,tag=p,**k); x.run(p); h=x.ex([r'DR> *$'],30)
    if patch or brk: x.sim(*(tuple(patch)+(('br '+brk[0],) if brk else ()))); x.c.sendline('c'); time.sleep(.3)
    x.send('STA%s/PASS:%d%s'%(tests and '/TESTS:'+tests,passes,flags and '/FLAGS:'+flags)); x.ex([r'\r?\n'],3); o=''
    for n in range(60):
        o+=x.ex([r'\? *$',r'DR> *$',r'sim> $'],t)
        if brk and not x.to and x.i==2 and 'Breakpoint' in o[-400:]:
            for c in brk[1:]: x.c.sendline(c); x.ex(['sim> '],5)
            o=o[:-1]; brk=None; x.c.sendline('c'); continue
        if x.to or x.i: break
        l=o.strip().split('\n')[-1]
        a=next((v for q,v in hw+[('CHANGE HW','Y'),('UNITS','1'),('CHANGE SW',sw)] if re.search(q,l)),''); x.send(a)
    r='NO END' if x.to else ['','back at DR>','HALT'][x.i]; e=re.findall(r'(?m)^ *(\S+ (?:DVC FTL|SYS FTL|HRD|SFT|DEV FTL)[^\n]*)',o)
    print('=====',p,r,'|',len(e),'error messages',collections.Counter(re.findall(r'TST: *(\d+)',o)).most_common(8)); print(summary(o,show),flush=True)
    if x.to: print(re.sub(r'\n+','\n',x.sim('ex pc,psw')))
    open('run/%s/out%s'%(p,k.get('n','')),'a').write(o); x.quit(); return o
