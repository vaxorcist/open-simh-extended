# open-simh-extended/tests/vsv21/xxdp_vsv_op.py  v1, 2027-01-01
# Operator tests 17 to 22 of CZVSWB0: presses keys and moves the mouse in the window with xdotool. See README.txt.
# The simulator runs at 500K instructions per second: the diagnostic's waiting loops count instructions.
import os,subprocess,time,re,sys
from xxdp_vsv import *
def xd(*a): return subprocess.run(['xdotool']+[str(x) for x in a],capture_output=True,text=True).stdout
def win(): return xd('search','--name','VSV21 0').split()[-1]
x=XQ(INI+'\nset debug -n dbg.txt\nset vsv debug=cmd;packet;serial;dma\nset vsv debug=vkey',cpu=CPU,tag='op',thr='set throttle 500K'); time.sleep(8); x.run('ZVSWB0'); x.ex([r'DR> *$'],60)
def ans(p,a,t=20):
    o=x.ex([p],t); x.send(a); return o
x.send('STA/PASS:1/TESTS:1:2:17:18:19:20:21:22/FLAGS:HOE'); shot=0
for p,a in (('CHANGE HW.*\\? *$','Y'),('UNITS.*\\? *$','1'),('DEVICE ADD.*\\d+ ?\\? *$','172010'),('VECTOR.*\\d+ ?\\? *$','320'),('CHANGE SW.*\\? *$','N')): ans(p,a)
o=''; pics=[0] if len(sys.argv)>1 else list(range(1,9))+[0]; keyed=moused=False
for n in range(80):
    o=x.ex([r'\? *$',r'DR> *$',r'KEY CODES',r'REQUIRED VALUES\)'],25); 
    l=re.sub(r'\n+','\n',o).strip().split('\n'); print('|'.join(l[-3:] if 'GREY' in o else l)[:700],flush=True)
    if x.to: print('TIMEOUT',x.sim('show vsv0 state','ex pc')); x.c.sendline('c'); break
    if x.i==1: break
    if x.i==2:
        time.sleep(1); xd('windowfocus',win()); 
        for k in 'a Return F5 Up KP_1 z'.split(): xd('key',k); time.sleep(.15)
        continue
    if x.i==3:
        time.sleep(1); xd('mousemove',600,500); time.sleep(.3)
        for dx,dy in ((20,0),(0,20),(-10,-5)): xd('mousemove_relative','--',dx,dy); time.sleep(.2)
        for b in (1,2,3): xd('mousedown',b); time.sleep(.2); xd('mouseup',b); time.sleep(.2)
        continue
    q=l[-1]
    if 'PICTURE NUMBER' in q: 
        if shot: x.sim('screenshot %s/pic%d.png'%(os.getcwd(),shot)); x.c.sendline('c'); time.sleep(.2)
        shot=pics.pop(0); x.send(str(shot)); time.sleep(.8)
    elif 'DEVICE TYPE' in q: x.send('0' if moused else '1'); moused=True
    elif 'PORT NUMBER' in q: x.send('4')
    elif 'WISH IT SET' in q: x.send('N')
    elif 'FINISHED' in q: x.send('Y')
    elif 'STILL WANT' in q: x.send('Y')
    else: x.send('Y')
print(x.sim('show vsv0 state')); x.quit()
