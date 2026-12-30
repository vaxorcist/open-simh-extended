# open-simh-extended/tests/kms11/kms_test.py  v1, 2026-12-30
# Test of the simulated KMS11 with small microprograms written for it: a message
# goes from memory through the line unit and the network (TCP) to another line and
# back into memory, with NPR transfers and an interrupt request at the end.
#
#   PDP11=.../BIN/pdp11 python3 kms_test.py
#
# B    KMS11-B, HDLC frame from line 0 to line 1 of one KMS11
# P    KMS11-P, HDLC frame from the first KMS11 to the second one
# PC   KMS11-P, byte protocol with CRC-16 and sync characters 226
import pexpect,re,os,sys,random,time
SIM=os.path.abspath(os.environ['PDP11']); os.makedirs('run',exist_ok=True)
I,IBUS,MEM,BRG,IBS=0,1,2,3,5                            # sources of the KMC11
ALW,CC,ZZ,B0,B1,B4,B7=1,2,3,4,5,6,7                     # branch conditions
class Asm:
    def __init__(s): s.w=[]; s.lab={}; s.fix=[]
    def L(s,n): s.lab[n]=len(s.w)
    def e(s,x): s.w.append(x)
    def li(s,v): s.e(1<<8|(v&255))                      # BRG <- constant
    def inp(s,r): s.e(IBUS<<13|1<<8|r<<4)               # BRG <- IBUS r
    def ins(s,r): s.e(IBS<<13|1<<8|r<<4)                # BRG <- IBUS* r
    def alu(s,f,sp,d): s.e(BRG<<13|d<<8|f<<4|sp)        # d (1 BRG, 6 SP) <- SP f BRG
    def st(s,sp): s.alu(0o11,sp,6)                      # SP <- BRG
    def ld(s,sp): s.alu(0o10,sp,1)                      # BRG <- SP
    def out(s,r): s.e(BRG<<13|4<<8|0o11<<4|r)           # OBUS r <- BRG
    def outs(s,r): s.e(BRG<<13|2<<8|0o11<<4|r)          # OBUS* r <- BRG
    def o(s,r,v): s.li(v); s.out(r)
    def os(s,r,v): s.li(v); s.outs(r)
    def nop(s): s.e(0)
    def br(s,c,n): s.fix.append((len(s.w),n)); s.e(4<<13|c<<8)
    def words(s):
        for a,n in s.fix: t=s.lab[n]; s.w[a]|=(t&0o1400)<<3|t&255
        assert len(s.w)<1024
        return s.w
# SP 1 sender's state, 2/3 bytes left - 1, 4/5 send address, 6/7 receive address,
#    8/9 count, 10 status, 11 data, 12 role, 13 flags to send
def start(a):       # SEL0 go 200, sends 1, receives 2; SEL2 length - 1; SEL4, SEL6 addresses
    a.L('wait'); a.ins(0); a.br(B7,'go'); a.br(ALW,'wait')
    a.L('go'); a.st(12)
    for r in (2,3,4,5,6,7): a.ins(r); a.st(r)
    a.li(0)
    for sp in (1,8,9,10): a.st(sp)
    a.li(3); a.st(13)
def inc(a,lo): a.li(1); a.alu(0,lo,6); a.li(0); a.alu(1,lo+1,6)
def left(a): a.li(1); a.alu(0o16,2,6); a.li(0); a.alu(2,3,6)    # C = 0: that was the last one
def fetch(a):                                           # SP11 <- next byte, C as in left
    a.ld(4); a.out(4); a.ld(5); a.out(5); a.os(8,1)     # IN BA, NPR RQ
    a.L('fw'); a.ins(8); a.br(B0,'fw')
    a.ld(4); a.br(B0,'odd'); a.inp(0); a.br(ALW,'f2'); a.L('odd'); a.inp(1); a.L('f2'); a.st(11)
    inc(a,4); left(a)
