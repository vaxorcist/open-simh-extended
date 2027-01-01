/* open-simh-extended/PDP11/pdp11_vsv_vt.c  v1

   pdp11_vsv_vt.c: terminal of the VSV21 graphics controller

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

/* The terminal of the board's ROM: "limited VT100 functionality with Advanced Video Option, in 80-column
   ANSI mode" of a VT220 (User Guide, 4.1.2): cursor positioning, scrolling regions, selective erase,
   character attributes, line drawing and 8 bit multinational characters.  Not supported there and here:
   SET-UP, VT52, 132 columns, double size lines, down-line loaded characters, printer port.

   The rows are kept as characters and drawn into the pixel memory once per frame, so that long
   listings do not wait for the drawing.

   Characters of 8 by 10 dots; 480 and 512 line screens show every line twice (8 by 20, User Guide 1.4.3.2),
   512 dot screens use 6 dots per character: 80 columns must fit.
*/

#include "pdp11_vsv.h"
#include "pdp11_vsv_font.h"

/* Character sets */

#define CS_ASCII        0
#define CS_SUPP         1                               /* DEC supplemental */
#define CS_GRAPH        2                               /* DEC special graphics */
#define CS_UK           3

/* Parser states */

#define PS_GROUND       0
#define PS_ESC          1                               /* after ESC, intermediates */
#define PS_CSI          2                               /* after CSI: parameters */
#define PS_STRING       3                               /* DCS, OSC, PM, APC: ignored */

/* Colours of the text (positions of the colour table): normal, background, blink, highlight, both.
   The defaults of the ROM are not documented. */

static const uint8 vt_colour[5] = { 15, 0, 9, 14, 13 };

#define LIM(v,l,h)      (((v) < (l)) ? (l) : (((v) > (h)) ? (h) : (v)))

/* Geometry of the text on the screen */

static void vt_geo (VSV_BD *b, uint32 *cw, uint32 *ch, uint32 *x0, uint32 *y0)
{
*cw = (b->w >= 640) ? 8 : 6;
*ch = (b->h >= 480) ? 20 : 10;
*x0 = (b->w - (*cw * VT_COLS)) / 2;
*y0 = (b->h - (*ch * VT_ROWS)) / 2;
}

/* Dots */

static void vt_dot (VSV_BD *b, uint32 x, uint32 y, uint32 c)
{
uint32 ad = (y * VSV_MW) + (x >> 2), sh = (x & 3) * 4;

if (((x >> 2) < VSV_MW) && (ad < VSV_FBSIZE))
    VSV_FB (b)[ad] = (uint16)((VSV_FB (b)[ad] & ~(0xFu << sh)) | (c << sh));
}

/* One line of a character, 8 dots.  Text gets strokes of two dots, as on the VT220, where a gap remains. */

static uint32 vt_bits (uint32 ch, uint32 l)
{
uint32 bits;

switch (ch) {                                           /* these have no room for it: own forms */

    case 'M':
        return vsv_font[VSV_FNT_WM][l];

    case 'W':
        return vsv_font[VSV_FNT_WW][l];

    case 'm':
        return vsv_font[VSV_FNT_Wm][l];

    case 'w':
        return vsv_font[VSV_FNT_Ww][l];
        }
bits = vsv_font[ch][l];
return (ch < 0x20) ? bits : (bits | ((bits >> 1) & ~(bits << 1)));
}

/* Text at any position, every dot sx by sy large; bg = 16: transparent */

void vsvt_text (VSV_BD *b, int32 x, int32 y, uint32 fg, uint32 bg, uint32 sx, uint32 sy, const uint8 *s)
{
uint32 l, d, i, j;

for ( ; *s; s++, x += 8 * sx)
    for (l = 0; l < 10; l++)
        for (d = 0; d < 8; d++) {
            uint32 c = ((vt_bits (*s, l) >> (7 - d)) & 1) ? fg : bg;

            if (c < 16)
                for (j = 0; j < sy; j++)
                    for (i = 0; i < sx; i++)
                        vt_dot (b, x + (d * sx) + i, y + (l * sy) + j, c);
            }
b->crt.dirty = TRUE;
}

void vsvt_draw (VSV_BD *b)
{
VT220 *v = &b->vt;
uint32 cw, ch, x0, y0, rep, r, c, l, d, i;

if (v->dirty == 0)
    return;
if (v->selon && !v->drag) {                             /* selected text changes: end of the selection */
    int32 p0 = (v->sa < v->se) ? v->sa : v->se, p1 = (v->sa < v->se) ? v->se : v->sa;

    for (r = (uint32)(p0 / VT_COLS); r <= (uint32)(p1 / VT_COLS); r++)
        if ((v->dirty >> r) & 1)
            v->selon = FALSE;
    }
vt_geo (b, &cw, &ch, &x0, &y0);
rep = ch / 10;
for (r = 0; r < VT_ROWS; r++) {
    if (((v->dirty >> r) & 1) == 0)
        continue;
    for (c = 0; c < VT_COLS; c++) {
        VT_CELL *p = &v->cell[r][c];
        uint32 fg = vt_colour[(p->at & VTA_BLINK) ? ((p->at & VTA_BOLD) ? 4 : 2) : ((p->at & VTA_BOLD) ? 3 : 0)];
        uint32 bg = vt_colour[1];

        if (((p->at & VTA_REV) != 0) != (v->scnm != 0)) {
            uint32 t = fg;

            fg = bg;
            bg = t;
            }
        for (l = 0; l < 10; l++) {
            uint32 bits = (cw == 8) ? vt_bits (p->ch, l) : vsv_font[p->ch][l];

            if ((p->at & VTA_UNDER) && (l == 8))
                bits = 0xFF;
            if (cw == 6)                                /* the outer columns are only used by line drawing */
                bits = (bits << 1) & 0xFF;
            for (i = 0; i < rep; i++)
                for (d = 0; d < cw; d++)
                    vt_dot (b, x0 + (c * cw) + d, y0 + (r * ch) + (l * rep) + i, ((bits >> (7 - d)) & 1) ? fg : bg);
            }
        }
    }
v->dirty = 0;
b->crt.dirty = TRUE;
}

