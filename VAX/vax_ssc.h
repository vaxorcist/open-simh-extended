/* vax_ssc.h: CVAX system support chip (SSC), shared by the CVAX systems

   Copyright (c) 1998-2019, Robert M Supnik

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
   ROBERT M SUPNIK BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
   IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
   CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

   Except as contained in this notice, the name of Robert M Supnik shall not be
   used in advertising or otherwise to promote the sale, use or other dealings
   in this Software without prior written authorization from Robert M Supnik.

   22-Dec-2026  Ulli    tmr_gstart, tmr_tstart (SSC_MAX_IPUS, vax_ssc.c)
   21-Dec-2026  Ulli    Taken out of vax_sysdev.c (docs/VAX6000_plan.md,
                        decision D-6), so that the MicroVAX 3900 (KA655)
                        and the VAX 6000 (KA62A, one SSC per CPU) share
                        one SSC model.

   The SSC model holds the SSC's own registers: base address,
   configuration, bus timeout, output port, the two programmable
   timers and the two address strobes.  Everything else the SSC does
   for a system stays with the system:
   - the registers the SSC mirrors for the CVAX's console IPRs (TODR,
     the console storage registers CSRS..CSTD, RXCS..TXDB, SSC
     register numbers 1B-23) go through the context's ipr_rd/ipr_wr
     routines (the KA655: vax_stddev.c and vax_sysdev.c);
   - the battery-backed RAM (NVR device) and the TOY (vax_stddev.c);
   - the timer interrupts (the context's tmr_int routine sets or clears
     the system's interrupt request);
   - whether the CPU is running ROM code (the context's in_rom routine:
     the KA655 ROM's self-test needs instruction-counted short timer
     delays, see vax_ssc.c).

   A system keeps one SSC_CTX per SSC (one per CPU on the VAX 6000) and
   calls ssc_ctx_init once at start-up, then ssc_reg_rd/ssc_reg_wr with
   the SSC register number ((pa - SSC base) >> 2), ssc_ctx_reset on
   every reset and ssc_ctx_powerup on a power-up reset.
*/

#ifndef VAX_SSC_H_
#define VAX_SSC_H_  0

#include "sim_defs.h"

/* SSC base register */

#define SSCBASE_MBO     0x20000000                      /* must be one */
#define SSCBASE_RW      0x1FFFFC00                      /* base address */

/* SSC configuration register */

#define SSCCNF_BLO      0x80000000                      /* batt low W1C */
#define SSCCNF_IVD      0x08000000                      /* int dsbl NI */
#define SSCCNF_IPL      0x03000000                      /* int IPL NI */
#define SSCCNF_ROM      0x00F70000                      /* ROM param NI */
#define SSCCNF_CTLP     0x00008000                      /* ctrl P enb */
#define SSCCNF_BAUD     0x00007700                      /* baud rates NI */
#define SSCCNF_ADS      0x00000077                      /* addr strb NI */
#define SSCCNF_W1C      SSCCNF_BLO
#define SSCCNF_RW       0x0BF7F777

/* SSC timeout register */

#define SSCBTO_BTO      0x80000000                      /* timeout W1C */
#define SSCBTO_RWT      0x40000000                      /* read/write W1C */
#define SSCBTO_INTV     0x00FFFFFF                      /* interval NI */
#define SSCBTO_W1C      (SSCBTO_BTO | SSCBTO_RWT)
#define SSCBTO_RW       SSCBTO_INTV

/* SSC output port */

#define SSCOTP_MASK     0x0000000F                      /* output port */

/* SSC timer control/status */

#define TMR_CSR_ERR     0x80000000                      /* error W1C */
#define TMR_CSR_DON     0x00000080                      /* done W1C */
#define TMR_CSR_IE      0x00000040                      /* int enb */
#define TMR_CSR_SGL     0x00000020                      /* single WO */
#define TMR_CSR_XFR     0x00000010                      /* xfer WO */
#define TMR_CSR_STP     0x00000004                      /* stop */
#define TMR_CSR_RUN     0x00000001                      /* run */
#define TMR_CSR_W1C     (TMR_CSR_ERR | TMR_CSR_DON)
#define TMR_CSR_RW      (TMR_CSR_IE | TMR_CSR_STP | TMR_CSR_RUN)

