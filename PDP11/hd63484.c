/* open-simh-extended/PDP11/hd63484.c  v1

   hd63484.c: Hitachi HD63484 Advanced CRT Controller (ACRTC) simulation

   Copyright (c) 2026, Ulli and Claude (Anthropic)

   Permission is hereby granted, free of charge, to any person obtaining a
   copy of this software and associated documentation files (the "Software"),
   to deal in the Software without restriction, including without limitation
   the rights to use, copy, modify, merge, publish, distribute, sublicense,
   and/or sell copies of the Software, and to permit persons to whom the
   Software is furnished to do so, subject to the following conditions:

   The above copyright notice and this permission notice shall be included in
   all copies or substantial portions of the Software.

   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.  IN NO EVENT SHALL
   THE AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
   IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
   CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

   31-Dec-2026  Ulli and Claude (Anthropic)  Written for the VSV21
*/

/* Written from Hitachi's "HD63484 ACRTC Advanced CRT Controller User's Manual" (U75, 1985).

   The drawing processor is complete: all 38 commands, colour, operation and area modes,
   pattern RAM with zoom, 1 to 16 bits per dot.  A command is executed as soon as its
   last word has arrived, so that the write FIFO is always empty.  The display processor
   provides the three background screens (upper, base, lower); character screens, the window
   screen, zoom, light pen and the cursor outputs are not simulated: the registers can be written
   and read back.

   Drawing details that the manual leaves open are done in the usual way: Bresenham lines, and
   ellipses that follow the curve dot by dot with the smallest error.
*/

#include "hd63484.h"

#define SXT(x)          ((int32)(int16)(x))             /* sign extend 16 bits */

/* Fields of the graphic drawing commands */

#define G_OPM(c)        ((c) & 7)                       /* operation mode */
#define G_COL(c)        (((c) >> 3) & 3)                /* colour mode */
#define G_AREA(c)       (((c) >> 5) & 7)                /* area mode */

#define DOT_OK          0
#define DOT_STOP        1                               /* area mode: command is terminated */

static const int32 dir_x[8] = { 1, 1, 0, -1, -1, -1, 0, 1 };
static const int32 dir_y[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };

void acrtc_init (ACRTC *a, uint16 *fb, uint32 words)
{
memset (a, 0, sizeof (*a));
a->fb = fb;
a->fbmask = words - 1;
acrtc_reset (a);
}

void acrtc_reset (ACRTC *a)
{
a->ar = 0;
a->sr = ACS_CED;
a->reg[ACR_CCR] = CCR_ABT;
a->reg[ACR_OMR] = 0;
a->reg[ACR_DCR] = 0;
a->ncmd = a->left = a->half = a->rcnt = a->rfn = 0;
a->dirty = TRUE;
}

/* Frame buffer geometry */

static uint32 bpp (ACRTC *a)                            /* bits per dot */
{
uint32 gbm = (a->reg[ACR_CCR] >> CCR_V_GBM) & CCR_M_GBM;

return 1u << ((gbm > 4) ? 4 : gbm);
}

static int32 mw (ACRTC *a, uint32 scr)                  /* memory width in words */
{
return a->reg[ACR_SCR (scr & 3) + 1] & 0xFFF;
}

static uint32 rwp (ACRTC *a)                            /* read/write pointer */
{
return ((a->pr[APR_RWPH] & 0xFF) << 12) | (a->pr[APR_RWPL] >> 4);
}

static void set_rwp (ACRTC *a, uint32 ad)
{
a->pr[APR_RWPH] = (uint16)((a->pr[APR_RWPH] & 0xC000) | ((ad >> 12) & 0xFF));
a->pr[APR_RWPL] = (uint16)((ad << 4) & 0xFFF0);
}

/* Address of a dot: word address, and position of its lowest bit */

static uint32 dot_addr (ACRTC *a, int32 x, int32 y, uint32 *sh)
{
uint32 b = bpp (a);
int32 bit = (int32)(a->orgd & 0xF) + (x * (int32)b);
int32 wd = (bit >= 0) ? (bit >> 4) : -((15 - bit) >> 4);

*sh = (uint32)(bit - (wd * 16)) & (16 - b);
return (a->org + (uint32)wd - (uint32)(y * mw (a, a->orgs))) & 0xFFFFF;
}

static uint32 get_dot (ACRTC *a, int32 x, int32 y)
{
uint32 sh, ad = dot_addr (a, x, y, &sh);

return (a->fb[ad & a->fbmask] >> sh) & ((1u << bpp (a)) - 1);
}

/* Pattern pointer: position in the pattern RAM, advanced with every dot */

typedef struct {
    uint32 p, z;                                        /* position, zoom count */
    uint32 s, e, zm;                                    /* start, end, zoom */
    } PTR;

static void ptr_get (ACRTC *a, PTR *x, PTR *y)
{
uint32 c = a->pr[APR_PRC0], s = a->pr[APR_PRC1], e = a->pr[APR_PRC2];

x->p = (c >> 4) & 0xF; x->z = c & 0xF;
x->s = (s >> 4) & 0xF; x->e = (e >> 4) & 0xF; x->zm = e & 0xF;
y->p = (c >> 12) & 0xF; y->z = (c >> 8) & 0xF;
y->s = (s >> 12) & 0xF; y->e = (e >> 12) & 0xF; y->zm = (e >> 8) & 0xF;
}

