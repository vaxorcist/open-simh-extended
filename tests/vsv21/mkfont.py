# open-simh-extended/tests/vsv21/mkfont.py  v1: generator of PDP11/pdp11_vsv_font.h
# Takes the 6x10 characters of the public domain font "misc-fixed" and adds own line drawing characters.
import gzip,struct,glob,io,sys
f=[x for x in glob.glob('x/usr/share/fonts/X11/misc/6x10*') if 'ISO8859-1.' in x or x.endswith('6x10.pcf.gz')][0]
d=gzip.open(f).read(); n=struct.unpack('<I',d[4:8])[0]; T={}
for i in range(n):
    t,fm,sz,of=struct.unpack('<4I',d[8+16*i:24+16*i]); T[t]=(fm,sz,of)
def tab(t):
    fm,sz,of=T[t]; e='>' if d[of]&4 or struct.unpack('<I',d[of:of+4])[0]&4 else '<'; return struct.unpack('<I',d[of:of+4])[0],e,of+4
# metrics
fm,e,o=tab(4)
if fm&0x100:
    c=struct.unpack(e+'H',d[o:o+2])[0]; M=[tuple(b-128 for b in d[o+2+5*i:o+7+5*i]) for i in range(c)]
else:
    c=struct.unpack(e+'I',d[o:o+4])[0]; M=[struct.unpack(e+'5h',d[o+4+12*i:o+14+12*i]) for i in range(c)]
fm,e,o=tab(8); c=struct.unpack(e+'I',d[o:o+4])[0]; off=struct.unpack(e+'%dI'%c,d[o+4:o+4+4*c]); bs=struct.unpack(e+'4I',d[o+4+4*c:o+20+4*c]); data=d[o+20+4*c:]; pad=1<<(fm&3); msb=fm&8
fm,e,o=tab(32); mc,xc,mr,xr,dc=struct.unpack(e+'5H',d[o:o+10]); E={}
k=0
for r in range(mr,xr+1):
    for cc in range(mc,xc+1):
        g=struct.unpack(e+'H',d[o+10+2*k:o+12+2*k])[0]; k+=1
        if g!=0xffff: E[r<<8|cc]=g
