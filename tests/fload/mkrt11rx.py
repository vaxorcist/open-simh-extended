# tests/fload/mkrt11rx.py v1, 2026-12-26 - make an RX01 console floppy image in RT-11 format
# Usage: mkrt11rx.py OUT.rx1 VOLUME DD-MMM-YY NAME.EXT=file [...]
# The image has the physical sector order of a real RX01 (track 0 unused, 2:1
# interleave, 6 sectors skew per track), as SIMH's CS device and FLOAD need it.
import sys,struct
R50=" ABCDEFGHIJKLMNOPQRSTUVWXYZ$.%0123456789"
def r50(s): return [(R50.index(a)*40+R50.index(b))*40+R50.index(c) for a,b,c in zip(*[iter(s)]*3)]
out,vol,date=sys.argv[1:4]
NBLK=494; SEGS=4; first=6+2*SEGS                      # RX01 blocks; directory from block 6
dd,mm,yy=date.split('-'); dw=('JAN FEB MAR APR MAY JUN JUL AUG SEP OCT NOV DEC'.split().index(mm)+1)<<10|int(dd)<<5|int(yy)-72
blk=bytearray(NBLK*512)
# home block (block 1): cluster size, first directory block, version, identification
h=bytearray(512); struct.pack_into('<3H',h,0o722,1,6,r50('V3A')[0])
h[0o730:0o744]=vol.ljust(12).encode(); h[0o744:0o760]=b' '*12; h[0o760:0o774]=b'DECRT11A    '
struct.pack_into('<H',h,0o776,sum(struct.unpack('<255H',h[:510]))&0xffff); blk[512:1024]=h
# one directory segment: header, a permanent entry for each file, one empty entry, end mark
ent=[]; pos=first
for a in sys.argv[4:]:
    n,f=a.split('=',1); d=open(f,'rb').read(); nb=(len(d)+511)//512; base,ext=n.upper().split('.')
    assert len(base)<=6 and len(ext)<=3 and pos+nb<=NBLK,'name or size'
    blk[pos*512:pos*512+len(d)]=d; ent+=[0o2000]+r50(base.ljust(6)+ext.ljust(3))+[nb,0,dw]; print(n,'blocks',pos,'-',pos+nb-1); pos+=nb
ent+=[0o1000]+r50(' EMPTYFIL')+[NBLK-pos,0,0]+[0o4000]
w=[SEGS,0,1,0,first]+ent; struct.pack_into('<%dH'%len(w),blk,6*512,*w)
# logical blocks -> physical sectors
img=bytearray(77*26*128)
for l in range(NBLK*4):
    t,s=divmod(l,26); ps=(s*2+s//13+6*t)%26; o=((t+1)*26+ps)*128; img[o:o+128]=blk[l*128:l*128+128]
open(out,'wb').write(img); print(out,len(img),'bytes, free blocks',NBLK-pos)