/* SSC timer intervals */

#define TMR_INC         10000U                          /* usec/interval */

/* SSC timer vector */

#define TMR_VEC_MASK    0x000003FC                      /* vector */

/* SSC address strobes */

#define SSCADS_MASK     0x3FFFFFFC                      /* match or mask */

/* SSC register numbers ((pa - SSC base) >> 2) that are mirrors of the
   CVAX's console IPRs; the system answers them (ipr_rd/ipr_wr) */

#define SSC_RG_IPR_LO   0x1B                            /* TODR */
#define SSC_RG_IPR_HI   0x23                            /* TXDB */

/* Debug flags of the device that owns the timer units (the KA655's SYSD;
   the values are those SYSD always had, so SET SYSD DEBUG=... is unchanged) */

#define SSC_DBG_REGR    0x0001                          /* timer register read */
#define SSC_DBG_REGW    0x0002                          /* timer register write */
#define SSC_DBG_INT     0x0004                          /* timer interrupt */
#define SSC_DBG_SCHD    0x0008                          /* timer scheduling */
#define SSC_DBG_TODR    0x0010                          /* TODR access */
#define SSC_DBG_CNF     0x0020                          /* CNF access */

#define SSC_NUM_TMR     2                               /* timers per SSC */

/* One SSC */

typedef struct ssc_ctx SSC_CTX;
struct ssc_ctx {
    int32       base;                                   /* base address register */
    int32       cnf;                                    /* configuration register */
    int32       bto;                                    /* bus timeout register */
    int32       otp;                                    /* output port */
    int32       tmr_csr[SSC_NUM_TMR];                   /* timer control/status */
    uint32      tmr_tir[SSC_NUM_TMR];                   /* timer current interval */
    uint32      tmr_tnir[SSC_NUM_TMR];                  /* timer next interval */
    int32       tmr_tivr[SSC_NUM_TMR];                  /* timer vector */
    t_bool      tmr_inst[SSC_NUM_TMR];                  /* waiting instructions, not usecs */
    double      tmr_gstart[SSC_NUM_TMR];                /* sim_gtime at the last schedule */
    uint32      tmr_tstart[SSC_NUM_TMR];                /* TIR at the last schedule */
    int32       adsm[SSC_NUM_TMR];                      /* address strobe match */
    int32       adsk[SSC_NUM_TMR];                      /* address strobe mask */
    /* set by the system with ssc_ctx_init: */
    DEVICE      *dev;                                   /* owner of the timer units (debug) */
    UNIT        *tmr_unit;                              /* SSC_NUM_TMR timer units */
    int32       reset_base;                             /* base register at power-up */
    void        (*tmr_int)(SSC_CTX *ssc, int32 tmr, t_bool set);/* timer int request */
    int32       (*ipr_rd)(SSC_CTX *ssc, int32 rg);      /* console IPR mirrors, read */
    void        (*ipr_wr)(SSC_CTX *ssc, int32 rg, int32 val); /* and write */
    t_bool      (*in_rom)(void);                        /* CPU running ROM code? (or NULL) */
    };

extern BITFIELD ssc_cnf_bits[];                         /* for REG ...DATADF */
extern BITFIELD tmr_csr_bits[];

void ssc_ctx_init (SSC_CTX *ssc, DEVICE *dev, UNIT *tmr_unit, int32 reset_base,
    void (*tmr_int)(SSC_CTX *ssc, int32 tmr, t_bool set),
    int32 (*ipr_rd)(SSC_CTX *ssc, int32 rg),
    void (*ipr_wr)(SSC_CTX *ssc, int32 rg, int32 val),
    t_bool (*in_rom)(void));
int32 ssc_reg_rd (SSC_CTX *ssc, int32 rg);
void ssc_reg_wr (SSC_CTX *ssc, int32 rg, int32 val, int32 lnt, int32 pa);
t_stat ssc_tmr_svc (UNIT *uptr);
int32 ssc_tmr_inta (SSC_CTX *ssc, int32 tmr);
void ssc_ctx_reset (SSC_CTX *ssc);
void ssc_ctx_powerup (SSC_CTX *ssc);

#endif
