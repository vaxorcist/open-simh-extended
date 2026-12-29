#!/usr/bin/env python3
# notes/tests/pcl11/pcl_test.py  v2  (v2, 2026-12-29: test speed, SET PCL SPEED)
# Tests of the PCL11-B (PDP11/pdp11_pcl.c): python3 pcl_test.py <path of pdp11> [test ...]
# Each test runs one to three PDP-11 simulators with small programs, assembled here,
# on one TDM bus and compares the registers and memory they leave behind.
import subprocess, sys, os, tempfile, re, random
SIM = os.path.abspath(sys.argv[1]); want = sys.argv[2:]
TCR,TSR,TSDB,TSBC,TSBA,TMMR,TSCRC = range(0o164200,0o164216,2)
RCR,RSR,RDDB,RDBC,RDBA = range(0o164220,0o164232,2)
LOG,TXB,RXB = 0o4000,0o20000,0o60000
VT,VR = 0o170,0o174
base = 21000 + (os.getpid() % 300) * 100

class Asm:
    def __init__(s, org=0o1000): s.org=org; s.w=[]; s.lab={}; s.fix=[]; s.n=0; s.mem={}; s.logs=[]; s.op(0o12706,0o1000); s.op(0o12705,LOG)
    def pc(s): return s.org+2*len(s.w)
    def op(s,*w): s.w += [x & 0xFFFF for x in w]
    def label(s,l): s.lab[l]=s.pc()
    def br(s,code,l): s.fix.append((len(s.w),l)); s.w.append(code)
    def new(s): s.n+=1; return 'L%d'%s.n
    def mov(s,v,a): s.op(0o12737,v,a)
    def movb(s,v,a): s.op(0o112737,v,a)
    def bis(s,v,a): s.op(0o52737,v,a)
    def bic(s,v,a): s.op(0o42737,v,a)
    def log(s,name,a): s.op(0o13725,a); s.logs.append(name)
    def until(s,mask,a,on=True):                 # wait for a bit
        l=s.new(); s.label(l); s.op(0o32737,mask,a); s.br(0o1400 if on else 0o1000,l)
    def delay(s,n=1):                            # n * 52 ms (5 million instructions/s)
        if n==0: return
        l=s.new(); s.op(0o12703,n*4); s.label(l+'a'); s.op(0o5002); s.label(l); s.op(0o77201); s.op(0o77300|((s.pc()+2-s.lab[l+'a'])//2))
    def halt(s): s.op(0)
    def build(s):
        for i,l in s.fix:
            d=(s.lab[l]-(s.org+2*i+2))//2; assert -128<=d<128; s.w[i]|=d&0xFF
        m=dict(s.mem); m.update({s.org+2*i:x for i,x in enumerate(s.w)}); return m

def reset(p): p.mov(2,TCR); p.mov(2,RCR)
def rx(p,buf,words,func=0o60001): p.mov(-2*words,RDBC); p.mov(buf,RDBA); p.mov(func,RCR)
def tx(p,dest,buf,words,func=0o60001): p.mov(-2*words,TSBC); p.mov(buf,TSBA); p.mov(func|dest<<8,TCR)
def data(n,seed=1): r=random.Random(seed); return [r.randrange(65536) for _ in range(n)]
def put(p,a,d): p.mem.update({a+2*i:x for i,x in enumerate(d)})
TXEND=0o100240; RXEND=0o100240                   # ERR, SUC TXF, SORE / REJ COM

def run(progs, sets=None, dump=(), attach=True, timeout=60, common='', throttle='set throttle 5000/1'):
    """progs: list of Asm; sets: list of SCP lines per machine. Returns (log dict, memory) per machine"""
    global base; base += 40
    d=tempfile.mkdtemp(); ps=[]
    for i,p in enumerate(progs):
        f=os.path.join(d,'m%d.ini'%i)
        with open(f,'w') as o:
            o.write('set cpu 11/44 256k\nset -q pcl enable\nset pcl vector=170\nset pcl0 address=%d\n'%(i+1)+common)
            o.write((sets[i] if sets else ('set pcl0 master\n' if i==0 else ''))+'\n')
            if attach: o.write('attach pcl0 %d\n'%base)
            o.write(throttle+'\n')                         # with throttle no calibration is needed
            for a,v in p.build().items(): o.write('d %o %o\n'%(a,v))
            o.write('go 1000\necho DUMP\n')
            if p.logs: o.write('ex -o %o-%o\n'%(LOG,LOG+2*len(p.logs)-2))
            for a,n in dump: o.write('ex -o %o-%o\n'%(a,a+2*n-2))
            o.write('quit\n')
        ps.append(subprocess.Popen([SIM,f],stdin=subprocess.DEVNULL,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,cwd=d,text=True))
    res=[]
    for i,q in enumerate(ps):
        try: out=q.communicate(timeout=timeout)[0]
        except subprocess.TimeoutExpired:
            for z in ps: z.kill()
            raise AssertionError('machine %d hangs'%i)
        if 'HALT' not in out: raise AssertionError('machine %d: %s'%(i,out[-600:]))
        m={int(a,8):int(v,8) for a,v in re.findall(r'^(\d+):\s+(\d+)',out.split('DUMP')[1],re.M)}
        res.append(({n:m[LOG+2*k] for k,n in enumerate(progs[i].logs)},m))
    return res
def mem(m,a,n): return [m[a+2*i] for i in range(n)]
def eq(got,exp,what):
    if got!=exp: raise AssertionError('%s: %s, expected %s'%(what,*(oct(x) if isinstance(x,int) else x for x in (got,exp))))
def bits(v,on,off,what):
    if (v&on)!=on or v&off: raise AssertionError('%s = %06o, expected on %06o off %06o'%(what,v,on,off))
T={}
def test(f): T[f.__name__]=f; return f

@test
def exerciser():
    "DEC/X11 CXPLAB0: own transmitter to own receiver, cable off, 64 words, interrupt"
    p=Asm(); d=data(64); put(p,TXB,d)
    p.mem[VT]=0o3000; p.mem[VT+2]=0o340                # ISR: BIC #100,TCR; INC @#2000; RTI
    p.mem.update({0o3000+2*i:x for i,x in enumerate((0o42737,0o100,TCR,0o5237,0o2000,2))}); p.mem[0o2000]=0
    p.mov(2,TCR); p.mov(2,RCR); p.op(0o105037,TMMR+1); p.movb(0o21,TMMR+1); p.log('tmmr',TMMR)
    p.mov(0o120000,TCR); p.mov(-1,TSDB); p.until(0o20,TSR); p.bis(0o10000,TSR); p.log('tcr',TCR)
    p.mov(2,RCR); p.mov(2,TCR)
    p.mov(-128,RDBC); p.mov(-128,TSBC); p.mov(RXB,RDBA); p.mov(TXB,TSBA)
    p.mov(0o60001,RCR); p.mov(0o60101|1<<8,TCR); p.op(0o5037,0o177776)
    l=p.new(); p.label(l); p.op(0o5737,0o2000); p.br(0o1400,l)
    p.log('tsr',TSR); p.log('rsr',RSR); p.log('tmmr2',TMMR); p.log('tsba',TSBA); p.log('rdba',RDBA); p.log('tsbc',TSBC); p.log('n',0o2000); p.log('rcr',RCR)
    p.halt(); (l,m),=run([p],sets=[''],dump=[(RXB,65)],attach=False)
    bits(l['tmmr'],0o10400,0o2000,'TMMR'); bits(l['tcr'],0,0o20000,'TCR (SND WD)')
    bits(l['tsr'],0o200,0o100060,'TSR'); bits(l['rsr'],0o200,0o100440,'RSR'); bits(l['tmmr2'],0o400,0o2000,'TMMR')
    eq(mem(m,RXB,64),d,'data'); eq(m[RXB+128],0,'word behind'); eq(l['tsba'],TXB+128,'TSBA'); eq(l['rdba'],RXB+128,'RDBA'); eq(l['tsbc'],0,'TSBC'); eq(l['n'],1,'interrupts')
    eq(l['rcr']>>8&31,1,'identification bits')

def message(n):
    p=Asm(); q=Asm(); d=data(n,n); put(p,TXB,d); reset(p); reset(q)
    rx(q,RXB,n); q.until(RXEND,RSR); q.log('rsr',RSR); q.log('rcr',RCR); q.log('rdba',RDBA); q.delay(20); q.halt()
    tx(p,2,TXB,n,0o160001); p.until(TXEND,TSR); p.log('tsr',TSR); p.log('tcr',TCR); p.delay(); p.halt()
    (a,_),(b,m)=run([p,q],dump=[(RXB,n+1)])
    bits(a['tsr'],0o200,0o100060,'TSR'); bits(b['rsr'],0o200,0o100440,'RSR'); eq(b['rcr']>>8&31,1,'IB')
    eq(mem(m,RXB,n),d,'data of %d words'%n); eq(m[RXB+2*n],0,'word behind'); eq(b['rdba'],RXB+2*n,'RDBA'); bits(a['tcr'],0,0o60001,'TCR')
@test
def messages():
    "two machines, NPR: 1, 2, 63, 64, 65, 127, 128, 129, 256, 257 and 3000 words"
    for n in (1,2,63,64,65,127,128,129,256,257,3000): message(n)

@test
def single_word():
    "option description's example: words by program, one at a time, to a polled receiver"
    p=Asm(); q=Asm(); reset(p); reset(q); d=data(5)
    q.mov(0o20000,RCR)
    for i in range(5):
        q.until(0o400,RSR); q.op(0o13737,RDDB,RXB+2*i); q.mov(0o20000,RCR)
    q.log('rsr',RSR); q.delay(20); q.halt()
    for x in d:
        p.mov(x,TSDB); p.mov(0o120000|2<<8,TCR); p.until(TXEND,TSR); p.log('t%d'%len(p.logs),TSR); p.bic(0o200,TSR)
    p.log('tmmr',TMMR); p.delay(); p.halt()
    (a,_),(b,m)=run([p,q],dump=[(RXB,5)])
    eq(mem(m,RXB,5),d,'data')
    for i in range(5): bits(a['t%d'%i],0o200,0o100060,'TSR %d'%i)
    bits(a['tmmr'],0o4000,0,'TMMR (channel open)'); bits(b['rsr'],0o20,0o100000,'RSR')

@test
def both_ways():
    "two machines send 2000 words to each other at the same time, with interrupts"
    ps=[]
    for i in (0,1):
        p=Asm(); put(p,TXB,data(2000,i)); reset(p)
        for v,a,reg,c in ((VT,0o3000,TCR,0o2000),(VR,0o3100,RCR,0o2002)):
            p.mem[v]=a; p.mem[v+2]=0o340; p.mem[c]=0
            for k,x in enumerate((0o42737,0o100,reg,0o5237,c,2)): p.mem[a+2*k]=x
        rx(p,RXB,2000,0o60101); p.delay(20*i); tx(p,2-i,TXB,2000,0o160101); p.op(0o5037,0o177776)       # machine 1 later: the master must be there
        for c in (0o2000,0o2002): l=p.new(); p.label(l); p.op(0o5737,c); p.br(0o1400,l)
        p.delay(20); p.log('tsr',TSR); p.log('rsr',RSR); p.log('nt',0o2000); p.log('nr',0o2002); p.halt(); ps.append(p)
    r=run(ps,dump=[(RXB,2000)])
    for i in (0,1):
        l,m=r[i]; bits(l['tsr'],0o200,0o100060,'TSR'); bits(l['rsr'],0o200,0o100040,'RSR'); eq((l['nt'],l['nr']),(1,1),'interrupts')
        eq(mem(m,RXB,2000),data(2000,1-i),'data')

@test
def reject():
    "receiver takes the first word and rejects the message"
    p=Asm(); q=Asm(); reset(p); reset(q); put(p,TXB,data(100))
    q.mov(0o20000,RCR); q.until(0o400,RSR); q.op(0o13737,RDDB,RXB); q.mov(0o100000,RCR); q.until(RXEND,RSR); q.log('rsr',RSR); q.delay(20); q.halt()
    tx(p,2,TXB,100,0o160001); p.until(TXEND,TSR); p.log('tsr',TSR); p.log('tmmr',TMMR); p.delay(); p.halt()
    (a,_),(b,m)=run([p,q],dump=[(RXB,1)])
    bits(a['tsr'],0o40,0o100200,'TSR'); bits(b['rsr'],0o40,0o100220,'RSR'); bits(a['tmmr'],0,0o4000,'TMMR'); eq(m[RXB],data(1)[0],'first word')

@test
def truncate():
    "byte count of the receiver too small: BC OFL, then the message is truncated"
    p=Asm(); q=Asm(); reset(p); reset(q); put(p,TXB,data(500))
    rx(q,RXB,100); q.until(RXEND,RSR); q.log('ofl',RSR); q.bic(0o1000,RSR); q.bis(0o100001,RCR); q.until(RXEND,RSR); q.log('rsr',RSR); q.delay(20); q.halt()
    tx(p,2,TXB,500,0o160001); p.until(TXEND,TSR); p.log('tsr',TSR); p.log('tsbc',TSBC); p.delay(); p.halt()
    (a,_),(b,m)=run([p,q],dump=[(RXB,101)])
    bits(b['ofl'],0o101000,0o240,'RSR (BC OFL)'); bits(b['rsr'],0o240,0o100020,'RSR'); bits(a['tsr'],0o240,0o100000,'TSR'); eq(mem(m,RXB,100),data(500)[:100],'data'); eq(m[RXB+200],0,'behind')

@test
def continue_count():
    "BC OFL, and the receiver goes on with a second buffer"
    p=Asm(); q=Asm(); reset(p); reset(q); put(p,TXB,data(500))
    rx(q,RXB,100); q.until(RXEND,RSR); q.bic(0o1000,RSR); q.mov(-800,RDBC); q.mov(RXB+0o2000,RDBA); q.bis(1,RCR); q.until(RXEND,RSR); q.log('rsr',RSR); q.delay(20); q.halt()
    tx(p,2,TXB,500,0o160001); p.until(TXEND,TSR); p.log('tsr',TSR); p.delay(); p.halt()
    (a,_),(b,m)=run([p,q],dump=[(RXB,100),(RXB+0o2000,400)])
    bits(a['tsr'],0o200,0o100040,'TSR'); bits(b['rsr'],0o200,0o100040,'RSR'); eq(mem(m,RXB,100)+mem(m,RXB+0o2000,400),data(500),'data')

@test
def busy():
    "receiver not enabled, and nobody at the address: TDM BUS BUSY without, time out with RETRY IF BUSY"
    p=Asm(); q=Asm(); reset(p); reset(q); q.delay(120); q.halt()
    p.delay(2)
    for dest in (2,9):
        for rib in (0,0o100000):
            p.mov(2,TCR); tx(p,dest,TXB,10,0o60001|rib); p.until(0o100220 if rib else 0o20,TSR)
            if rib: p.until(0o100000,TSR)
            p.log('%d%d'%(dest,rib),TSR); p.log('c%d%d'%(dest,rib),TCR)
    p.halt(); (a,_),_=run([p,q])
    for dest in (2,9):
        bits(a['%d0'%dest],0o20,0o100300,'TSR without RIB'); bits(a['c%d0'%dest],0,0o20001,'TCR'); bits(a['%d32768'%dest],0o102020,0o300,'TSR with RIB')

@test
def receiver_timeout():
    "transmitter stops in the message: receiver times out, the transmitter too"
    p=Asm(); q=Asm(); reset(p); reset(q)
    rx(q,RXB,10); q.until(0o100000,RSR); q.log('rsr',RSR); q.delay(20); q.halt()
    p.mov(-20,TSBC); p.mov(0o1234,TSDB); p.mov(0o120001|2<<8,TCR); p.until(0o100000,TSR); p.log('tsr',TSR); p.log('tmmr',TMMR); p.halt()
    (a,_),(b,m)=run([p,q],dump=[(RXB,1)])
    bits(b['rsr'],0o102000,0o220,'RSR'); bits(a['tsr'],0o110000,0o200,'TSR'); bits(a['tmmr'],0,0o4000,'TMMR'); eq(m[RXB],0o1234,'word')

@test
def nxm():
    "transmitter and receiver address memory that does not exist"
    p=Asm(); q=Asm(); reset(p); reset(q)
    rx(q,0o150000,100,0o60061); q.until(RXEND,RSR); q.delay(); q.log('r1',RSR); q.log('r1a',RDBA); q.bic(0o40000,RSR); q.log('r1c',RSR); q.delay(); q.halt()
    tx(p,2,0o150000,100,0o160061); p.until(TXEND,TSR); p.log('t1',TSR); p.mov(0,TSR); p.log('t1c',TSR)
    p.mov(2,TCR); put(p,TXB,data(100)); tx(p,2,TXB,100,0o160001); p.until(TXEND,TSR); p.log('t2',TSR); p.delay(); p.halt()
    (a,_),(b,m)=run([p,q],common='set cpu 128k\n')
    bits(a['t1'],0o140000,0o200,'TSR NXL'); bits(a['t1c'],0,0o140000,'TSR after clear'); bits(b['r1'],0o140000,0o220,'RSR NXL'); eq(b['r1a'],0o150000,'RDBA'); bits(b['r1c'],0,0o140000,'RSR after clear'); bits(a['t2'],0o110000,0o200,'TSR, receiver has the error')

@test
def tx_init():
    "TX INIT within a message: the receiver gets TXM ERR at once; the next message is complete"
    p=Asm(); q=Asm(); reset(p); reset(q); put(p,TXB,data(200))
    rx(q,RXB,100); q.until(RXEND,RSR); q.log('r1',RSR); q.mov(2,RCR); rx(q,RXB+0o2000,200); q.until(RXEND,RSR); q.log('r2',RSR); q.delay(20); q.halt()
    p.mov(-200,TSBC); p.mov(0o1234,TSDB); p.mov(0o120001|2<<8,TCR); p.until(0o4000,TMMR); p.mov(2,TCR)
    p.delay(3); tx(p,2,TXB,200,0o160001); p.until(TXEND,TSR); p.log('tsr',TSR); p.delay(); p.halt()
    (a,_),(b,m)=run([p,q],dump=[(RXB+0o2000,200)])
    bits(b['r1'],0o110000,0o2220,'RSR'); bits(b['r2'],0o200,0o100000,'RSR'); bits(a['tsr'],0o200,0o100000,'TSR'); eq(mem(m,RXB+0o2000,200),data(200),'data')

@test
def no_master():
    "no TDM bus master: MASTER DOWN; then the program sets MASTER"
    p=Asm(); q=Asm(); reset(p); reset(q); d=data(64); put(p,TXB,d); rx(q,RXB,64); q.until(RXEND,RSR); q.log('rsr',RSR); q.delay(20); q.halt()
    p.delay(2); tx(p,2,TXB,64); p.until(TXEND,TSR); p.log('t1',TSR); p.movb(0o21,TMMR+1); p.log('tmmr',TMMR); p.mov(2,TCR); tx(p,2,TXB,64,0o160001); p.until(TXEND,TSR); p.log('t2',TSR); p.delay(); p.halt()
    (a,_),(b,m)=run([p,q],sets=['',''],dump=[(RXB,64)]); bits(a['t1'],0o104000,0o220,'TSR'); bits(a['tmmr'],0o400,0,'TMMR'); bits(a['t2'],0o200,0o100000,'TSR'); eq(mem(m,RXB,64),d,'data')

@test
def secondary():
    "the master disappears: the secondary takes over, NOW MASTER, interrupt; and still works"
    p=Asm(); q=Asm(); r=Asm(); reset(p); p.delay(50); p.halt(); reset(r)
    q.mem[VT]=0o3000; q.mem[VT+2]=0o340; q.mem[0o2000]=0
    for k,x in enumerate((0o42737,0o100,TCR,0o5237,0o2000,2)): q.mem[0o3000+2*k]=x
    reset(q); q.delay(15); q.log('before',TMMR); q.mov(0o100,TCR); q.op(0o5037,0o177776); l=q.new(); q.label(l); q.op(0o5737,0o2000); q.br(0o1400,l)
    q.log('after',TMMR); q.op(0o142737,4,TMMR+1); put(q,TXB,data(300)); tx(q,3,TXB,300,0o160001); q.until(TXEND,TSR); q.log('tsr',TSR); q.log('end',TMMR); q.delay(); q.halt()
    rx(r,RXB,300); r.until(RXEND,RSR); r.log('rsr',RSR); r.delay(20); r.halt()
    _,(b,_),(c,m)=run([p,q,r],sets=['set pcl0 master','set pcl0 secondary',''],dump=[(RXB,300)])
    bits(b['before'],0o1000,0o2400,'TMMR before'); bits(b['after'],0o2400,0o1000,'TMMR after'); bits(b['end'],0o400,0o3000,'TMMR'); bits(b['tsr'],0o200,0o100000,'TSR'); eq(mem(m,RXB,300),data(300),'data')

@test
def address_silo():
    "master's address silo without address 2: no timeslice, time out; with it: works"
    p=Asm(); q=Asm(); reset(p); reset(q)
    p.op(0o152737,0o40,TMMR+1); p.log('clr',TMMR); p.movb(1,TMMR); p.movb(3,TMMR); p.log('sil',TMMR); p.op(0o142737,0o20,TMMR+1); p.log('off',TMMR)
    rx(p,RXB,10); p.delay(116); p.op(0o152737,0o20,TMMR+1); p.movb(2,TMMR); p.op(0o142737,0o20,TMMR+1); p.until(RXEND,RSR); p.log('rsr',RSR); p.delay(20); p.halt()
    put(q,TXB,data(10)); q.delay(20); tx(q,1,TXB,10,0o160001); q.until(TXEND,TSR); q.log('t1',TSR)
    q.label('again'); q.mov(2,TCR); tx(q,1,TXB,10,0o160001); q.until(TXEND,TSR); q.op(0o105737,TSR); q.br(0o100000,'again'); q.log('t2',TSR); q.halt()
    (a,m),(b,_)=run([p,q],dump=[(RXB,10)])
    bits(a['clr'],0o50000,0o100000,'TMMR cleared'); bits(a['sil'],0o140001,0o2,'TMMR loaded'); bits(a['off'],0,0o10000,'TMMR'); bits(b['t1'],0o102000,0o200,'TSR'); bits(b['t2'],0o200,0o100000,'TSR'); eq(mem(m,RXB,10),data(10),'data')

@test
def silos():
    "maintenance: the silos hold 64 words, OVERRUN, order of the words"
    p=Asm(); p.mov(2,TCR); p.mov(2,RCR)
    p.op(0o12704,65); p.label('a'); p.op(0o10437,TSDB); p.op(0o5304); p.br(0o1000,'a'); p.log('t',TSR); p.log('bc',TSBC)
    p.mov(0,TSR); p.mov(0o200,TCR); p.op(0o12704,64); p.op(0o12701,RXB); p.label('b'); p.op(0o13721,TSDB); p.op(0o5304); p.br(0o1000,'b'); p.log('te',TCR)
    p.mov(0o200,RCR); p.op(0o12704,64); p.label('c'); p.op(0o10437,RDDB); p.op(0o5304); p.br(0o1000,'c'); p.log('rf',RCR)
    p.mov(0,RCR); p.op(0o12704,64); p.label('d'); p.op(0o13721,RDDB); p.op(0o5304); p.br(0o1000,'d'); p.log('re',RSR)
    for a in (0o164216,0o164232,0o164236): p.log(oct(a),a)
    p.halt(); (l,m),=run([p],dump=[(RXB,128)],attach=False)
    bits(l['t'],0o101000,0o400,'TSR'); eq(l['bc'],128,'TSBC'); bits(l['te'],0o200,0o10,'TCR'); bits(l['rf'],0,0o10,'RCR'); bits(l['re'],0,0o100400,'RSR')
    eq(mem(m,RXB,128),list(range(65,1,-1))+list(range(64,0,-1)),'silo contents'); eq([l[k] for k in l if k[:2]=='0o'],[0,0,0],'unused registers')

@test
def reset_master():
    "BUS INIT clears MASTER set by program, but not the switch"
    for sw,on in (('',0),('set pcl0 master',0o400)):
        p=Asm(); p.movb(0o21,TMMR+1); p.log('a',TMMR); p.op(5); p.log('b',TMMR); p.halt(); (l,_),=run([p],sets=[sw],attach=False)
        bits(l['a'],0o400,0,'TMMR'); bits(l['b'],0o10000|on,0o400&~on,'TMMR after RESET')

@test
def vax():
    "VAX-11/780 and PDP-11 send 250 words to each other, on the VAX through Unibus map registers"
    global base; base+=40
    vs=os.path.join(os.path.dirname(SIM),'vax780')
    if not os.path.exists(vs): return
    import struct
    IO=0x2013E000; w=250; c=b''
    def movw(v,o): return b'\xb0\x8f'+struct.pack('<H',v&0xFFFF)+b'\x9f'+struct.pack('<I',IO+(o&0o17777))
    def movl(v,a): return b'\xd0\x8f'+struct.pack('<I',v)+b'\x9f'+struct.pack('<I',a)
    def wait(m,o): return b'\xb3\x8f'+struct.pack('<H',m)+b'\x9f'+struct.pack('<I',IO+(o&0o17777))+b'\x13\xf5'   # BITW, BEQL
    c+=movl(0x80000010,0x20006800)+movl(0x80000020,0x20006804)       # map: 0 -> 2000, 200 -> 4000 (hex)
    c+=movw(2,TCR)+movw(2,RCR)+movw(-2*w,RDBC)+movw(0x200,RDBA)+movw(0o60001,RCR)
    c+=movw(-2*w,TSBC)+movw(0,TSBA)+movw(0o160001|1<<8,TCR)+wait(TXEND,TSR)+wait(RXEND,RSR)
    c+=b'\xb0\x9f'+struct.pack('<I',IO+(TSR&0o17777))+b'\x9f'+struct.pack('<I',0x1800)
    c+=b'\xd0\x8f'+struct.pack('<I',2500000)+b'\x50\xf5\x50\xfd\x00'     # stay a little: SOBGTR R0,. ; HALT
    d=tempfile.mkdtemp(); f=os.path.join(d,'v.ini'); mine=data(w,7); his=data(w,8)
    with open(f,'w') as o:
        o.write('set pcl enable\nset pcl0 address=2\nattach pcl0 %d\nset throttle 5000/1\n'%base)
        for i,b in enumerate(c): o.write('d -b %x %x\n'%(0x1000+i,b))
        for i,x in enumerate(mine): o.write('d -w %x %x\n'%(0x2000+2*i,x))
        o.write('go 1000\necho DUMP\nex -w 1800\nex -w 4000-%x\nquit\n'%(0x4000+2*w-2))
    p=Asm(); put(p,TXB,his); reset(p); rx(p,RXB,w); p.delay(30); tx(p,2,TXB,w,0o160001); p.until(TXEND,TSR); p.until(RXEND,RSR); p.log('tsr',TSR); p.log('rsr',RSR); p.delay(10); p.halt()
    base-=40
    q=subprocess.Popen([vs,f],stdin=subprocess.DEVNULL,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    try: (l,m),=run([p],dump=[(RXB,w)]); out=q.communicate(timeout=30)[0]
    except subprocess.TimeoutExpired: raise AssertionError('VAX hangs')
    finally: q.kill()
    v={int(a,16):int(x,16) for a,x in re.findall(r'^([0-9A-F]+):\s+([0-9A-F]+)',out.split('DUMP')[1],re.M)}
    bits(l['tsr'],0o200,0o100060,'TSR'); bits(l['rsr'],0o200,0o100040,'RSR'); bits(v[0x1800],0o200,0o100060,'TSR of the VAX')
    eq(mem(m,RXB,w),mine,'data from the VAX'); eq([v[0x4000+2*i] for i in range(w)],his,'data to the VAX')

def rate(exp, speed, sender=0, addr=None, silo=(), attach=True, words=3000):
    """KB/s of messages one after the other for about 5 s, by the host's clock (times in the
    debug output); the first 2 s do not count.  Only machine 0, the master, has SET PCL SPEED.
    addr: TDM addresses of the machines; silo: address silo of the master"""
    n=2 if attach else 1; addr=addr or (1,2)[:n]; ps=[Asm() for _ in range(n)]
    words=min(words,int(exp*250)); k=max(4,int(5*exp*1000/(2*words)))
    for q in ps: reset(q)
    if silo:
        ps[0].movb(0o60,TMMR+1)                          # CLR ADR, AUT ADR
        for a in silo: ps[0].movb(a,TMMR)
        ps[0].movb(1,TMMR+1); ps[0].movb(1,TMMR+1)       # AUT ADR off, MASTER on
    tm=ps[sender]; rc=ps[1-sender] if attach else tm; d=data(words,7); put(tm,TXB,d)
    def loop(p,body):
        p.mov(k,0o2100); p.label('go'); body(); p.op(0o5337,0o2100); p.br(0o1000,'go')
    def recv(): rx(rc,RXB,words)
    def rend(): rc.until(RXEND,RSR); rc.bic(0o200,RSR)
    def send(): tx(tm,addr[1-sender] if attach else addr[0],TXB,words,0o160001); tm.until(TXEND,TSR); tm.bic(0o200,TSR)
    if attach:
        loop(rc,lambda:(recv(),rend())); rc.delay(300); rc.halt()
        tm.delay(600); loop(tm,send)
    else: tm.delay(600); loop(tm,lambda:(recv(),send(),rend()))
    tm.delay(300); tm.halt(); f=tempfile.mktemp(); dbg='\nset debug -t %s%%d\nset pcl debug=tdm'%f
    r=run(ps,sets=['set pcl0 address=%d\nset pcl0 master\nset pcl speed=%d'%(addr[0],speed)+dbg%0]+['set pcl0 address=%d'%a+dbg%(i+1) for i,a in enumerate(addr[1:])],
          dump=[(RXB,words)],attach=attach,timeout=90,throttle='set cpu noidle')   # throttle sleeps 1 ms: too slow
    eq(mem(r[1-sender if attach else 0][1],RXB,words),d,'data')
    q=[]
    for m in re.finditer(r'(\d+):(\d+):([\d.]+)[^\n]*transmitter channel closed, TSR=(\d+)',open(f+str(sender)).read()):
        bits(int(m[4],8),0o200,0o100060,'TSR'); q.append(int(m[1])*3600+int(m[2])*60+float(m[3]))
    for i in range(n): os.remove(f+str(i))
    eq(len(q),k,'messages'); q=[x for x in q if x>=q[0]+2]
    return 2*words*(len(q)-1)/1000/(q[-1]-q[0])

@test
def speed():
    "SET PCL SPEED: rates of DEC's table 1.1, own receiver, both directions, address gaps, address silo"
    S=(1,2,1,3,1,4,1,2,1,2,3,1,2,3,2,1,4,1,2,1,3)[:20]; bad=[]
    for what,exp,a in (('1000 KB/s, 1 unit',500,dict(speed=1000,attach=False)),('400 KB/s, 1 unit',200,dict(speed=400,attach=False)),
                       ('1000 KB/s, 2 units',500,dict(speed=1000)),('500 KB/s, sender is not the master',250,dict(speed=500,sender=1)),
                       ('1000 KB/s, highest address 8',125,dict(speed=1000,addr=(1,8))),('800 KB/s, 16, sender not the master',50,dict(speed=800,addr=(1,16),sender=1)),
                       ('10 KB/s, 2 units',5,dict(speed=10)),('address silo, 9 of 20 timeslices',1000*S.count(1)/20,dict(speed=1000,silo=S))):
        k=rate(exp,**a); ok=0.85*exp<k<1.12*exp; print('      %-38s %7.1f KB/s, expected %5.1f %s'%(what,k,exp,'' if ok else '***'),flush=True)
        if not ok: bad.append(what)
    if bad: raise AssertionError('wrong rate: '+'; '.join(bad))

if __name__=='__main__':
    bad=0
    for n,f in T.items():
        if want and n not in want: continue
        try: f(); print('PASS  %-17s %s'%(n,f.__doc__),flush=True)
        except AssertionError as e: bad+=1; print('FAIL  %-17s %s\n      %s'%(n,f.__doc__,e),flush=True)
    sys.exit(bad!=0)