static void ptr_put (ACRTC *a, PTR *x, PTR *y)
{
a->pr[APR_PRC0] = (uint16)((y->p << 12) | (y->z << 8) | (x->p << 4) | x->z);
}

static void ptr_step (PTR *p)
{
if (p->z < p->zm) {
    p->z++;
    return;
    }
p->z = 0;
p->p = (p->p == p->e) ? p->s : ((p->p + 1) & 0xF);
}

/* Draw one dot.  ppx, ppy: position in the pattern RAM. */

static int32 dot (ACRTC *a, uint32 c, int32 x, int32 y, uint32 ppx, uint32 ppy)
{
uint32 b = bpp (a), m = (1u << b) - 1;
uint32 sh, ad, col, old, nw;
uint32 area = G_AREA (c);

if (area & 3) {                                         /* area check? */
    t_bool in = (x >= SXT (a->pr[APR_XMIN])) && (x <= SXT (a->pr[APR_XMAX])) &&
                (y >= SXT (a->pr[APR_YMIN])) && (y <= SXT (a->pr[APR_YMAX]));

    if (area & 4)                                       /* 5-7: draw outside */
        in = !in;
    if (!in) {
        if ((area & 3) != 2)
            a->sr |= ACS_ARD;
        return ((area & 3) == 1) ? DOT_STOP : DOT_OK;
        }
    }
ad = dot_addr (a, x, y, &sh);
if (G_COL (c) == 3)                                     /* colour directly from the pattern RAM */
    col = (a->ptn[ppy] >> ((ppx * b) & 0xF)) & m;
else {
    uint32 one = (a->ptn[ppy] >> ppx) & 1;

    if ((G_COL (c) == 1) && !one)                       /* 0 is transparent */
        return DOT_OK;
    if ((G_COL (c) == 2) && one)                        /* 1 is transparent */
        return DOT_OK;
    col = (a->pr[one ? APR_CL1 : APR_CL0] >> sh) & m;
    }
old = (a->fb[ad & a->fbmask] >> sh) & m;
nw = old;
switch (G_OPM (c)) {

    case 0:                                             /* replace */
        nw = col;
        break;

    case 1:                                             /* or */
        nw = old | col;
        break;

    case 2:                                             /* and */
        nw = old & col;
        break;

    case 3:                                             /* exclusive or */
        nw = old ^ col;
        break;

    case 4:                                             /* if equal to the comparison colour */
        if (old == (uint32)((a->pr[APR_CCMP] >> sh) & m))
            nw = col;
        break;

    case 5:                                             /* if not equal */
        if (old != (uint32)((a->pr[APR_CCMP] >> sh) & m))
            nw = col;
        break;

    case 6:                                             /* if less than the new colour */
        if (old < col)
            nw = col;
        break;

    case 7:                                             /* if greater */
        if (old > col)
            nw = col;
        break;
        }
if (nw != old) {
    a->fb[ad & a->fbmask] = (uint16)((a->fb[ad & a->fbmask] & ~(m << sh)) | (nw << sh));
    a->dirty = TRUE;
    }
return DOT_OK;
}

/* Dot at the current pointer with the pattern pointer; then advance the pattern along the line */

static int32 ldot (ACRTC *a, uint32 c, int32 x, int32 y, PTR *px, PTR *py)
{
int32 r = dot (a, c, x, y, px->p, py->p);

if (r == DOT_OK)
    ptr_step (px);
return r;
}

/* Line from the current pointer.  The last dot is not drawn: it belongs to the next line. */

static int32 line (ACRTC *a, uint32 c, int32 x1, int32 y1)
{
int32 x = a->cpx, y = a->cpy;
int32 dx = abs (x1 - x), dy = abs (y1 - y);
int32 sx = (x1 >= x) ? 1 : -1, sy = (y1 >= y) ? 1 : -1;
int32 n = (dx > dy) ? dx : dy, e = n / 2, i, r = DOT_OK;
PTR px, py;

ptr_get (a, &px, &py);
for (i = 0; i < n; i++) {
    a->cpx = x;
    a->cpy = y;
    if ((r = ldot (a, c, x, y, &px, &py)) != DOT_OK)
        break;
    if (dx >= dy) {
        x += sx;
        if ((e -= dy) < 0) {
            y += sy;
            e += dx;
            }
        }
    else {
        y += sy;
        if ((e -= dx) < 0) {
            x += sx;
            e += dy;
            }
        }
    }
ptr_put (a, &px, &py);
if (r == DOT_OK) {
    a->cpx = x1;
    a->cpy = y1;
    }
return r;
}

/* Rectangle, starting along the X axis */

static void rect (ACRTC *a, uint32 c, int32 x1, int32 y1)
{
int32 x0 = a->cpx, y0 = a->cpy;

if (line (a, c, x1, y0) || line (a, c, x1, y1) || line (a, c, x0, y1) || line (a, c, x0, y0))
    return;
}