def store(a):                                           # SP11 -> memory
    a.ld(11); a.out(2); a.ld(6); a.out(6); a.ld(7); a.out(7); a.os(8,0o221)
    a.L('sw'); a.ins(8); a.br(B0,'sw')
    inc(a,6); inc(a,8)
def done(a):                                            # SEL2 status, SEL4 count, interrupt XX4
    a.L('done'); a.ld(10); a.outs(2); a.ld(8); a.outs(4); a.ld(9); a.outs(5)
    a.os(9,0o300); a.L('hang'); a.br(ALW,'hang')
def prog_b():
    a=Asm(); start(a)
    for l in (0,0o20):
        a.o(9,l); a.o(10,1); a.nop(); a.nop(); a.o(9,l); a.o(10,0o260); a.nop(); a.o(8,0)  # reset, mode
        a.o(12,0o21)                                    # both enabled, modem clock
    def wr(r): a.o(9,0); a.o(10,r<<5|0o20); a.nop()     # write a chip register of line 0
    def rd(r): a.o(9,0o20); a.o(10,r<<5); a.nop(); a.nop()
    wr(3); a.o(8,1); wr(2); a.o(8,0)                    # TSOM
    a.L('loop'); a.o(9,0); a.inp(0o13); a.br(B4,'tx')
    a.L('rx'); a.o(9,0o20); a.inp(0o13); a.br(B1,'rs'); a.br(B0,'rd'); a.br(ALW,'loop')
    a.L('rs'); rd(1); a.inp(8); a.st(10); a.o(9,0o20); a.inp(0o13); a.br(B0,'rd'); a.br(ALW,'done')
    a.L('rd'); rd(0); a.inp(8); a.st(11); store(a); a.ld(10); a.br(B1,'done'); a.br(ALW,'loop')
    a.L('tx'); a.ld(1); a.br(B1,'flag'); a.br(B4,'data'); a.br(B0,'end')
    a.alu(7,13,6); a.br(ZZ,'first')
    a.L('flag'); wr(2); a.o(8,0); a.br(ALW,'rx')
    a.L('first'); wr(3); a.o(8,0); a.li(0o20); a.st(1)
    a.L('data'); fetch(a); a.br(CC,'more')
    wr(3); a.o(8,2); a.li(1); a.st(1)                   # TEOM comes with the last byte
    a.L('more'); wr(2); a.ld(11); a.out(8); a.br(ALW,'rx')
    a.L('end'); wr(3); a.o(8,1); a.li(2); a.st(1); a.br(ALW,'flag')
    done(a); return a.words()
def prog_p(cop):
    a=Asm(); start(a)
    a.o(0o14,2); a.o(0o15,0o226); a.o(0o16,0); a.o(0o14,0o16)   # sync character: AX2-15
    a.L('ax'); a.inp(0o14); a.br(B7,'axd'); a.br(ALW,'ax'); a.L('axd'); a.o(0o14,0)
    a.o(0o17,0o11 if cop else 0); a.o(0o13,0o100)       # mode, DTR
    a.ld(12); a.br(B1,'rx')
    for i in range(6 if cop else 3): a.o(0o11,1); a.o(0o10,0)    # SOM
    a.L('tx'); a.inp(0o11); a.br(B4,'tr'); a.br(ALW,'tx')
    a.L('tr'); fetch(a); a.ld(11); a.out(0o10); a.br(CC,'tx')
    for i in range(3):                                  # EOM, when the silo has room
        a.L('eom%d'%i); a.inp(0o11); a.br(B4,'eok%d'%i); a.br(ALW,'eom%d'%i); a.L('eok%d'%i); a.o(0o11,2); a.o(0o10,0)
    a.br(ALW,'done')
    a.L('rx'); a.inp(0o12); a.br(B4,'rr'); a.br(ALW,'rx')
    a.L('rr'); a.st(10); a.inp(0o10); a.st(11); store(a)
    if cop: left(a); a.br(CC,'rx')
    else: a.ld(10); a.br(B1,'done'); a.br(ALW,'rx')
    done(a); return a.words()