/* Copy: text is selected with the left button, shown reversed, and copied when the button is released */

static uint32 vt_unicode (uint32 ch)                    /* number in the font to Unicode */
{
static const uint16 graph[32] = {
    0x0020, 0x25C6, 0x2592, 0x2409, 0x240C, 0x240D, 0x240A, 0x00B0, 0x00B1, 0x2424, 0x240B,
    0x2518, 0x2510, 0x250C, 0x2514, 0x253C, 0x23BA, 0x23BB, 0x2500, 0x23BC, 0x23BD,
    0x251C, 0x2524, 0x2534, 0x252C, 0x2502, 0x2264, 0x2265, 0x03C0, 0x2260, 0x00A3, 0x00B7 };

if (ch < 0x20)
    return graph[ch];
return (ch == VSV_FNT_OE) ? 0x152 : ((ch == VSV_FNT_oe) ? 0x153 : ((ch == VSV_FNT_YD) ? 0x178 :
    ((ch == VSV_FNT_ERR) ? 0xFFFD : ch)));
}

static void vt_copy (VSV_BD *b)
{
VT220 *v = &b->vt;
int32 p0 = (v->sa < v->se) ? v->sa : v->se, p1 = (v->sa < v->se) ? v->se : v->sa, r, c;
char *s = (char *)malloc ((VT_ROWS * ((VT_COLS * 3) + 1)) + 1), *p = s;

if (s == NULL)
    return;
for (r = p0 / VT_COLS; r <= (p1 / VT_COLS); r++) {
    int32 c0 = (r == (p0 / VT_COLS)) ? (p0 % VT_COLS) : 0;
    int32 c1 = (r == (p1 / VT_COLS)) ? (p1 % VT_COLS) : (VT_COLS - 1);

    while ((c1 >= c0) && (v->cell[r][c1].ch == ' '))    /* no spaces at the end of a line */
        c1--;
    for (c = c0; c <= c1; c++) {
        uint32 u = vt_unicode (v->cell[r][c].ch);

        if (u < 0x80)
            *p++ = (char)u;
        else if (u < 0x800) {
            *p++ = (char)(0xC0 | (u >> 6));
            *p++ = (char)(0x80 | (u & 0x3F));
            }
        else {
            *p++ = (char)(0xE0 | (u >> 12));
            *p++ = (char)(0x80 | ((u >> 6) & 0x3F));
            *p++ = (char)(0x80 | (u & 0x3F));
            }
        }
    if (r < (p1 / VT_COLS))
        *p++ = '\n';
    }
*p = 0;
if (p != s)
    vid_set_clipboard (vsv_hd[b->num].win, s);
free (s);
}

static void vt_unselect (VSV_BD *b)
{
if (b->vt.selon)
    b->crt.dirty = TRUE;
b->vt.selon = b->vt.drag = FALSE;
}

void vsvt_mouse (VSV_BD *b, const SIM_WINDOW_INPUT *ev, uint32 last)
{
VT220 *v = &b->vt;
uint32 cw, ch, x0, y0;
int32 r, c, p;

vt_geo (b, &cw, &ch, &x0, &y0);
r = (ev->y_pos - (int32)y0) / (int32)ch;
c = (ev->x_pos - (int32)x0) / (int32)cw;
p = (LIM (r, 0, VT_ROWS - 1) * VT_COLS) + LIM (c, 0, VT_COLS - 1);
if ((ev->buttons & 1) && !(last & 1)) {                 /* left button pressed: begin here */
    vt_unselect (b);
    v->sa = v->se = p;
    v->drag = TRUE;
    }
else if (v->drag) {
    if (p != v->se) {
        v->se = p;
        v->selon = TRUE;
        b->crt.dirty = TRUE;
        }
    if (!(ev->buttons & 1)) {                           /* released: copy */
        v->drag = FALSE;
        if (v->selon)
            vt_copy (b);
        }
    }
if ((ev->buttons & 2) && !(last & 2))                   /* middle button: paste */
    vid_request_paste (vsv_hd[b->num].win);
}

t_bool vsvt_selected (VSV_BD *b, uint32 y, uint32 *x0, uint32 *x1)
{
VT220 *v = &b->vt;
uint32 cw, ch, gx, gy;
int32 p0 = (v->sa < v->se) ? v->sa : v->se, p1 = (v->sa < v->se) ? v->se : v->sa, r;

if (!v->selon || (b->mode != VSM_TERM))
    return FALSE;
vt_geo (b, &cw, &ch, &gx, &gy);
if (y < gy)
    return FALSE;
r = (int32)((y - gy) / ch);
if ((r < (p0 / VT_COLS)) || (r > (p1 / VT_COLS)))
    return FALSE;
*x0 = gx + (((r == (p0 / VT_COLS)) ? (p0 % VT_COLS) : 0) * cw);
*x1 = gx + (((r == (p1 / VT_COLS)) ? ((p1 % VT_COLS) + 1) : VT_COLS) * cw);
return TRUE;
}