/* Filled rectangle: the pattern moves with x and y.  CP ends one line beyond the last one. */

static void frect (ACRTC *a, uint32 c, int32 x1, int32 y1)
{
int32 x0 = a->cpx, y0 = a->cpy;
int32 sx = (x1 >= x0) ? 1 : -1, sy = (y1 >= y0) ? 1 : -1;
int32 x, y;
PTR px, py, qx;

ptr_get (a, &px, &py);
for (y = y0; ; y += sy) {
    qx = px;
    for (x = x0; ; x += sx) {
        if (ldot (a, c, x, y, &qx, &py) != DOT_OK) {
            a->cpx = x;
            a->cpy = y;
            return;
            }
        if (x == x1)
            break;
        }
    ptr_step (&py);
    if (y == y1)
        break;
    }
ptr_put (a, &px, &py);
a->cpx = x0;
a->cpy = y1 + sy;
}

/* Ellipse x*x/a + y*y/b = const around (cx,cy) through the point (dx,0) from the centre.

   ring() lists the dots of the closed curve counterclockwise, beginning at (dx,0).
*/

typedef struct {
    int32 x, y;
    } PT;

static PT *ring (int32 ea, int32 eb, int32 dx, uint32 *n)
{
t_int64 k = (t_int64)eb * dx * dx, e0, e1, e2;
int32 x = dx, y = 0;
uint32 q = 0, max = 1024, i, m;
PT *p = (PT *)malloc (max * sizeof (PT)), *t;

if (p == NULL)
    return NULL;
for (;;) {                                              /* first quadrant: (dx,0) to (0,dy) */
    p[q].x = x;
    p[q++].y = y;
    if ((x == 0) || (y > 32767))
        break;
    if (((q * 4) + 4) > max) {
        max *= 2;
        if ((t = (PT *)realloc (p, max * sizeof (PT))) == NULL) {
            free (p);
            return NULL;
            }
        p = t;
        }
    #define ERR2(xx,yy) ((((t_int64)eb * (xx) * (xx)) + ((t_int64)ea * (yy) * (yy))) - k)
    e0 = ERR2 (x, y + 1);                               /* up */
    e1 = ERR2 (x - 1, y + 1);                           /* up and left */
    e2 = ERR2 (x - 1, y);                               /* left */
    if (e0 < 0) e0 = -e0;
    if (e1 < 0) e1 = -e1;
    if (e2 < 0) e2 = -e2;
    if ((e1 <= e0) && (e1 <= e2)) {
        x--;
        y++;
        }
    else if (e0 <= e2)
        y++;
    else
        x--;
    }
if (q == 1) {                                           /* radius 0 */
    *n = 1;
    return p;
    }
m = q - 1;                                              /* dots per quadrant */
for (i = 0; i < m; i++) {
    p[m + i].x = -p[m - i].x;                           /* second: (0,dy) to (-dx,0) */
    p[m + i].y = p[m - i].y;
    }
for (i = 0; i < (2 * m); i++) {                         /* lower half */
    p[(2 * m) + i].x = -p[i].x;
    p[(2 * m) + i].y = -p[i].y;
    }
*n = 4 * m;
return p;
}

static void curve (ACRTC *a, uint32 c, int32 ea, int32 eb, int32 dx, int32 cx, int32 cy,
    t_bool arc, int32 xe, int32 ye)
{
uint32 n, i, k, from = 0, cnt;
t_bool cw = ((c & 0x100) != 0);
int32 x, y;
PTR px, py;
PT *p;

if ((ea <= 0) || (eb <= 0))
    return;
dx = abs (dx);
if ((p = ring (ea, eb, dx, &n)) == NULL)
    return;
cnt = n;
if (arc) {                                              /* find the dots nearest to both ends */
    uint32 to = 0;
    t_int64 d, d0 = -1, d1 = -1;

    for (i = 0; i < n; i++) {
        x = cx + p[i].x - a->cpx;
        y = cy + p[i].y - a->cpy;
        d = ((t_int64)x * x) + ((t_int64)y * y);
        if ((d0 < 0) || (d < d0)) {
            d0 = d;
            from = i;
            }
        x = cx + p[i].x - xe;
        y = cy + p[i].y - ye;
        d = ((t_int64)x * x) + ((t_int64)y * y);
        if ((d1 < 0) || (d < d1)) {
            d1 = d;
            to = i;
            }
        }
    cnt = cw ? ((from + n - to) % n) : ((to + n - from) % n);
    if (cnt == 0)                                       /* same dot: full circle */
        cnt = n;
    }
ptr_get (a, &px, &py);
for (i = 0, k = from; i < cnt; i++) {
    if (ldot (a, c, cx + p[k].x, cy + p[k].y, &px, &py) != DOT_OK)
        break;
    k = cw ? ((k + n - 1) % n) : ((k + 1) % n);
    }
ptr_put (a, &px, &py);
if (arc) {
    a->cpx = xe;
    a->cpy = ye;
    }
free (p);
}

/* Arc: the radius comes from the distance between the start point (CP) and the centre */

