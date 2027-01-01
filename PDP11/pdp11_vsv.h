/* open-simh-extended/PDP11/pdp11_vsv.h  v1

   pdp11_vsv.h: VSV21 graphics controller: data shared by its modules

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

   31-Dec-2026  Ulli and Claude (Anthropic)  New device
*/

#ifndef PDP11_VSV_H_
#define PDP11_VSV_H_ 0

#include "sim_defs.h"
#include "sim_video.h"
#include "hd63484.h"

#define VSV_BOARDS      4                               /* most boards */
#define VSV_FBSIZE      (1u << 17)                      /* pixel memory: words of 4 dots */
#define VSV_MW          160                             /* words per line of the pixel memory */
#define VSV_NVBASE      0x008000                        /* 68000 addresses: non-volatile RAM */
#define VSV_NVSIZE      256                             /* bytes */
#define VSV_RAMBASE     0x010000                        /* RAM */
#define VSV_RAMSIZE     0x080000                        /* bytes */
#define VSV_PAGE        4096                            /* bytes per RAM page of the host commands */
#define VSV_DUART       0xA00020                        /* DUART with counter and NVRAM store output, odd bytes */
#define VSV_CLUT        0xA00060                        /* colour look-up table, 16 words */

/* Terminal */

#define VT_ROWS         24
#define VT_COLS         80

#define VTA_BOLD        0x01                            /* attributes of a character */
#define VTA_UNDER       0x02
#define VTA_BLINK       0x04
#define VTA_REV         0x08
#define VTA_PROT        0x10                            /* protected from selective erase */

typedef struct {
    uint8 ch;                                           /* number in vsv_font */
    uint8 at;
    } VT_CELL;

typedef struct {
    int32 x, y;                                         /* cursor */
    t_bool wrap;                                        /* at the right margin: next character wraps */
    uint8 at;                                           /* attributes */
    uint8 g[4];                                         /* character sets G0-G3 */
    uint8 gl, gr;                                       /* in use on the left and right side */
    t_bool om;                                          /* origin mode */
    } VT_CUR;

typedef struct {
    VT_CELL cell[VT_ROWS][VT_COLS];
    VT_CUR c;                                           /* current state */
    VT_CUR sv;                                          /* saved by DECSC */
    uint8 ss;                                           /* single shift: set for the next character, 0 = none */
    int32 top, bot;                                     /* scrolling region */
    uint8 tab[VT_COLS];
    t_bool irm, lnm, ckm, kpam, scnm, awm, arm, tcem;   /* modes */
    t_bool c1_8;                                        /* sends 8 bit controls */
    t_bool vt100;                                       /* level 1: VT100 */
    t_bool echo;                                        /* local echo */
    t_bool hold;                                        /* Hold Screen */
    uint32 st;                                          /* parser state */
    int32 par[16];                                      /* parameters */
    uint32 npar;
    uint8 priv, inter;                                  /* private marker, intermediate character */
    t_bool strend;                                      /* ESC inside a string */
    uint32 dirty;                                       /* rows to be drawn */
    t_bool swallow;                                     /* a keypad key was handled: ignore its character */
    uint8 hq[512];                                      /* characters held back by Hold Screen */
    uint32 hqn;
    t_bool xoff;                                        /* the host sent XOFF */
    t_bool selon;                                       /* text is selected with the mouse */
    t_bool drag;                                        /* button is still down */
    int32 sa, se;                                       /* selection: first and last place, row * 80 + column */
    } VT220;

/* Board */

#define VSV_TXQ         256                             /* serial output queue */
#define VSV_PKT         4                               /* status packets that can wait */
#define VSV_PKTL        40                              /* longest one */