t_bool vsvt_cursor (VSV_BD *b, uint32 *x, uint32 *y, uint32 *w, uint32 *h)
{
uint32 cw, ch, x0, y0;

if ((b->mode != VSM_TERM) || !b->vt.tcem || !b->blink)
    return FALSE;
vt_geo (b, &cw, &ch, &x0, &y0);
*x = x0 + (b->vt.c.x * cw);
*y = y0 + (b->vt.c.y * ch);
*w = cw;
*h = ch;
return TRUE;
}

/* Screen contents */

#define ROWS(t,b)       (((b) >= 31) ? 0xFFFFFFFFu : (((1u << ((b) + 1)) - 1) & ~((1u << (t)) - 1)))

static void vt_erase (VT220 *v, int32 y, int32 x0, int32 x1, t_bool sel)
{
int32 x;

for (x = x0; x <= x1; x++) {
    VT_CELL *p = &v->cell[y][x];

    if (sel) {                                          /* selective: attributes stay */
        if ((p->at & VTA_PROT) == 0)
            p->ch = ' ';
        }
    else {
        p->ch = ' ';
        p->at = 0;
        }
    }
v->dirty |= 1u << y;
}

static void vt_scroll (VT220 *v, int32 top, int32 bot, int32 n) /* n > 0: up */
{
int32 h = bot - top + 1, i;

n = LIM (n, -h, h);
if (n > 0) {
    memmove (v->cell[top], v->cell[top + n], (h - n) * sizeof (v->cell[0]));
    for (i = bot - n + 1; i <= bot; i++)
        vt_erase (v, i, 0, VT_COLS - 1, FALSE);
    }
else if (n < 0) {
    memmove (v->cell[top - n], v->cell[top], (h + n) * sizeof (v->cell[0]));
    for (i = top; i < top - n; i++)
        vt_erase (v, i, 0, VT_COLS - 1, FALSE);
    }
v->dirty |= ROWS (top, bot);
}

static void vt_down (VT220 *v)                          /* index */
{
if (v->c.y == v->bot)
    vt_scroll (v, v->top, v->bot, 1);
else if (v->c.y < (VT_ROWS - 1))
    v->c.y++;
v->c.wrap = FALSE;
}

static void vt_up (VT220 *v)                            /* reverse index */
{
if (v->c.y == v->top)
    vt_scroll (v, v->top, v->bot, -1);
else if (v->c.y > 0)
    v->c.y--;
v->c.wrap = FALSE;
}

static void vt_goto (VT220 *v, int32 y, int32 x)
{
int32 t = v->c.om ? v->top : 0, b = v->c.om ? v->bot : (VT_ROWS - 1);

v->c.y = LIM (y + t, t, b);
v->c.x = LIM (x, 0, VT_COLS - 1);
v->c.wrap = FALSE;
}

/* Reset: soft keeps the screen */

static void vt_soft (VT220 *v)
{
v->irm = v->ckm = v->kpam = FALSE;
v->tcem = TRUE;
v->c.om = FALSE;
v->awm = FALSE;
v->top = 0;
v->bot = VT_ROWS - 1;
v->c.at = 0;
v->c.wrap = FALSE;
v->c.g[0] = v->c.g[1] = CS_ASCII;
v->c.g[2] = v->c.g[3] = CS_SUPP;
v->c.gl = 0;
v->c.gr = 2;
v->ss = 0;
v->sv = v->c;
v->sv.x = v->sv.y = 0;
}

void vsvt_reset (VSV_BD *b)
{
VT220 *v = &b->vt;
int32 i;

memset (v, 0, sizeof (*v));
vt_soft (v);
v->awm = TRUE;
v->arm = TRUE;
for (i = 0; i < VT_ROWS; i++)
    vt_erase (v, i, 0, VT_COLS - 1, FALSE);
for (i = 8; i < VT_COLS; i += 8)
    v->tab[i] = 1;
}

/* Answers to the host */

static void vt_answer (VSV_BD *b, t_bool csi, const char *s)
{
if (csi) {
    if (b->vt.c1_8)
        vsv_send (b, 1, 0x9B);
    else {
        vsv_send (b, 1, 0x1B);
        vsv_send (b, 1, '[');
        }
    }
for ( ; *s; s++)
    vsv_send (b, 1, (uint8)*s);
}

/* Characters: DEC multinational codes to numbers in the font */

static uint8 vt_supp (uint8 c)                          /* c = 21 to 7E of the supplemental set */
{
static const uint8 none[] = { 0x24, 0x26, 0x2C, 0x2D, 0x2E, 0x2F, 0x34, 0x38, 0x3E, 0x50, 0x5E, 0x70, 0x7E, 0 };

switch (c) {

    case 0x28:                                          /* currency sign: at A4 in ISO 8859-1 */
        return 0xA4;

    case 0x57:
        return VSV_FNT_OE;

    case 0x5D:
        return VSV_FNT_YD;

    case 0x77:
        return VSV_FNT_oe;

    case 0x7D:                                          /* y diaeresis */
        return 0xFF;
        }
return strchr ((const char *)none, c) ? VSV_FNT_ERR : (uint8)(c | 0x80);
}