static void arc (ACRTC *a, uint32 c, int32 ea, int32 eb, int32 xc, int32 yc, int32 xe, int32 ye)
{
double x = a->cpx - xc, y = a->cpy - yc;
double r2 = (x * x) + ((y * y * ea) / ((eb > 0) ? eb : 1));
int32 dx = 0;

while (((double)(dx + 0.5) * (dx + 0.5)) < r2)
    dx++;
curve (a, c, ea, eb, dx, xc, yc, TRUE, xe, ye);
}

/* Paint: fill the area around CP.  E (bit 8) = 0: up to the edge colour, 1: while it is the edge colour.

   A bit map notes the dots that are done, because their new colour may be anything.
*/

static uint32 dot_no (ACRTC *a, int32 x, int32 y)       /* number of a dot in the frame buffer */
{
uint32 sh, ad = dot_addr (a, x, y, &sh) & a->fbmask;

return ((ad * 16) + sh) / bpp (a);
}

static t_bool to_fill (ACRTC *a, uint32 c, uint8 *seen, int32 x, int32 y)
{
uint32 n = dot_no (a, x, y), m = (1u << bpp (a)) - 1, sh;
uint32 area = G_AREA (c);
t_bool edge;

if ((area & 3) && !(area & 4) &&                        /* outside the area? */
    ((x < SXT (a->pr[APR_XMIN])) || (x > SXT (a->pr[APR_XMAX])) ||
     (y < SXT (a->pr[APR_YMIN])) || (y > SXT (a->pr[APR_YMAX]))))
    return FALSE;
if ((seen[n >> 3] >> (n & 7)) & 1)                      /* done? */
    return FALSE;
dot_addr (a, x, y, &sh);
edge = (get_dot (a, x, y) == (uint32)((a->pr[APR_EDG] >> sh) & m));
return (c & 0x100) ? edge : !edge;
}

static void paint (ACRTC *a, uint32 c)
{
uint32 max = 1024, sp = 0;
uint8 *seen = (uint8 *)calloc ((((a->fbmask + 1) * 16) / bpp (a) / 8) + 1, 1);
PT *st = (PT *)malloc (max * sizeof (PT)), *t;
int32 x0 = a->cpx, y0 = a->cpy, zx, zy, wx, wy;
PTR px, py;

if ((seen == NULL) || (st == NULL)) {
    free (seen);
    free (st);
    return;
    }
ptr_get (a, &px, &py);
zx = (int32)px.zm + 1;                                  /* the pattern repeats with these periods */
zy = (int32)py.zm + 1;
wx = (int32)(((px.e - px.s) & 0xF) + 1) * zx;
wy = (int32)(((py.e - py.s) & 0xF) + 1) * zy;
st[sp].x = x0;
st[sp++].y = y0;
while (sp > 0) {
    int32 x = st[--sp].x, y = st[sp].y, l, r, i, k;

    if (!to_fill (a, c, seen, x, y))
        continue;
    for (l = x; to_fill (a, c, seen, l - 1, y) && (x - l < 65536); l--) ;
    for (r = x; to_fill (a, c, seen, r + 1, y) && (r - x < 65536); r++) ;
    for (i = l; i <= r; i++) {                          /* mark first: drawing changes the colours */
        uint32 n = dot_no (a, i, y);

        seen[n >> 3] |= (uint8)(1u << (n & 7));
        }
    for (i = l; i <= r; i++) {                          /* pattern position from the distance to CP */
        int32 u = (i - x0) + (int32)(((px.p - px.s) & 0xF) * zx + px.z);
        int32 v = (y - y0) + (int32)(((py.p - py.s) & 0xF) * zy + py.z);

        u = ((u % wx) + wx) % wx;
        v = ((v % wy) + wy) % wy;
        dot (a, c, i, y, (px.s + (u / zx)) & 0xF, (py.s + (v / zy)) & 0xF);
        }
    for (k = -1; k <= 1; k += 2) {                      /* neighbour lines: one seed for each run */
        t_bool last = FALSE;

        for (i = l; i <= r; i++) {
            t_bool now = to_fill (a, c, seen, i, y + k);

            if (now && !last) {
                if (sp == max) {
                    max *= 2;
                    if ((t = (PT *)realloc (st, max * sizeof (PT))) == NULL) {
                        free (st);
                        free (seen);
                        return;
                        }
                    st = t;
                    }
                st[sp].x = i;
                st[sp++].y = y + k;
                }
            last = now;
            }
        }
    }
free (st);
free (seen);
}

/* Pattern: draw the pattern RAM, turned by SD * 45 degrees, upright (SL = 0) or slanted (SL = 1) */

static void pattern (ACRTC *a, uint32 c, uint32 sz)
{
uint32 sd = (c >> 8) & 7, sb = (sd + ((c & 0x800) ? 1 : 2)) & 7;
int32 nx = (int32)(sz & 0xFF) + 1, ny = (int32)((sz >> 8) & 0xFF) + 1, i, j;
int32 x0 = a->cpx, y0 = a->cpy;
PTR px, py, qx;

ptr_get (a, &px, &py);
for (j = 0; j < ny; j++) {
    qx = px;
    for (i = 0; i < nx; i++) {
        if (ldot (a, c, x0 + (i * dir_x[sd]) + (j * dir_x[sb]),
                        y0 + (i * dir_y[sd]) + (j * dir_y[sb]), &qx, &py) != DOT_OK)
            return;
        }
    ptr_step (&py);
    }
a->cpx = x0 + (ny * dir_x[sb]);
a->cpy = y0 + (ny * dir_y[sb]);
ptr_put (a, &px, &py);
}