typedef struct vsv_board {
    uint32 num;
    /* host interface */
    uint32 csr;                                         /* status register */
    uint32 pout;                                        /* parameter register to the host */
    uint32 cmd, pin;                                    /* registers from the host */
    t_bool cmdv, pinv;                                  /* they were written */
    uint32 par[8];                                      /* parameters since the last command */
    uint32 npar;
    uint32 dmaa;                                        /* last DMA address */
    uint32 ie;                                          /* interrupts enabled: bit 1 parameter, bit 0 ready */
    t_bool irq;                                         /* interrupt requested */
    t_bool ready;                                       /* firmware runs */
    t_bool dma;                                         /* DMA buffers are defined */
    t_bool stop;                                        /* stopped after a fatal error */
    t_bool ackw;                                        /* status packet waits for PI.ACK */
    uint32 cbuf, cblen, sbuf, sblen;                    /* command and status buffer: address, length in words */
    uint16 pkt[VSV_PKT][VSV_PKTL];
    uint32 pktn, pkti;                                  /* packets, next word of the first one */
    /* 68000 side */
    uint8 nv[VSV_NVSIZE];                               /* NVRAM: working copy */
    uint8 nvs[VSV_NVSIZE];                              /* stored copy */
    uint32 nvcnt;                                       /* number of store cycles */
    /* video */
    ACRTC crt;
    uint16 clut[16];                                    /* colours: RGB, 4 bits each */
    uint16 bclut[16];                                   /* second colours of the blinking ones */
    uint32 bmask;                                       /* colours that blink */
    t_bool blink;                                       /* blink and cursor timer runs */
    uint32 res;                                         /* resolution switches: bit 1 = 512 dots, bit 0 = high */
    uint32 w, h;                                        /* that resolution */
    t_bool uskbd;                                       /* keys by their position, as on a US keyboard */
    uint32 scale;                                       /* size of the window: n * 640 by n * 480 */
    t_bool novideo;                                     /* window switched off by the user */
    /* firmware */
    uint32 mode;                                        /* self-test, picture, terminal */
    uint32 tick;                                        /* 1/60 s since the start of the mode */
    uint32 frames;                                      /* 1/60 s, for blinking */
    uint32 leds;                                        /* bit 0 = green, bit 1 = red */
    uint32 kbcode;                                      /* keyboard version */
    t_bool nvok;                                        /* parameters are in the NVRAM */
    t_bool noinit;                                      /* switch E48-8 off: BUSINIT is ignored */
    t_bool loopback;                                    /* loopback connectors on the serial ports */
    VT220 vt;
    /* serial ports */
    uint8 txq[4][VSV_TXQ];
    uint32 txh[4], txn[4];
    uint32 rdport, rdwant, rdhave;                      /* micro-diagnostic that reads from a port */
    uint8 rdbuf[256];
    t_bool rdon;
    int32 mx, my;                                       /* mouse motion for the pointing device */
    uint32 mb, mbs;                                     /* its buttons: now, last sent */
    } VSV_BD;

/* Data of a board that belong to the running simulator: they are not saved */

typedef struct {
    uint16 *fb;                                         /* pixel memory */
    uint16 *ram;                                        /* RAM of the 68000 */
    VID_DISPLAY *win;                                   /* window */
    t_bool winfail;                                     /* it could not be opened */
    uint8 *shown;                                       /* dots as shown in the window */
    uint32 *lbuf;                                       /* lines for the window */
    uint16 pal[16];                                     /* colours as shown */
    uint32 cur;                                         /* cursor as shown */
    t_bool all;                                         /* show everything again */
    uint32 frames;                                      /* copy of the board's: differs after RESTORE */
    char *paste;                                        /* text that is being pasted */
    size_t pastep;                                      /* position in it */
    } VSV_HD;

extern VSV_HD vsv_hd[VSV_BOARDS];

#define VSV_FB(b)       (vsv_hd[(b)->num].fb)
#define VSV_RAM(b)      (vsv_hd[(b)->num].ram)

/* Modes of the firmware */

#define VSM_TEST1       0                               /* self-test, both LEDs on */
#define VSM_TEST2       1                               /* red on, green off */
#define VSM_PICT        2                               /* test picture until a key is pressed */
#define VSM_TERM        3                               /* terminal */

/* pdp11_vsv.c */

void vsv_send (VSV_BD *b, uint32 port, uint8 c);        /* queue a character for a serial port */
void vsv_break (VSV_BD *b);                             /* BREAK on the host port */
void vsv_bell (VSV_BD *b);
uint32 vsv_io_rd (VSV_BD *b, uint32 a);                 /* 68000 reads and writes: words */
void vsv_io_wr (VSV_BD *b, uint32 a, uint32 d, uint32 mask);

/* pdp11_vsv_cpu.c */

#define VSV_CPU_OK      0                               /* program returned */
#define VSV_CPU_TIME    1                               /* too many instructions */

uint32 vsv_cpu_call (VSV_BD *b, uint32 pc, uint32 cycles, uint32 *d0); /* call a program in the board's RAM */

/* pdp11_vsv_vt.c */

void vsvt_reset (VSV_BD *b);                              /* start the terminal with an empty screen */
void vsvt_putc (VSV_BD *b, uint8 c);                      /* character from the host */
void vsvt_key (VSV_BD *b, const SIM_WINDOW_INPUT *ev);    /* key or character of the window */
void vsvt_mouse (VSV_BD *b, const SIM_WINDOW_INPUT *ev, uint32 last); /* select text */
void vsvt_paste (VSV_BD *b, uint32 room);               /* send pasted text, at most room characters */
t_bool vsvt_selected (VSV_BD *b, uint32 y, uint32 *x0, uint32 *x1); /* selected dots of a line, to x1 - 1 */
void vsvt_draw (VSV_BD *b);                               /* bring changed rows into the pixel memory */
t_bool vsvt_cursor (VSV_BD *b, uint32 *x, uint32 *y, uint32 *w, uint32 *h); /* cursor visible? and where */
void vsvt_text (VSV_BD *b, int32 x, int32 y, uint32 fg, uint32 bg, uint32 sx, uint32 sy, const uint8 *s); /* text at a dot */

#endif