static void vt_print (VT220 *v, uint8 c)
{
uint8 set = v->c.g[(c & 0x80) ? v->c.gr : v->c.gl], f;
VT_CELL *p;

c &= 0x7F;
if (v->ss) {
    set = v->c.g[v->ss];
    v->ss = 0;
    }
if (c == 0x7F)
    return;
if (c == ' ')
    f = ' ';
else switch (set) {

    case CS_SUPP:
        f = vt_supp (c);
        break;

    case CS_GRAPH:
        f = (c >= 0x5F) ? (uint8)(VSV_FNT_GRAPH + (c - 0x5F)) : c;
        break;

    case CS_UK:
        f = (c == '#') ? 0xA3 : c;
        break;

    default:
        f = c;
        break;
        }
if (v->c.wrap && v->awm) {
    v->c.x = 0;
    vt_down (v);
    }
v->c.wrap = FALSE;
p = &v->cell[v->c.y][v->c.x];
if (v->irm)
    memmove (p + 1, p, (VT_COLS - 1 - v->c.x) * sizeof (*p));
p->ch = f;
p->at = v->c.at;
v->dirty |= 1u << v->c.y;
if (v->c.x < (VT_COLS - 1))
    v->c.x++;
else
    v->c.wrap = TRUE;
}

/* Modes */

static void vt_mode (VSV_BD *b, t_bool set)
{
VT220 *v = &b->vt;
uint32 i;

for (i = 0; i <= v->npar; i++) {
    if (v->priv == '?') switch (v->par[i]) {

        case 1:                                         /* cursor keys */
            v->ckm = set;
            break;

        case 3:                                         /* 132 columns: not available, but it clears the screen */
            {
            int32 y;

            for (y = 0; y < VT_ROWS; y++)
                vt_erase (v, y, 0, VT_COLS - 1, FALSE);
            v->top = 0;
            v->bot = VT_ROWS - 1;
            v->c.x = v->c.y = 0;
            v->c.wrap = FALSE;
            }
            break;

        case 5:                                         /* reverse screen */
            v->scnm = set;
            v->dirty = ROWS (0, VT_ROWS - 1);
            break;

        case 6:                                         /* origin */
            v->c.om = set;
            vt_goto (v, 0, 0);
            break;

        case 7:                                         /* autowrap */
            v->awm = set;
            break;

        case 8:                                         /* autorepeat */
            v->arm = set;
            break;

        case 25:                                        /* cursor visible */
            v->tcem = set;
            break;
            }
    else switch (v->par[i]) {

        case 4:                                         /* insert */
            v->irm = set;
            break;

        case 12:                                        /* send/receive: reset = local echo */
            v->echo = !set;
            break;

        case 20:                                        /* line feed / new line */
            v->lnm = set;
            break;
            }
    }
}

static void vt_sgr (VT220 *v)
{
uint32 i;

for (i = 0; i <= v->npar; i++) switch (v->par[i]) {

    case 0:
        v->c.at &= VTA_PROT;
        break;

    case 1:
        v->c.at |= VTA_BOLD;
        break;

    case 4:
        v->c.at |= VTA_UNDER;
        break;

    case 5:
        v->c.at |= VTA_BLINK;
        break;

    case 7:
        v->c.at |= VTA_REV;
        break;

    case 22:
        v->c.at &= ~VTA_BOLD;
        break;

    case 24:
        v->c.at &= ~VTA_UNDER;
        break;

    case 25:
        v->c.at &= ~VTA_BLINK;
        break;

    case 27:
        v->c.at &= ~VTA_REV;
        break;
        }
}

/* Control sequence */