/* Scan directions of a copy destination: main and sub direction */

static void dsd_dirs (uint32 dsd, int32 *mx, int32 *my, int32 *sx, int32 *sy)
{
int32 a = (dsd & 1) ? -1 : 1, b = (dsd & 2) ? -1 : 1;

if (dsd & 4) {                                          /* main direction Y, bit 0 = down, bit 1 = to the left */
    *mx = 0; *my = a;
    *sx = b; *sy = 0;
    }
else {                                                  /* main direction X, bit 1 = to the left, bit 0 = down */
    *mx = b; *my = 0;
    *sx = 0; *sy = a;
    }
}

/* Graphic copy (dots) */

static void gcopy (ACRTC *a, uint32 c, int32 xs, int32 ys, int32 dx, int32 dy)
{
int32 mx, my, sx, sy, i, j, x, y;
int32 ax = (dx >= 0) ? 1 : -1, ay = (dy >= 0) ? 1 : -1;
int32 nx = abs (dx) + 1, ny = abs (dy) + 1;
int32 nm = (c & 0x800) ? ny : nx, ns = (c & 0x800) ? nx : ny;
uint32 b = bpp (a), m = (1u << b) - 1, sh;
uint16 cl1 = a->pr[APR_CL1], pt = a->ptn[0];

dsd_dirs ((c >> 8) & 7, &mx, &my, &sx, &sy);
a->ptn[0] = 1;                                          /* dot() takes the colour from CL1 */
for (j = 0; j < ns; j++) {
    for (i = 0; i < nm; i++) {
        uint32 v;

        x = xs + (((c & 0x800) ? j : i) * ax);
        y = ys + (((c & 0x800) ? i : j) * ay);
        v = get_dot (a, x, y) & m;
        x = a->cpx + (i * mx) + (j * sx);
        y = a->cpy + (i * my) + (j * sy);
        dot_addr (a, x, y, &sh);
        a->pr[APR_CL1] = (uint16)(v << sh);
        if (dot (a, c & 0xE7, x, y, 0, 0) != DOT_OK) {
            j = ns;
            break;
            }
        }
    }
a->pr[APR_CL1] = cl1;
a->ptn[0] = pt;
a->cpx += ns * sx;
a->cpy += ns * sy;
}

/* Data transfer commands: words of the frame buffer */

static uint32 modify (ACRTC *a, uint32 mm, uint32 old, uint32 d, uint32 mask)
{
switch (mm & 3) {

    case 1:
        d = old | d;
        break;

    case 2:
        d = old & d;
        break;

    case 3:
        d = old ^ d;
        break;
        }
return (old & ~mask) | (d & mask);
}

static void wr_word (ACRTC *a, uint32 ad, uint32 d)
{
a->fb[ad & a->fbmask] = (uint16)d;
a->dirty = TRUE;
}

static void clear (ACRTC *a, uint32 c, uint32 d, int32 ax, int32 ay)
{
uint32 ad = rwp (a), mask = (c & 0x400) ? a->pr[APR_MASK] : 0xFFFF;
int32 w = mw (a, a->pr[APR_RWPH] >> 14), sx = (ax >= 0) ? 1 : -1, sy = (ay >= 0) ? 1 : -1, x, y;

for (y = 0; y <= abs (ay); y++)
    for (x = 0; x <= abs (ax); x++) {
        uint32 t = (ad + (uint32)(x * sx) - (uint32)(y * sy * w)) & 0xFFFFF;

        wr_word (a, t, modify (a, (c & 0x400) ? c : 0, a->fb[t & a->fbmask], d, mask));
        }
set_rwp (a, ad - (uint32)((ay + sy) * w));
}

static void copy (ACRTC *a, uint32 c, uint32 sah, uint32 sal, int32 ax, int32 ay)
{
uint32 src = ((sah & 0xFF) << 12) | (sal >> 4), ad = rwp (a);
uint32 mask = (c & 0x1000) ? a->pr[APR_MASK] : 0xFFFF;
int32 w = mw (a, a->pr[APR_RWPH] >> 14), mx, my, sx, sy, i, j;
int32 dx = (ax >= 0) ? 1 : -1, dy = (ay >= 0) ? 1 : -1;
int32 nx = abs (ax) + 1, ny = abs (ay) + 1;
int32 nm = (c & 0x800) ? ny : nx, ns = (c & 0x800) ? nx : ny;

dsd_dirs ((c >> 8) & 7, &mx, &my, &sx, &sy);
for (j = 0; j < ns; j++)
    for (i = 0; i < nm; i++) {
        int32 x = ((c & 0x800) ? j : i) * dx, y = ((c & 0x800) ? i : j) * dy;
        uint32 s = (src + (uint32)x - (uint32)(y * w)) & 0xFFFFF;
        uint32 t = (ad + (uint32)((i * mx) + (j * sx)) - (uint32)(((i * my) + (j * sy)) * w)) & 0xFFFFF;

        wr_word (a, t, modify (a, (c & 0x1000) ? c : 0, a->fb[t & a->fbmask], a->fb[s & a->fbmask], mask));
        }
set_rwp (a, ad + (uint32)(ns * sx) - (uint32)(ns * sy * w));
}