def glyph(u):
    if u not in E: return None
    g=E[u]; l,r,w,a,ds=M[g]; ww=r-l; st=((ww+7)//8+pad-1)//pad*pad; R=[0]*10
    for y in range(a+ds):
        row=0
        for x in range(ww):
            b=data[off[g]+y*st+x//8]; v=(b>>(7-x%8))&1 if msb else (b>>(x%8))&1
            if v: row|=0x80>>(x+l+1)
        yy=8-a+y
        if 0<=yy<10: R[yy]|=row&0xff
    return R
print(f,len(E),hex(min(E)),hex(max(E)))
def own(up,dn,lf,rt):
    R=[0]*10
    for y in range(10):
        if (up and y<=4) or (dn and y>=4): R[y]|=0x18
    if lf: R[4]|=0xF8
    if rt: R[4]|=0x1F
    return R
def hl(y): R=[0]*10; R[y]=0xFF; return R
def pic(s): return [int(x.replace('.','0').replace('#','1'),2) for x in s.split()]
F={}
for u in list(range(0x20,0x7f))+list(range(0xa0,0x100)):
    g=glyph(u)
    if g: F[u]=g
F[0x30]=pic('........ ..###... .#...#.. .#..##.. .#.#.#.. .##..#.. .#...#.. ..###... ........ ........')     # misc-fixed has a diamond
D='...#.... '; E='........ '
F[0x2e]=pic(E*6+D*2+E*2); F[0x3a]=pic(E*3+D*2+E+D*2+E*2); F[0x2c]=pic(E*6+D*2+'..#..... '+E); F[0x3b]=pic(E*3+D*2+E+D*2+'..#..... '+E)   # square dots
F[0x7e]=pic('........ ........ .##...#. #..#..#. #...##.. ........ ........ ........ ........ ........')     # misc-fixed: like a double quote
# 80..9F: special graphics (5F..7E) are placed at 0x00..0x1F: 0 = blank (5F) .. 
def two(a,b):  # HT FF CR LF NL VT small letters
    L={'H':['#.#','#.#','###','#.#','#.#'],'T':['###','.#.','.#.','.#.','.#.'],'F':['###','#..','##.','#..','#..'],'C':['.##','#..','#..','#..','.##'],'R':['##.','#.#','##.','#.#','#.#'],'L':['#..','#..','#..','#..','###'],'N':['#.#','###','###','###','#.#'],'V':['#.#','#.#','#.#','#.#','.#.']}
    R=[0]*10
    for i in range(5):
        R[i]|=int(L[a][i].replace('.','0').replace('#','1'),2)<<5
        R[i+5-0 if i+5<10 else 9]|=int(L[b][i].replace('.','0').replace('#','1'),2)<<1
    return R
S=[[0]*10,                                                              # 5F blank
 pic('........ ...#.... ..###... .#####.. #######. .#####.. ..###... ...#.... ........ ........'), # ` diamond
 pic('#.#.#.#. .#.#.#.# #.#.#.#. .#.#.#.# #.#.#.#. .#.#.#.# #.#.#.#. .#.#.#.# #.#.#.#. .#.#.#.#'), # a checker
 two('H','T'),two('F','F'),two('C','R'),two('L','F'),F[0xb0],F[0xb1],two('N','L'),two('V','T'),
 own(1,0,1,0),own(0,1,1,0),own(0,1,0,1),own(1,0,0,1),own(1,1,1,1),hl(0),hl(2),hl(4),hl(6),hl(9),
 own(1,1,0,1),own(1,1,1,0),own(1,0,1,1),own(0,1,1,1),own(1,1,0,0),
 pic('........ .....#.. ...##... .##..... ...##... .....#.. ........ .######. ........ ........'), # <=
 pic('........ .##..... ...##... .....#.. ...##... .##..... ........ .######. ........ ........'), # >=
 pic('........ ........ ........ .######. ..#..#.. ..#..#.. ..#..#.. .##..##. ........ ........'), # pi
 pic('........ .....#.. ....#... .######. ...#.... .######. ..#..... .#...... ........ ........'), # /=
 F[0xa3],F[0xb7]]
assert len(S)==32
OE=pic('........ .#####.. #..#.... #..#.... #..###.. #..#.... #..#.... .#####.. ........ ........')
oe=pic('........ ........ ........ .##.##.. #..#..#. #..####. #..#.... .##.##.. ........ ........')
Y=pic('..#..#.. ........ .#...#.. .#...#.. ..#.#... ...#.... ...#.... ...#.... ........ ........')
ER=pic('........ .#....#. ..#..#.. ...##... ..#..#.. .#....#. ........ ........ ........ ........')
Q=pic('........ .#...#.. ..#.#... ...#.... ..#.#... .#...#.. ........ ........ ........ ........')
CK=pic('.......# ......## .....##. ....##.. #..##... ###..... .##..... ..#..... ........ ........')
WIDE={0x85:pic('........ ##...##. ###.###. #######. ##.#.##. ##...##. ##...##. ##...##. ........ ........'),
 0x86:pic('........ ##...##. ##...##. ##...##. ##.#.##. #######. ###.###. ##...##. ........ ........'),
 0x87:pic('........ ........ ........ ######.. ##.#.##. ##.#.##. ##.#.##. ##.#.##. ........ ........'),
 0x88:pic('........ ........ ........ ##...##. ##.#.##. ##.#.##. #######. .##.##.. ........ ........')}
h=open(sys.argv[1],'w',newline='\r\n')
h.write('''/* open-simh-extended/PDP11/pdp11_vsv_font.h  v1

   pdp11_vsv_font.h: characters of the VSV21's terminal, 8 dots wide, 10 lines high

   The text characters (20-7E, A0-FF, ISO 8859-1 codes) are the 6x10 characters of the public
   domain font "misc-fixed" of the X Window System ("Public domain font.  Share and enjoy.");
   the digit 0, the tilde, the points and wide forms of M, W, m and w (85-88) are new.
   They are not DEC's characters: no dump of the board's ROM is known.
   The 32 characters at 00-1F are the DEC special graphics (5F-7E of that set), 80-84 are
   OE, oe, Y diaeresis (DEC multinational), the reversed question mark and the tick of the
   self-test picture.  These groups are drawn for this file.

   Each character has 10 bytes, one per line from the top; bit 7 is the leftmost dot.
   The 480 line screens show every line twice.

   31-Dec-2026  Ulli and Claude (Anthropic)  Written for the VSV21
*/

#ifndef PDP11_VSV_FONT_H_
#define PDP11_VSV_FONT_H_ 0

#define VSV_FNT_GRAPH   0x00                            /* first special graphics character (5F) */
#define VSV_FNT_OE      0x80                            /* OE */
#define VSV_FNT_oe      0x81                            /* oe */
#define VSV_FNT_YD      0x82                            /* Y with diaeresis */
#define VSV_FNT_ERR     0x83                            /* reversed question mark: unknown character */
#define VSV_FNT_TICK    0x84                            /* tick (self-test picture) */
#define VSV_FNT_WM      0x85                            /* wide M, W, m, w: with strokes of two dots */
#define VSV_FNT_WW      0x86
#define VSV_FNT_Wm      0x87
#define VSV_FNT_Ww      0x88

static const uint8 vsv_font[256][10] = {
''')
sp={0x80:OE,0x81:oe,0x82:Y,0x83:pic('........ ..###... .#...#.. .#...... ..##.... ...#.... ........ ...#.... ........ ........'),0x84:CK,**WIDE}
for i in range(256):
    g=S[i] if i<32 else sp.get(i) or F.get(i) or [0]*10
    h.write('    { '+', '.join('0x%02X'%b for b in g)+' }%s'%(',' if i<255 else ' ')+'                      /* %02X */\n'%i)
h.write('    };\n\n#endif\n'); h.close()
def show(s):
    for y in range(10): print(' '.join(''.join('#' if ( (F.get(ord(c)) or [0]*10)[y]>>(7-x))&1 else '.' for x in range(8)) for c in s))
show('Agy@8Q')