static void vt_csi (VSV_BD *b, uint8 c)
{
VT220 *v = &b->vt;
int32 p0 = v->par[0], n = (p0 < 1) ? 1 : p0, x = v->c.x, y = v->c.y;
t_bool sel = (v->priv == '?');
VT_CELL *p = &v->cell[y][x];
char s[32];

if (v->inter) {
    if ((v->inter == '!') && (c == 'p')) {              /* soft reset */
        x = v->c.x;
        y = v->c.y;
        vt_soft (v);
        v->c.x = x;
        v->c.y = y;
        }
    else if ((v->inter == '"') && (c == 'p')) {         /* conformance level */
        if ((p0 >= 61) && (p0 <= 62)) {
            vt_soft (v);
            v->vt100 = (p0 == 61);
            v->c1_8 = !v->vt100 && !((v->npar > 0) && (v->par[1] == 1));
            }
        }
    else if ((v->inter == '"') && (c == 'q')) {         /* protect characters */
        if (p0 == 1)
            v->c.at |= VTA_PROT;
        else
            v->c.at &= ~VTA_PROT;
        }
    return;
    }
if (v->priv && (c != 'J') && (c != 'K') && (c != 'h') && (c != 'l') && (c != 'n') && (c != 'c'))
    return;
switch (c) {

    case '@':                                           /* insert characters */
        n = LIM (n, 1, VT_COLS - x);
        memmove (p + n, p, (VT_COLS - x - n) * sizeof (*p));
        vt_erase (v, y, x, x + n - 1, FALSE);
        v->c.wrap = FALSE;
        break;

    case 'A':                                           /* cursor up */
        v->c.y = LIM (y - n, (y >= v->top) ? v->top : 0, y);
        v->c.wrap = FALSE;
        break;

    case 'B':                                           /* down */
        v->c.y = LIM (y + n, y, (y <= v->bot) ? v->bot : (VT_ROWS - 1));
        v->c.wrap = FALSE;
        break;

    case 'C':                                           /* right */
        v->c.x = LIM (x + n, 0, VT_COLS - 1);
        v->c.wrap = FALSE;
        break;

    case 'D':                                           /* left */
        v->c.x = LIM (x - n, 0, VT_COLS - 1);
        v->c.wrap = FALSE;
        break;

    case 'H': case 'f':                                 /* position */
        vt_goto (v, n - 1, ((v->npar > 0) && (v->par[1] > 0)) ? (v->par[1] - 1) : 0);
        break;

    case 'J':                                           /* erase in display */
        if (p0 == 0) {
            vt_erase (v, y, x, VT_COLS - 1, sel);
            while (++y < VT_ROWS)
                vt_erase (v, y, 0, VT_COLS - 1, sel);
            }
        else if (p0 == 1) {
            vt_erase (v, y, 0, x, sel);
            while (--y >= 0)
                vt_erase (v, y, 0, VT_COLS - 1, sel);
            }
        else if (p0 == 2)
            for (y = 0; y < VT_ROWS; y++)
                vt_erase (v, y, 0, VT_COLS - 1, sel);
        v->c.wrap = FALSE;
        break;

    case 'K':                                           /* erase in line */
        if (p0 <= 2)
            vt_erase (v, y, (p0 == 0) ? x : 0, (p0 == 1) ? x : (VT_COLS - 1), sel);
        v->c.wrap = FALSE;
        break;

    case 'L':                                           /* insert lines */
    case 'M':                                           /* delete lines */
        if ((y >= v->top) && (y <= v->bot)) {
            vt_scroll (v, y, v->bot, (c == 'M') ? n : -n);
            v->c.x = 0;
            v->c.wrap = FALSE;
            }
        break;

    case 'P':                                           /* delete characters */
        n = LIM (n, 1, VT_COLS - x);
        memmove (p, p + n, (VT_COLS - x - n) * sizeof (*p));
        vt_erase (v, y, VT_COLS - n, VT_COLS - 1, FALSE);
        v->c.wrap = FALSE;
        break;

    case 'X':                                           /* erase characters */
        vt_erase (v, y, x, LIM (x + n - 1, x, VT_COLS - 1), FALSE);
        v->c.wrap = FALSE;
        break;

    case 'c':                                           /* device attributes */
        if (p0 != 0)
            break;
        if (v->priv == '>')                             /* secondary: VT220, version 1.0 */
            vt_answer (b, TRUE, ">1;10;0c");
        else if (v->priv == 0)                          /* VT220 with selective erase and 80 columns */
            vt_answer (b, TRUE, v->vt100 ? "?1;2c" : "?62;6c");
        break;

    case 'g':                                           /* clear tabs */
        if (p0 == 0)
            v->tab[x] = 0;
        else if (p0 == 3)
            memset (v->tab, 0, sizeof (v->tab));
        break;

    case 'h':
        vt_mode (b, TRUE);
        break;

    case 'l':
        vt_mode (b, FALSE);
        break;

    case 'm':
        vt_sgr (v);
        break;

    case 'n':                                           /* status reports */
        if ((v->priv == 0) && (p0 == 5))
            vt_answer (b, TRUE, "0n");
        else if ((v->priv == 0) && (p0 == 6)) {
            sprintf (s, "%d;%dR", (int)(y - (v->c.om ? v->top : 0) + 1), (int)(x + 1));
            vt_answer (b, TRUE, s);
            }
        else if (sel && (p0 == 15))                     /* no printer */
            vt_answer (b, TRUE, "?13n");
        else if (sel && (p0 == 25))                     /* user defined keys: locked */
            vt_answer (b, TRUE, "?21n");
        else if (sel && (p0 == 26))                     /* keyboard language: unknown here */
            vt_answer (b, TRUE, "?27;0n");
        break;

    case 'r': {                                         /* scrolling region */
        int32 t = n - 1, e = ((v->npar > 0) && (v->par[1] > 0)) ? (v->par[1] - 1) : (VT_ROWS - 1);

        e = LIM (e, 0, VT_ROWS - 1);
        if (t < e) {
            v->top = t;
            v->bot = e;
            vt_goto (v, 0, 0);
            }
        break;
        }
        }
}

/* Escape sequence */

static uint8 vt_set (uint8 c)                           /* final character of a character set */
{
return (c == '0') ? CS_GRAPH : ((c == '<') ? CS_SUPP : ((c == 'A') ? CS_UK : CS_ASCII));
}

static void vt_esc (VSV_BD *b, uint8 c)
{
VT220 *v = &b->vt;
int32 i, j;

switch (v->inter) {

    case 0:
        break;

    case '(': case ')': case '*': case '+':
        v->c.g[v->inter - '('] = vt_set (c);
        return;

    case '#':
        if (c == '8') {                                 /* alignment picture */
            for (i = 0; i < VT_ROWS; i++)
                for (j = 0; j < VT_COLS; j++) {
                    v->cell[i][j].ch = 'E';
                    v->cell[i][j].at = 0;
                    }
            v->dirty = ROWS (0, VT_ROWS - 1);
            v->top = 0;
            v->bot = VT_ROWS - 1;
            v->c.om = FALSE;
            vt_goto (v, 0, 0);
            }
        return;

    case ' ':
        if (c == 'F')
            v->c1_8 = FALSE;
        else if ((c == 'G') && !v->vt100)
            v->c1_8 = TRUE;
        return;

    default:
        return;
        }
switch (c) {

    case '7':
        v->sv = v->c;
        break;

    case '8':
        v->c = v->sv;
        break;

    case '=':
        v->kpam = TRUE;
        break;

    case '>':
        v->kpam = FALSE;
        break;

    case 'D':
        vt_down (v);
        break;

    case 'E':
        v->c.x = 0;
        vt_down (v);
        break;

    case 'H':
        v->tab[v->c.x] = 1;
        break;

    case 'M':
        vt_up (v);
        break;

    case 'N':
        v->ss = 2;
        break;

    case 'O':
        v->ss = 3;
        break;

    case 'Z':
        vt_answer (b, TRUE, v->vt100 ? "?1;2c" : "?62;6c");
        break;

    case 'c':                                           /* hard reset */
        vsvt_reset (b);
        break;

    case 'n':
        v->c.gl = 2;
        break;

    case 'o':
        v->c.gl = 3;
        break;

    case '|':
        v->c.gr = 3;
        break;

    case '}':
        v->c.gr = 2;
        break;

    case '~':
        v->c.gr = 1;
        break;

    case 'P': case ']': case '^': case '_': case 'X':
        v->st = PS_STRING;
        v->strend = FALSE;
        break;

    case '[':
        v->st = PS_CSI;
        memset (v->par, 0, sizeof (v->par));
        v->npar = 0;
        v->priv = v->inter = 0;
        break;
        }
}