/* Read FIFO */

static void rput (ACRTC *a, uint32 d)
{
if (a->rfn < ACRTC_NRF)
    a->rf[a->rfn++] = (uint16)d;
}

static void rfill (ACRTC *a)                            /* DMA read: next words */
{
int32 ax = SXT (a->cmd[1]), ay = SXT (a->cmd[2]);
int32 w = mw (a, a->pr[APR_RWPH] >> 14);

while ((a->rcnt > 0) && (a->rfn < ACRTC_NRF)) {
    rput (a, a->fb[(rwp (a) + (uint32)((ax >= 0) ? a->rx : -a->rx) -
        (uint32)(((ay >= 0) ? a->ry : -a->ry) * w)) & 0xFFFFF & a->fbmask]);
    if (++a->rx > abs (ax)) {
        a->rx = 0;
        a->ry++;
        }
    if (--a->rcnt == 0)
        a->sr |= ACS_CED;
    }
}

/* Number of words of a command, 0 = undefined */

static uint32 cmd_len (uint32 c)
{
switch (c & 0xFC00) {

    case 0x0400:                                        /* ORG */
        return 3;

    case 0x0800:                                        /* WPR */
        return 2;

    case 0x0C00:                                        /* RPR */
        return 1;

    case 0x1800: case 0x1C00:                           /* WPTN, RPTN */
        return 2;

    case 0x2400: case 0x2800: case 0x2C00:              /* DRD, DWT, DMOD */
        return 3;

    case 0x4400:                                        /* RD */
        return 1;

    case 0x4800: case 0x4C00:                           /* WT, MOD */
        return 2;

    case 0x5800: case 0x5C00:                           /* CLR, SCLR */
        return 4;

    case 0x6000: case 0x6400: case 0x6800: case 0x6C00: /* CPY */
    case 0x7000: case 0x7400: case 0x7800: case 0x7C00: /* SCPY */
        return 5;

    case 0x8000: case 0x8400:                           /* AMOVE, RMOVE */
    case 0x8800: case 0x8C00:                           /* ALINE, RLINE */
    case 0x9000: case 0x9400:                           /* ARCT, RRCT */
        return 3;

    case 0x9800: case 0x9C00:                           /* APLL, RPLL */
    case 0xA000: case 0xA400:                           /* APLG, RPLG */
        return 2;

    case 0xA800:                                        /* CRCL */
        return 2;

    case 0xAC00:                                        /* ELPS */
        return 4;

    case 0xB000: case 0xB400:                           /* AARC, RARC */
        return 5;

    case 0xB800: case 0xBC00:                           /* AEARC, REARC */
        return 7;

    case 0xC000: case 0xC400:                           /* AFRCT, RFRCT */
        return 3;

    case 0xC800: case 0xCC00:                           /* PAINT, DOT */
        return 1;

    case 0xD000: case 0xD400: case 0xD800: case 0xDC00: /* PTN */
        return 2;

    case 0xE000: case 0xE400: case 0xE800: case 0xEC00: /* AGCPY */
    case 0xF000: case 0xF400: case 0xF800: case 0xFC00: /* RGCPY */
        return 5;
        }
return 0;
}

/* Execute a complete command.  Returns the number of words (points) that follow. */

