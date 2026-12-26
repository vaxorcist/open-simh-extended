# tests/fload/lastsector.py v1, 2026-12-26 - FLOAD of a file that fills the RX01 to its last sector (known issue 255)
# Usage: lastsector.py <vax780>
# Checks: the file is loaded completely and unchanged; a file whose directory
# entry goes one block past the end of the floppy is still refused.
import os,re,struct,subprocess,sys,tempfile
sim=os.path.abspath(sys.argv[1]); mk=os.path.join(os.path.dirname(os.path.abspath(__file__)),'mkrt11rx.py')
N=480                                                 # blocks 14-493, the rest of the floppy
with tempfile.TemporaryDirectory() as d:
    data=os.urandom(N*512); open(d+'/big','wb').write(data)
    subprocess.run([sys.executable,mk,d+'/ok.rx1','TEST','26-DEC-78','BIG.EXE=%s/big'%d],check=True)
    img=bytearray(open(d+'/ok.rx1','rb').read())       # second image: one block more in the directory
    l=6*4; t,s=divmod(l,26); o=((t+1)*26+(s*2+s//13+6*t)%26)*128
    assert struct.unpack_from('<H',img,o+18)[0]==N; struct.pack_into('<H',img,o+18,N+1); open(d+'/bad.rx1','wb').write(img)
    def run(f,extra=''):
        open(d+'/t.ini','w').write('att -e cs0 %s\nfload big.exe 0\n%sexit\n'%(f,extra))
        return subprocess.run([sim,'t.ini'],cwd=d,capture_output=True,text=True,timeout=120).stdout
    a=run('ok.rx1','ex 0-%X\n'%(N*512-4)); mem=b''.join(struct.pack('<I',int(x,16)) for x in re.findall(r'^[0-9A-F]+:\s+([0-9A-F]{8})\s*$',a,re.M))
    ok1='LOAD DONE, %08X BYTES LOADED'%(N*512) in a and mem==data
    ok2='Format error' in run('bad.rx1')
    print('file up to the last sector:','PASS' if ok1 else 'FAIL'); print('file past the end refused: ','PASS' if ok2 else 'FAIL'); sys.exit(not(ok1 and ok2))