static void vt_c0 (VSV_BD *b, uint8 c)
{
VT220 *v = &b->vt;

switch (c) {

    case 0x07:
        vsv_bell (b);
        break;

    case 0x08:
        if (v->c.x > 0)
            v->c.x--;
        v->c.wrap = FALSE;
        break;

    case 0x09:
        while (v->c.x < (VT_COLS - 1))
            if (v->tab[++v->c.x])
                break;
        break;

    case 0x0A: case 0x0B: case 0x0C:
        if (v->lnm)
            v->c.x = 0;
        vt_down (v);
        break;

    case 0x0D:
        v->c.x = 0;
        v->c.wrap = FALSE;
        break;

    case 0x0E:
        v->c.gl = 1;
        break;

    case 0x0F:
        v->c.gl = 0;
        break;

    case 0x1A:                                          /* SUB: cancels, shows an error character */
        v->st = PS_GROUND;
        v->cell[v->c.y][v->c.x].ch = VSV_FNT_ERR;
        v->dirty |= 1u << v->c.y;
        break;

    case 0x11:                                          /* XON, XOFF: for pasted text */
        v->xoff = FALSE;
        break;

    case 0x13:
        v->xoff = TRUE;
        break;

    case 0x18:                                          /* CAN */
        v->st = PS_GROUND;
        break;

    case 0x1B:
        v->st = PS_ESC;
        v->inter = 0;
        break;
        }
}

void vsvt_putc (VSV_BD *b, uint8 c)
{
VT220 *v = &b->vt;

if (v->hold) {                                          /* Hold Screen: keep it for later */
    if (v->hqn < sizeof (v->hq))
        v->hq[v->hqn++] = c;
    if (v->hqn == (sizeof (v->hq) / 2))                 /* XOFF when half full */
        vsv_send (b, 1, 0x13);
    return;
    }
if (v->st == PS_STRING) {                               /* ends with ST, CAN or SUB */
    if ((c == 0x9C) || (c == 0x18) || (c == 0x1A) || (v->strend && (c == '\\')))
        v->st = PS_GROUND;
    v->strend = (c == 0x1B);
    return;
    }
if (c < 0x20) {
    vt_c0 (b, c);
    return;
    }
if ((c >= 0x80) && (c < 0xA0)) {                        /* 8 bit control = ESC and c - 40 */
    v->st = PS_GROUND;
    v->inter = 0;
    vt_esc (b, (uint8)(c - 0x40));
    return;
    }
switch (v->st) {

    case PS_GROUND:
        vt_print (v, c);
        break;

    case PS_ESC:
        c &= 0x7F;
        if (c < 0x30)
            v->inter = c;
        else {
            v->st = PS_GROUND;
            vt_esc (b, c);
            }
        break;

    case PS_CSI:
        c &= 0x7F;
        if ((c >= '0') && (c <= '9')) {
            if (v->par[v->npar] < 10000)
                v->par[v->npar] = (v->par[v->npar] * 10) + (c - '0');
            }
        else if (c == ';') {
            if (v->npar < 15)
                v->npar++;
            }
        else if ((c >= 0x3C) && (c <= 0x3F))
            v->priv = c;
        else if (c < 0x30)
            v->inter = c;
        else if (c >= 0x40) {
            v->st = PS_GROUND;
            if (c != 0x7F)
                vt_csi (b, c);
            }
        break;
        }
}

/* Keyboard.  Characters come as the host computer's keyboard makes them, whatever its language is;
   function keys come from their position, as on the VAXstation simulators where possible. */

static void vt_hold (VSV_BD *b)
{
VT220 *v = &b->vt;
uint8 q[sizeof (v->hq)];
uint32 i, n = v->hqn;

v->hold = !v->hold;
if (v->hold)
    return;
memcpy (q, v->hq, n);
v->hqn = 0;
for (i = 0; i < n; i++)
    vsvt_putc (b, q[i]);
if (n >= (sizeof (v->hq) / 2))
    vsv_send (b, 1, 0x11);
}

static void vt_type (VSV_BD *b, uint8 c)                /* typed character: to the host, and local echo */
{
vsv_send (b, 1, c);
if (b->vt.echo)
    vsvt_putc (b, c);
}

static int32 vt_mcs (VSV_BD *b, uint32 u)               /* Unicode to DEC multinational, -1 = not there */
{
uint8 c;

if (u < 0x80)
    c = (uint8)u;
else if (u == 0xA4)
    c = 0xA8;
else if (u == 0x152)
    c = 0xD7;
else if (u == 0x153)
    c = 0xF7;
else if (u == 0x178)
    c = 0xDD;
else if (u == 0xFF)
    c = 0xFD;
else if ((u > 0xA0) && (u <= 0xFF) && (vt_supp ((uint8)(u & 0x7F)) == (uint8)u))
    c = (uint8)u;
else                                                    /* not in the character set */
    return -1;
return ((c >= 0x80) && b->vt.vt100) ? (c & 0x7F) : c;
}