static uint32 execute (ACRTC *a)
{
uint32 c = a->cmd[0], n, sh;
uint16 *p = a->cmd;
int32 rx = 0, ry = 0;
PTR px, py;

if ((c & 0x8400) == 0x8400) {                           /* relative form of a graphic command */
    rx = a->cpx;
    ry = a->cpy;
    }
switch (c & 0xFC00) {

    case 0x0400:                                        /* ORG */
        a->orgs = p[1] >> 14;
        a->org = ((p[1] & 0xFF) << 12) | (p[2] >> 4);
        a->orgd = p[2] & 0xF;
        a->cpx = a->cpy = 0;
        break;

    case 0x0800:                                        /* WPR */
        n = c & 0x1F;
        if ((n <= APR_RWPL))
            a->pr[n] = p[1];
        break;

    case 0x0C00:                                        /* RPR */
        n = c & 0x1F;
        if ((n == APR_DPH) || (n == APR_DPL)) {
            uint32 ad = dot_addr (a, a->cpx, a->cpy, &sh);

            a->pr[APR_DPH] = (uint16)((a->orgs << 14) | (ad >> 12));
            a->pr[APR_DPL] = (uint16)((ad << 4) | sh);
            }
        a->pr[APR_CPX] = (uint16)a->cpx;
        a->pr[APR_CPY] = (uint16)a->cpy;
        rput (a, a->pr[n]);
        a->sr &= ~ACS_ARD;
        break;

    case 0x1800:                                        /* WPTN: the data follow */
        return p[1];

    case 0x1C00:                                        /* RPTN */
        for (n = 0; n < p[1]; n++)
            rput (a, a->ptn[(c + n) & 0xF]);
        break;

    case 0x2400:                                        /* DRD */
        a->rcnt = (uint32)(abs (SXT (p[1])) + 1) * (uint32)(abs (SXT (p[2])) + 1);
        a->rx = a->ry = 0;
        rfill (a);
        break;

    case 0x2800: case 0x2C00:                           /* DWT, DMOD: the data follow */
        a->rx = a->ry = 0;
        return (uint32)(abs (SXT (p[1])) + 1) * (uint32)(abs (SXT (p[2])) + 1);

    case 0x4400:                                        /* RD */
        rput (a, a->fb[rwp (a) & a->fbmask]);
        set_rwp (a, rwp (a) + 1);
        break;

    case 0x4800:                                        /* WT */
        wr_word (a, rwp (a), p[1]);
        set_rwp (a, rwp (a) + 1);
        break;

    case 0x4C00:                                        /* MOD */
        wr_word (a, rwp (a), modify (a, c, a->fb[rwp (a) & a->fbmask], p[1], a->pr[APR_MASK]));
        set_rwp (a, rwp (a) + 1);
        break;

    case 0x5800: case 0x5C00:                           /* CLR, SCLR */
        clear (a, c, p[1], SXT (p[2]), SXT (p[3]));
        break;

    case 0x6000: case 0x6400: case 0x6800: case 0x6C00: /* CPY, SCPY */
    case 0x7000: case 0x7400: case 0x7800: case 0x7C00:
        copy (a, c, p[1], p[2], SXT (p[3]), SXT (p[4]));
        break;

    case 0x8000: case 0x8400:                           /* AMOVE, RMOVE */
        a->cpx = rx + SXT (p[1]);
        a->cpy = ry + SXT (p[2]);
        break;

    case 0x8800: case 0x8C00:                           /* ALINE, RLINE */
        line (a, c, rx + SXT (p[1]), ry + SXT (p[2]));
        break;

    case 0x9000: case 0x9400:                           /* ARCT, RRCT */
        rect (a, c, rx + SXT (p[1]), ry + SXT (p[2]));
        break;

    case 0x9800: case 0x9C00:                           /* polylines, polygons: the points follow */
    case 0xA000: case 0xA400:
        a->px = a->cpx;
        a->py = a->cpy;
        a->half = 0;
        return p[1];

    case 0xA800:                                        /* CRCL */
        curve (a, c, 1, 1, SXT (p[1]), a->cpx, a->cpy, FALSE, 0, 0);
        break;

    case 0xAC00:                                        /* ELPS */
        curve (a, c, SXT (p[1]), SXT (p[2]), SXT (p[3]), a->cpx, a->cpy, FALSE, 0, 0);
        break;

    case 0xB000: case 0xB400:                           /* AARC, RARC */
        arc (a, c, 1, 1, rx + SXT (p[1]), ry + SXT (p[2]), rx + SXT (p[3]), ry + SXT (p[4]));
        break;

    case 0xB800: case 0xBC00:                           /* AEARC, REARC */
        arc (a, c, SXT (p[1]), SXT (p[2]), rx + SXT (p[3]), ry + SXT (p[4]), rx + SXT (p[5]), ry + SXT (p[6]));
        break;

    case 0xC000: case 0xC400:                           /* AFRCT, RFRCT */
        frect (a, c, rx + SXT (p[1]), ry + SXT (p[2]));
        break;

    case 0xC800:                                        /* PAINT */
        paint (a, c);
        break;

    case 0xCC00:                                        /* DOT */
        ptr_get (a, &px, &py);
        ldot (a, c, a->cpx, a->cpy, &px, &py);
        ptr_put (a, &px, &py);
        break;

    case 0xD000: case 0xD400: case 0xD800: case 0xDC00: /* PTN */
        pattern (a, c, p[1]);
        break;

    case 0xE000: case 0xE400: case 0xE800: case 0xEC00: /* AGCPY: bit 10 belongs to DSD */
        gcopy (a, c, SXT (p[1]), SXT (p[2]), SXT (p[3]), SXT (p[4]));
        break;

    case 0xF000: case 0xF400: case 0xF800: case 0xFC00: /* RGCPY */
        gcopy (a, c, a->cpx + SXT (p[1]), a->cpy + SXT (p[2]), SXT (p[3]), SXT (p[4]));
        break;
        }
return 0;
}

/* One word of the data that follow a command */