class Sim:
    def __init__(s,model,n,words,port,extra=()):
        ini=['set cpu 11/70','set cpu 4m','set all disabled','set kms ena','set kms model=%s'%model,'set kms devices=%d'%n]+list(extra)
        ini+=['dep kms cram[%d] %o'%(i,w) for i,w in enumerate(words)]
        ini+=['dep 1000 777','dep pc 1000','dep psw 340','step 1',
              'att kms0 %d,connect=localhost:%d'%(port,port+1),'att kms1 %d,connect=localhost:%d'%(port+1,port)]
        open('run/i','w').write('\n'.join(ini)+'\n')
        s.c=pexpect.spawn(SIM,['run/i'],encoding='latin1',timeout=60); s.c.delaybeforesend=None; s.c.expect('sim> '); s.log=s.c.before
        for i in range(100):                            # until both ends are connected
            s('step 1000000'); time.sleep(.02)
            if s('sh kms con').count(' Connected ')==2: break
        s.B=int(re.search(r'address=(\d+)',s('sh kms'))[1],8)
    def __call__(s,x): s.c.sendline(x); s.c.expect('sim> '); return s.c.before
    def ex(s,a): return int(re.search(r':\s+([0-7]+)',s('ex %o'%a))[1],8)
    def dep(s,a,v): s('dep %o %o'%(a,v))
def test(name,msg,port,extra=()):
    two=name!='B'
    if two:     # the second KMS11 needs the program, too: loaded through its registers
        w=prog_p(name=='PC'); x=Sim('kms11-p',2,w,port,extra)
        l=[]
        for i,v in enumerate(w):
            for r,d in ((0,0o2000),(4,i),(6,v),(0,0o22000),(0,0)): l.append('dep %o %o'%(x.B+0o20+r,d))
        open('run/j','w').write('\n'.join(l)+'\n'); x('do run/j')
    else: x=Sim('kms11-b',1,prog_b(),port,extra)
    for i in range(0,len(msg)+1,2):
        m=(msg+b'\0\0')[i:i+2]; x.dep(0o10000+i,m[0]|m[1]<<8)
    for u,role in ((1,2),(0,1)) if two else ((0,3),):
        b=x.B+u*0o20
        x.dep(b,0o40000); x.dep(b,0); x.dep(b+2,(len(msg)-1)|0); x.dep(b+4,0o10000); x.dep(b+6,0o40001 if len(msg)&1 else 0o40000)
        x.dep(b,0o100200|role)
    x('step 200000'); b=x.B+(0o20 if two else 0)
    for i in range(400):
        x('step 200000')
        if (i&7)==7 and x.ex(b+4)==len(msg): break
    n=x.ex(b+4); st=x.ex(b+2); r=bytearray(); o=len(msg)&1
    for i in range(0,len(msg)+o+1,2): v=x.ex(0o40000+i); r+=bytes((v&255,v>>8))
    r=bytes(r[o:o+len(msg)]); irq=re.search(r':\s+(\d)',x('ex kms int'))[1]
    good=(st&0o222==2) if name=='B' else (st&3==2) if name=='P' else (st&1==1)
    ok=r==msg and n==len(msg) and irq=='1' and good
    print('%-3s %5d bytes: %s   count %d, status %03o, interrupt %s'%(name,len(msg),'pass' if ok else 'FAIL',n,st,irq),flush=True)
    if not ok and '-v' in sys.argv: print(msg[:60],r[:60],x('sh kms con')[-300:],x('ex kms state')if 0 else x('ex kms pc[0:3]'))
    x.c.close(force=True); return ok
if __name__=='__main__':
    random.seed(11); p=7100; ok=True
    for name in [a for a in sys.argv[1:] if a in ('B','P','PC')] or ('B','P','PC'):
        for n in (2,3,64,65,1024):
            m=bytes(random.choice((0,255,126,125,random.randrange(256))) for i in range(n))
            if name=='PC': m=b'\x01'+m[1:]              # not a sync character
            ok&=test(name,m,p); p+=2
    print('all passed' if ok else 'ERRORS')