static void vt_ucs (VSV_BD *b, uint32 u)                /* typed character */
{
int32 c = vt_mcs (b, u);

if (c < 0)
    vsv_bell (b);
else
    vt_type (b, (uint8)c);
}

/* Paste: the text goes to the host like typed characters, but not faster than it takes them */

void vsvt_paste (VSV_BD *b, uint32 room)
{
VSV_HD *h = &vsv_hd[b->num];
const uint8 *p;

if (h->paste == NULL) {
    h->paste = vid_get_paste (h->win);
    h->pastep = 0;
    }
if (h->paste == NULL)
    return;
if (b->mode != VSM_TERM) {                              /* no terminal: forget it */
    free (h->paste);
    h->paste = NULL;
    return;
    }
for (p = (const uint8 *)h->paste + h->pastep; *p && room && !b->vt.xoff; room--) {
    uint32 u = *p++, n = (u < 0xC0) ? 0 : ((u < 0xE0) ? 1 : ((u < 0xF0) ? 2 : 3));
    int32 c;

    if (n > 0)
        u &= (0x3F >> n);
    for ( ; (n > 0) && ((*p & 0xC0) == 0x80); n--)
        u = (u << 6) | (*p++ & 0x3F);
    if ((u == '\r') && (*p == '\n'))                    /* Windows line end: LF alone is enough */
        continue;
    if ((u == '\n') || (u == '\r'))
        c = '\r';
    else if ((u == '\t') || (u >= 0x20))
        c = (u == 0x7F) ? -1 : vt_mcs (b, (u == 0xA0) ? ' ' : u);
    else
        continue;                                       /* no other control characters */
    vt_type (b, (uint8)((c < 0) ? '?' : c));
    }
h->pastep = (size_t)(p - (const uint8 *)h->paste);
if (*p == 0) {
    free (h->paste);
    h->paste = NULL;
    }
}

/* Character of a key on a US keyboard, 0 = the key has none */

static uint8 vt_uschar (uint32 k, uint32 mod)
{
static const struct { uint32 key; char c, shift; } pu[] = {
    { SIM_KEY_BACKQUOTE, '`', '~' }, { SIM_KEY_MINUS, '-', '_' }, { SIM_KEY_EQUALS, '=', '+' },
    { SIM_KEY_LEFT_BRACKET, '[', '{' }, { SIM_KEY_RIGHT_BRACKET, ']', '}' }, { SIM_KEY_BACKSLASH, '\\', '|' },
    { SIM_KEY_SEMICOLON, ';', ':' }, { SIM_KEY_SINGLE_QUOTE, '\'', '"' }, { SIM_KEY_COMMA, ',', '<' },
    { SIM_KEY_PERIOD, '.', '>' }, { SIM_KEY_SLASH, '/', '?' }, { SIM_KEY_LEFT_BACKSLASH, '<', '>' },
    { SIM_KEY_SPACE, ' ', ' ' } };
t_bool shift = ((mod & SIM_KEYMOD_SHIFT) != 0);
uint32 i;

if ((k >= SIM_KEY_A) && (k <= SIM_KEY_Z))
    return (uint8)((shift || (mod & SIM_KEYMOD_CAPS) ? 'A' : 'a') + (k - SIM_KEY_A));
if ((k >= SIM_KEY_0) && (k <= SIM_KEY_9))
    return (uint8)(shift ? ")!@#$%^&*("[k - SIM_KEY_0] : ('0' + (k - SIM_KEY_0)));
for (i = 0; i < (sizeof (pu) / sizeof (pu[0])); i++)
    if (k == pu[i].key)
        return (uint8)(shift ? pu[i].shift : pu[i].c);
return 0;
}