static void follow (ACRTC *a, uint32 d)
{
uint32 c = a->cmd[0], ad;
int32 x, y, ax, ay;

switch (c & 0xFC00) {

    case 0x1800:                                        /* WPTN */
        a->ptn[c & 0xF] = (uint16)d;
        a->cmd[0] = (uint16)((c & ~0xF) | ((c + 1) & 0xF));
        a->left--;
        return;

    case 0x2800: case 0x2C00:                           /* DWT, DMOD */
        ax = SXT (a->cmd[1]);
        ay = SXT (a->cmd[2]);
        ad = (rwp (a) + (uint32)((ax >= 0) ? a->rx : -a->rx) -
            (uint32)(((ay >= 0) ? a->ry : -a->ry) * mw (a, a->pr[APR_RWPH] >> 14))) & 0xFFFFF;
        if (c & 0x400)
            d = modify (a, c, a->fb[ad & a->fbmask], d, a->pr[APR_MASK]);
        wr_word (a, ad, d);
        if (++a->rx > abs (ax)) {
            a->rx = 0;
            a->ry++;
            }
        a->left--;
        return;
        }
if (!a->half) {                                         /* polyline, polygon: x */
    a->tx = SXT (d);
    a->half = 1;
    return;
    }
a->half = 0;
x = a->tx;
y = SXT (d);
if (c & 0x400) {                                        /* relative */
    x += a->cpx;
    y += a->cpy;
    }
line (a, c, x, y);
if ((--a->left == 0) && ((c & 0xF800) == 0xA000))       /* polygon: back to the first point */
    line (a, c, a->px, a->py);
}

void acrtc_cmd (ACRTC *a, uint32 data)
{
uint32 n;

data &= 0xFFFF;
if (a->left > 0) {
    follow (a, data);
    if (a->left == 0) {
        a->ncmd = 0;
        a->sr |= ACS_CED;
        }
    return;
    }
if (a->ncmd == 0) {
    a->sr &= ~ACS_CED;
    a->rcnt = 0;
    }
a->cmd[a->ncmd++] = (uint16)data;
if ((n = cmd_len (a->cmd[0])) == 0) {                   /* undefined command */
    a->sr |= ACS_CER | ACS_CED;
    a->ncmd = 0;
    return;
    }
if (a->ncmd < n)
    return;
a->left = execute (a);
if (a->left == 0) {
    a->ncmd = 0;
    if (a->rcnt == 0)
        a->sr |= ACS_CED;
    }
}

void acrtc_set (ACRTC *a, uint32 rg, uint32 data)
{
rg = (rg >> 1) & (ACRTC_NREG - 1);
a->reg[rg] = (uint16)data;
a->dirty = TRUE;
if ((rg == ACR_CCR) && (data & CCR_ABT)) {              /* abort */
    a->ncmd = a->left = a->half = a->rcnt = a->rfn = 0;
    a->sr = ACS_CED;
    }
}

void acrtc_wr (ACRTC *a, uint32 rs, uint32 data)
{
if (rs == 0) {
    a->ar = data & 0xFE;
    return;
    }
if (a->ar == 0)
    acrtc_cmd (a, data);
else
    acrtc_set (a, a->ar, data);
if (a->ar >= 0x80)
    a->ar = (a->ar + 2) & 0xFE;
}

uint32 acrtc_rd (ACRTC *a, uint32 rs)
{
uint32 d;

if (rs == 0)
    return a->sr | ACS_WFE | ACS_WFR | ((a->rfn > 0) ? ACS_RFR : 0) | ((a->rfn == ACRTC_NRF) ? ACS_RFF : 0);
if (a->ar == 0) {                                       /* read FIFO */
    d = a->rf[0];
    if (a->rfn > 0) {
        a->rfn--;
        memmove (&a->rf[0], &a->rf[1], a->rfn * sizeof (a->rf[0]));
        }
    rfill (a);
    return d;
    }
d = a->reg[a->ar >> 1];
if (a->ar >= 0x80)
    a->ar = (a->ar + 2) & 0xFE;
return d;
}

/* One raster of the background screens as dots of 4 bits: upper, base, lower screen one below the other */

void acrtc_line (ACRTC *a, uint32 y, uint32 dots, uint8 *pix)
{
static const uint32 order[3] = { 0, 1, 2 };
uint32 dcr = a->reg[ACR_DCR], i, x, ad = 0;
t_bool on = FALSE;

for (i = 0; i < 3; i++) {
    uint32 s = order[i];
    uint32 rows = a->reg[(s == 0) ? ACR_SP0 : ((s == 1) ? ACR_SP1 : ACR_SP2)] & 0xFFF;
    uint32 se = (s == 1) ? ((dcr & DCR_SE1) ? 3 : 2) : ((dcr >> ((s == 0) ? 12 : 10)) & 3);
    uint16 *r = &a->reg[ACR_SCR (s)];

    if ((se & 2) == 0)                                  /* disabled: takes no rasters */
        continue;
    if (y >= rows) {
        y -= rows;
        continue;
        }
    on = (se == 3) && ((a->reg[ACR_OMR] & OMR_STR) != 0);
    ad = ((uint32)(r[2] & 0xF) << 16 | r[3]) + (y * (r[1] & 0xFFF));
    break;
    }
if (!on) {
    memset (pix, 0, dots);
    return;
    }
for (x = 0; x < dots; x += 4) {
    uint32 w = a->fb[(ad++) & a->fbmask];

    pix[x] = w & 0xF;
    pix[x + 1] = (w >> 4) & 0xF;
    pix[x + 2] = (w >> 8) & 0xF;
    pix[x + 3] = (w >> 12) & 0xF;
    }
}
