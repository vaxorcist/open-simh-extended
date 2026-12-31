/* open-simh-extended/PDP11/hd63484.h  v1

   hd63484.h: Hitachi HD63484 Advanced CRT Controller (ACRTC) definitions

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

#ifndef HD63484_H_
#define HD63484_H_ 0

#include "sim_defs.h"

#define ACRTC_NREG      128                             /* control registers r00-rFF (words) */
#define ACRTC_NPR       32                              /* drawing parameter registers */
#define ACRTC_NPTN      16                              /* pattern RAM (words) */
#define ACRTC_NCMD      8                               /* longest fixed length command (words) */
#define ACRTC_NRF       8                               /* read FIFO (words) */

/* Control registers: byte address / 2 */

#define ACR_CCR         (0x02 >> 1)                     /* command control */
#define ACR_OMR         (0x04 >> 1)                     /* operation mode */
#define ACR_DCR         (0x06 >> 1)                     /* display control */
#define ACR_HSR         (0x82 >> 1)                     /* horizontal sync */
#define ACR_HDR         (0x84 >> 1)                     /* horizontal display */
#define ACR_SP1         (0x8A >> 1)                     /* rasters of the base screen */
#define ACR_SP0         (0x8C >> 1)                     /* rasters of the upper screen */
#define ACR_SP2         (0x8E >> 1)                     /* rasters of the lower screen */
#define ACR_SCR(n)      ((0xC0 + ((n) * 8)) >> 1)       /* screen n: RAR, MWR, SARH, SARL */

#define CCR_ABT         0x8000                          /* abort */
#define CCR_V_GBM       8                               /* graphic bit mode */
#define CCR_M_GBM       7
#define OMR_STR         0x4000                          /* start */
#define DCR_SE1         0x4000                          /* base screen displayed */

/* Status register */

#define ACS_CER         0x80                            /* command error */
#define ACS_ARD         0x40                            /* area detect */
#define ACS_CED         0x20                            /* command end */
#define ACS_LPD         0x10                            /* light pen */
#define ACS_RFF         0x08                            /* read FIFO full */
#define ACS_RFR         0x04                            /* read FIFO ready */
#define ACS_WFR         0x02                            /* write FIFO ready */
#define ACS_WFE         0x01                            /* write FIFO empty */

/* Drawing parameter registers */

#define APR_CL0         0
#define APR_CL1         1
#define APR_CCMP        2
#define APR_EDG         3
#define APR_MASK        4
#define APR_PRC0        5                               /* pattern pointer and zoom counts */
#define APR_PRC1        6                               /* pattern start */
#define APR_PRC2        7                               /* pattern end and zoom */
#define APR_XMIN        8
#define APR_YMIN        9
#define APR_XMAX        10
#define APR_YMAX        11
#define APR_RWPH        12
#define APR_RWPL        13
#define APR_DPH         16
#define APR_DPL         17
#define APR_CPX         18
#define APR_CPY         19

typedef struct {
    uint16 *fb;                                         /* frame buffer (words, first pixel in the low bits) */
    uint32 fbmask;                                      /* size of the frame buffer in words - 1 */
    uint32 ar;                                          /* address register */
    uint32 sr;                                          /* status: CER, ARD, CED */
    uint16 reg[ACRTC_NREG];                             /* control registers */
    uint16 pr[ACRTC_NPR];                               /* drawing parameter registers */
    uint16 ptn[ACRTC_NPTN];                             /* pattern RAM */
    int32 cpx, cpy;                                     /* current pointer */
    uint32 org;                                         /* origin: word address */
    uint32 orgd;                                        /* origin: dot (bit) address */
    uint32 orgs;                                        /* origin: screen number */
    uint16 cmd[ACRTC_NCMD];                             /* command being collected */
    uint32 ncmd;                                        /* its words so far */
    uint32 left;                                        /* words (or points) still to come */
    int32 px, py;                                       /* first point of a polygon */
    uint32 half;                                        /* x of the next point was received */
    int32 tx;                                           /* that x */
    uint32 rcnt;                                        /* words still to be read by a DMA read */
    int32 rx, ry;                                       /* its position */
    uint16 rf[ACRTC_NRF];                               /* read FIFO */
    uint32 rfn;
    t_bool dirty;                                       /* frame buffer or display registers changed */
    } ACRTC;

void acrtc_init (ACRTC *a, uint16 *fb, uint32 words);   /* power up: connect the frame buffer */
void acrtc_reset (ACRTC *a);                            /* RES input */
void acrtc_wr (ACRTC *a, uint32 rs, uint32 data);       /* 16 bit write: rs 0 = address, 1 = register/FIFO */
uint32 acrtc_rd (ACRTC *a, uint32 rs);                  /* 16 bit read: rs 0 = status, 1 = register/FIFO */
void acrtc_set (ACRTC *a, uint32 rg, uint32 data);      /* write a control register (byte address) */
void acrtc_cmd (ACRTC *a, uint32 data);                 /* write a word to the write FIFO */
void acrtc_line (ACRTC *a, uint32 y, uint32 dots, uint8 *pix); /* one raster of the 4 bit per dot display */

#endif