void vsvt_key (VSV_BD *b, const SIM_WINDOW_INPUT *ev)
{
/* keypad: normal character, application character */
static const struct { uint32 key; char norm, app; } kp[] = {
    { SIM_KEY_KP_INSERT, '0', 'p' }, { SIM_KEY_KP_END, '1', 'q' }, { SIM_KEY_KP_DOWN, '2', 'r' },
    { SIM_KEY_KP_PAGE_DOWN, '3', 's' }, { SIM_KEY_KP_LEFT, '4', 't' }, { SIM_KEY_KP_5, '5', 'u' },
    { SIM_KEY_KP_RIGHT, '6', 'v' }, { SIM_KEY_KP_HOME, '7', 'w' }, { SIM_KEY_KP_UP, '8', 'x' },
    { SIM_KEY_KP_PAGE_UP, '9', 'y' }, { SIM_KEY_KP_DELETE, '.', 'n' }, { SIM_KEY_KP_ADD, ',', 'l' },
    { SIM_KEY_KP_ENTER, '\r', 'M' }, { SIM_KEY_NUM_LOCK, 0, 'P' }, { SIM_KEY_KP_DIVIDE, 0, 'Q' },
    { SIM_KEY_KP_MULTIPLY, 0, 'R' }, { SIM_KEY_KP_SUBTRACT, 0, 'S' } };
static const struct { uint32 key; const char *seq; } ed[] = {
    { SIM_KEY_HOME, "1~" }, { SIM_KEY_INSERT, "2~" }, { SIM_KEY_DELETE, "3~" }, { SIM_KEY_END, "4~" },
    { SIM_KEY_PAGE_UP, "5~" }, { SIM_KEY_PAGE_DOWN, "6~" } };
VT220 *v = &b->vt;
uint32 i, k = b->uskbd ? ev->pos : ev->key;
char s[4];

if (ev->state == SIM_KEYPRESS_TEXT) {
    if (!v->swallow && !b->uskbd)
        vt_ucs (b, ev->ucs);
    v->swallow = FALSE;
    return;
    }
v->swallow = FALSE;
if ((ev->state != SIM_KEYPRESS_DOWN) && ((ev->state != SIM_KEYPRESS_REPEAT) || !v->arm)) {
    if (ev->state == SIM_KEYPRESS_REPEAT)
        v->swallow = TRUE;                              /* no autorepeat for characters either */
    return;
    }
if (((k == SIM_KEY_C) || (k == SIM_KEY_V) || (k == SIM_KEY_INSERT)) && /* clipboard */
    ((ev->mod & SIM_KEYMOD_GUI) ||
     ((ev->mod & SIM_KEYMOD_SHIFT) && ((ev->mod & SIM_KEYMOD_CTRL) || (k == SIM_KEY_INSERT))))) {
    if (ev->state == SIM_KEYPRESS_DOWN) {
        if (k != SIM_KEY_C)
            vid_request_paste (vsv_hd[b->num].win);
        else if (v->selon)
            vt_copy (b);
        }
    v->swallow = TRUE;
    return;
    }
if ((k < SIM_KEY_ALT_L) || (k > SIM_KEY_MENU)) {        /* any other key ends the selection, and stops pasting */
    vt_unselect (b);
    if (vsv_hd[b->num].paste) {
        free (vsv_hd[b->num].paste);
        vsv_hd[b->num].paste = NULL;
        v->swallow = TRUE;
        return;
        }
    }
if ((ev->mod & SIM_KEYMOD_CTRL) && ((ev->mod & SIM_KEYMOD_ALTGR) == 0)) { /* control characters */
    int32 c = -1;

    if ((k >= SIM_KEY_A) && (k <= SIM_KEY_Z))
        c = (int32)(k - SIM_KEY_A) + 1;
    else switch (k) {

        case SIM_KEY_SPACE: case SIM_KEY_2:
            c = 0x00;
            break;

        case SIM_KEY_3: case SIM_KEY_LEFT_BRACKET:
            c = 0x1B;
            break;

        case SIM_KEY_4: case SIM_KEY_BACKSLASH:
            c = 0x1C;
            break;

        case SIM_KEY_5: case SIM_KEY_RIGHT_BRACKET:
            c = 0x1D;
            break;

        case SIM_KEY_6: case SIM_KEY_BACKQUOTE:
            c = 0x1E;
            break;

        case SIM_KEY_7: case SIM_KEY_SLASH: case SIM_KEY_MINUS:
            c = 0x1F;
            break;

        case SIM_KEY_8:
            c = 0x7F;
            break;
            }
    if (c >= 0) {
        vt_type (b, (uint8)c);
        v->swallow = TRUE;
        return;
        }
    }
if (b->uskbd && ((ev->mod & (SIM_KEYMOD_ALT | SIM_KEYMOD_GUI)) == 0)) { /* not the host system's character */
    uint8 c = vt_uschar (k, ev->mod);

    if (c != 0) {
        vt_type (b, c);
        return;
        }
    }
for (i = 0; i < (sizeof (kp) / sizeof (kp[0])); i++)
    if (k == kp[i].key) {
        if ((ev->state == SIM_KEYPRESS_REPEAT) && (kp[i].norm == 0))
            return;
        if (v->kpam || (kp[i].norm == 0)) {
            sprintf (s, "\033O%c", kp[i].app);
            vt_answer (b, FALSE, s);
            }
        else {
            vt_type (b, (uint8)kp[i].norm);
            if ((kp[i].norm == '\r') && v->lnm)
                vt_type (b, '\n');
            }
        v->swallow = TRUE;
        return;
        }
if (!v->vt100)
    for (i = 0; i < (sizeof (ed) / sizeof (ed[0])); i++)
        if (k == ed[i].key) {
            vt_answer (b, TRUE, ed[i].seq);
            return;
            }
switch (k) {

    case SIM_KEY_UP: case SIM_KEY_DOWN: case SIM_KEY_LEFT: case SIM_KEY_RIGHT:
        s[0] = (k == SIM_KEY_UP) ? 'A' : ((k == SIM_KEY_DOWN) ? 'B' : ((k == SIM_KEY_RIGHT) ? 'C' : 'D'));
        s[1] = 0;
        if (v->ckm)
            vt_answer (b, FALSE, "\033O");
        vt_answer (b, !v->ckm, s);
        break;

    case SIM_KEY_ENTER:
        vt_type (b, '\r');
        if (v->lnm)
            vt_type (b, '\n');
        break;

    case SIM_KEY_BACKSPACE:                             /* the <X| key */
        vt_type (b, 0x7F);
        break;

    case SIM_KEY_TAB:
        vt_type (b, '\t');
        break;

    case SIM_KEY_ESC:
    case SIM_KEY_F11:
        vt_type (b, 0x1B);
        break;

    case SIM_KEY_F12:
        vt_type (b, 0x08);
        break;

    case SIM_KEY_F1:                                    /* Hold Screen */
        if (ev->state == SIM_KEYPRESS_DOWN)
            vt_hold (b);
        break;

    case SIM_KEY_F5:                                    /* Break */
        if (ev->state == SIM_KEYPRESS_DOWN)
            vsv_break (b);
        break;
        }
}
