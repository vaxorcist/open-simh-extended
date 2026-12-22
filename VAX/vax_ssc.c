/* vax_ssc.c: CVAX system support chip (SSC), shared by the CVAX systems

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

   22-Dec-2026  Ulli    SSC_MAX_IPUS: a model can cap the instructions per
                        microsecond that a TIR read implies (VAX 6000: VMS
                        V5.5 computes spin wait loop counts from its SSC
                        timer calibration; on a fast host the product
                        overflowed 32 bits: CPUSPINWAIT bug checks)
   21-Dec-2026  Ulli    Taken out of vax_sysdev.c (docs/VAX6000_plan.md,
                        decision D-6): the SSC registers and timers of the
                        KA655 as a context (SSC_CTX), one per SSC, so the
                        VAX 6000's KA62A CPUs (one SSC each) and the
                        MicroVAX 3900 share them.  The code is the KA655's
                        (history in vax_sysdev.c: 10-Mar-05 timer schedule
                        fix, 07-Jun-03 calibrated timers), with the global
                        variables replaced by the context's fields and
                        SET_INT/CLR_INT(TMRn) by the context's tmr_int.

   See vax_ssc.h for what the SSC model holds and what stays with the
   system.
*/

#include "vax_defs.h"
#include "vax_ssc.h"

BITFIELD ssc_cnf_bits[] = {
    BITF(ADS1,3),                       /* addr strb-1 NI */
    BITNC,                              /* unused */
    BITF(ADS2,3),                       /* addr strb-2 NI */
    BITNC,                              /* unused */
    BITF(BAUD1,3),                      /* baud rate-1 NI */
    BITNC,                              /* unused */
    BITF(BAUD2,3),                      /* baud rate-2 NI */
    BIT(CTLP),                          /* ctrl P enb */
    BITF(ROM,8),                        /* ROM param NI */
    BITF(IPL,2),                        /* int IPL NI */
    BITNC,                              /* unused */
    BIT(IVD),                           /* int dsbl NI */
    BITNCF(3),                          /* unused */
    BIT(BLO),                           /* batt low W1C */
    ENDBITS
};

BITFIELD tmr_csr_bits[] = {
    BIT(RUN),                           /* run */
    BITNC,                              /* unused */
    BIT(STP),                           /* stop */
    BITNC,                              /* unused */
    BIT(XFR),                           /* xfer */
    BIT(SGL),                           /* Single */
    BIT(IE),                            /* Interrupt Enable */
    BIT(DON),                           /* done (was commented "Xmit Ready") */
    BITNCF(23),                         /* unused */
    BIT(ERR),                           /* error (was commented "Xmit Ready") */
    ENDBITS
};

static int32 ssc_tmr_tir_rd (SSC_CTX *ssc, int32 tmr);
static int32 ssc_tmr_csr_rd (SSC_CTX *ssc, int32 tmr);
static void ssc_tmr_csr_wr (SSC_CTX *ssc, int32 tmr, int32 val);
static void ssc_tmr_incr (SSC_CTX *ssc, int32 tmr, uint32 inc);
static void ssc_tmr_sched (SSC_CTX *ssc, int32 tmr);

/* Is the CPU running ROM code?  Only the KA655 runs ROM code (its
   self-test); a system without a ROM gives no in_rom routine. */

static t_bool ssc_in_rom (SSC_CTX *ssc)
{
return (ssc->in_rom != NULL) && ssc->in_rom ();
}

/* Set up one SSC: called once by the system before the first reset.
   tmr_unit points to SSC_NUM_TMR units of dev whose service routine is
   ssc_tmr_svc; each unit's up7 is pointed back at its SSC. */

void ssc_ctx_init (SSC_CTX *ssc, DEVICE *dev, UNIT *tmr_unit, int32 reset_base,
    void (*tmr_int)(SSC_CTX *ssc, int32 tmr, t_bool set),
    int32 (*ipr_rd)(SSC_CTX *ssc, int32 rg),
    void (*ipr_wr)(SSC_CTX *ssc, int32 rg, int32 val),
    t_bool (*in_rom)(void))
{
int32 i;

ssc->dev = dev;
ssc->tmr_unit = tmr_unit;
ssc->reset_base = reset_base;
ssc->tmr_int = tmr_int;
ssc->ipr_rd = ipr_rd;
ssc->ipr_wr = ipr_wr;
ssc->in_rom = in_rom;
for (i = 0; i < SSC_NUM_TMR; i++)
    tmr_unit[i].up7 = (void *) ssc;
}

/* SSC registers - rg is (pa - SSC base) >> 2 */

int32 ssc_reg_rd (SSC_CTX *ssc, int32 rg)
{
switch (rg) {

    case 0x00:                                          /* base reg */
        return ssc->base;

    case 0x04:                                          /* conf reg */
        sim_debug (SSC_DBG_CNF, ssc->dev, "ssc_rd() = 0x%X", ssc->cnf);
        sim_debug_bits_hdr (SSC_DBG_CNF, ssc->dev, " ", ssc_cnf_bits, ssc->cnf, ssc->cnf, 1);
        return ssc->cnf;

    case 0x08:                                          /* bus timeout */
        return ssc->bto;

    case 0x0C:                                          /* output port */
        return ssc->otp & SSCOTP_MASK;

    case 0x40:                                          /* T0CSR */
        return ssc_tmr_csr_rd (ssc, 0);

    case 0x41:                                          /* T0INT */
        return ssc_tmr_tir_rd (ssc, 0);

    case 0x42:                                          /* T0NI */
        sim_debug (SSC_DBG_REGR, ssc->dev, "tmr_tnir_rd(tmr=%d) - 0x%X\n", 0, ssc->tmr_tnir[0]);
        return ssc->tmr_tnir[0];

    case 0x43:                                          /* T0VEC */
        sim_debug (SSC_DBG_REGR, ssc->dev, "tmr_tivr_rd(tmr=%d) - 0x%X\n", 0, ssc->tmr_tivr[0]);
        return ssc->tmr_tivr[0];

    case 0x44:                                          /* T1CSR */
        return ssc_tmr_csr_rd (ssc, 1);

    case 0x45:                                          /* T1INT */
        return ssc_tmr_tir_rd (ssc, 1);

    case 0x46:                                          /* T1NI */
        sim_debug (SSC_DBG_REGR, ssc->dev, "tmr_tnir_rd(tmr=%d) - 0x%X\n", 1, ssc->tmr_tnir[1]);
        return ssc->tmr_tnir[1];

    case 0x47:                                          /* T1VEC */
        sim_debug (SSC_DBG_REGR, ssc->dev, "tmr_tivr_rd(tmr=%d) - 0x%X\n", 1, ssc->tmr_tivr[1]);
        return ssc->tmr_tivr[1];

    case 0x4C:                                          /* ADS0M */
        return ssc->adsm[0];

    case 0x4D:                                          /* ADS0K */
        return ssc->adsk[0];

    case 0x50:                                          /* ADS1M */
        return ssc->adsm[1];

    case 0x51:                                          /* ADS1K */
        return ssc->adsk[1];

    default:                                            /* console IPR mirrors? */
        if ((rg >= SSC_RG_IPR_LO) && (rg <= SSC_RG_IPR_HI) &&
            (ssc->ipr_rd != NULL))
            return ssc->ipr_rd (ssc, rg);
        break;
        }

return 0;
}

/* Byte and word writes are merged with the register's current value
   (pa gives the byte position) */

void ssc_reg_wr (SSC_CTX *ssc, int32 rg, int32 val, int32 lnt, int32 pa)
{
if (lnt < L_LONG) {                                     /* byte or word? */
    int32 sc = (pa & 3) << 3;                           /* merge */
    int32 mask = (lnt == L_WORD)? 0xFFFF: 0xFF;
    int32 t = ssc_reg_rd (ssc, rg);
    val = ((val & mask) << sc) | (t & ~(mask << sc));
    }

switch (rg) {

    case 0x00:                                          /* base reg */
        ssc->base = (val & SSCBASE_RW) | SSCBASE_MBO;
        break;

    case 0x04:                                          /* conf reg */
        sim_debug (SSC_DBG_CNF, ssc->dev, "ssc_wr() = 0x%X", ssc->cnf);
        sim_debug_bits_hdr (SSC_DBG_CNF, ssc->dev, " ", ssc_cnf_bits, ssc->cnf, ssc->cnf, 1);
        ssc->cnf = ssc->cnf & ~(val & SSCCNF_W1C);
        ssc->cnf = (ssc->cnf & ~SSCCNF_RW) | (val & SSCCNF_RW);
        break;

    case 0x08:                                          /* bus timeout */
        ssc->bto = ssc->bto & ~(val & SSCBTO_W1C);
        ssc->bto = (ssc->bto & ~SSCBTO_RW) | (val & SSCBTO_RW);
        break;

    case 0x0C:                                          /* output port */
        ssc->otp = val & SSCOTP_MASK;
        break;

    case 0x40:                                          /* T0CSR */
        ssc_tmr_csr_wr (ssc, 0, val);
        break;

    case 0x42:                                          /* T0NI */
        ssc->tmr_tnir[0] = val;
        sim_debug (SSC_DBG_REGW, ssc->dev, "tmr_tnir_wr(tmr=%d) - 0x%X\n", 0, ssc->tmr_tnir[0]);
        break;

    case 0x43:                                          /* T0VEC */
        ssc->tmr_tivr[0] = val & TMR_VEC_MASK;
        sim_debug (SSC_DBG_REGW, ssc->dev, "tmr_tivr_wr(tmr=%d) - 0x%X\n", 0, ssc->tmr_tivr[0]);
        break;

    case 0x44:                                          /* T1CSR */
        ssc_tmr_csr_wr (ssc, 1, val);
        break;

    case 0x46:                                          /* T1NI */
        ssc->tmr_tnir[1] = val;
        sim_debug (SSC_DBG_REGW, ssc->dev, "tmr_tnir_wr(tmr=%d) - 0x%X\n", 1, ssc->tmr_tnir[1]);
        break;

    case 0x47:                                          /* T1VEC */
        ssc->tmr_tivr[1] = val & TMR_VEC_MASK;
        sim_debug (SSC_DBG_REGW, ssc->dev, "tmr_tivr_wr(tmr=%d) - 0x%X\n", 1, ssc->tmr_tivr[1]);
        break;

    case 0x4C:                                          /* ADS0M */
        ssc->adsm[0] = val & SSCADS_MASK;
        break;

    case 0x4D:                                          /* ADS0K */
        ssc->adsk[0] = val & SSCADS_MASK;
        break;

    case 0x50:                                          /* ADS1M */
        ssc->adsm[1] = val & SSCADS_MASK;
        break;

    case 0x51:                                          /* ADS1K */
        ssc->adsk[1] = val & SSCADS_MASK;
        break;

    default:                                            /* console IPR mirrors? */
        if ((rg >= SSC_RG_IPR_LO) && (rg <= SSC_RG_IPR_HI) &&
            (ssc->ipr_wr != NULL))
            ssc->ipr_wr (ssc, rg, val);
        break;
        }
}

/* Programmable timers

   The SSC timers, which increment at 1Mhz, cannot be simulated
   with ticks due to the overhead that would be required for 1M
   clock events per second.

   The powerup TOY Test sometimes failed its tolerance test.  This was
   due to varying system load causing varying calibration values to be
   used at different times while referencing the TIR.  While timing long
   intervals, we now synchronize the stepping (and calibration) of the
   system tick with the opportunity to reference the value.  This gives
   precise tolerance measurement values (when interval timers are used
   to measure the system clock), regardless of other load issues on the
   host system which might cause varying values of the system clock's
   calibration factor.

   Various ROM activities, including testing the Interval Timers, presume
   that ROM based code execute instructions at 1 instruction per usec.
   To accommodate this, we not only throttle memory accesses to ROM space,
   but we also use instruction based delays when the interval timers are
   programmed from the ROM for short duration delays.
*/

/* SSC_MAX_IPUS (defined by a model): a TIR read while the timer runs reports
   at least (instructions since the timer was scheduled) / SSC_MAX_IPUS
   microseconds.  VMS V5.5 on the VAX 6000 calibrates its delay loops
   (EXE$GL_UBDELAY, EXE$GL_TENUSEC, per CPU) with SSC timer 0 and multiplies
   them with a spinlock's wait time (up to 30 seconds) into a 32-bit loop
   count; a host that runs more than about 30 instructions per microsecond
   overflows it, and the first wait for a busy spinlock ends in a CPUSPINWAIT
   bug check.  The interrupt time is not changed (only the value read). */

static int32 ssc_tmr_tir_rd (SSC_CTX *ssc, int32 tmr)
{
if (ssc->tmr_csr[tmr] & TMR_CSR_RUN) {                  /* running? then interpolate */
    uint32 usecs_remaining, cur_tir;
    const char *tmr_units = NULL;

    if (ssc_in_rom (ssc) &&                             /* running from ROM and */
        (ssc->tmr_inst[tmr])) {                         /* waiting instructions? */
        usecs_remaining = sim_activate_time (&ssc->tmr_unit[tmr]) - 1;
        tmr_units = "Instructions";
        }
    else {
        usecs_remaining = (uint32)(0xFFFFFFFFLL & (t_uint64)sim_activate_time_usecs (&ssc->tmr_unit[tmr]));
        tmr_units = "Microseconds";
        }
    cur_tir = ~usecs_remaining + 1;
#if defined (SSC_MAX_IPUS)                              /* the model's CPU is not */
    if (!ssc->tmr_inst[tmr]) {                          /* faster than SSC_MAX_IPUS */
        double min_usecs = (sim_gtime () - ssc->tmr_gstart[tmr]) / SSC_MAX_IPUS;
        double room = (double) (uint32) (0xFFFFFFFFu - ssc->tmr_tstart[tmr]);
                                                        /* instructions per usec: at */
        if (min_usecs > room)                           /* least this much time has */
            min_usecs = room;                           /* passed (never past the */
        if ((double) (uint32) (cur_tir - ssc->tmr_tstart[tmr]) < min_usecs)/* overflow) */
            cur_tir = ssc->tmr_tstart[tmr] + (uint32) min_usecs;
        }
#endif
    sim_debug (SSC_DBG_REGR, ssc->dev, "tmr_tir_rd(tmr=%d) - 0x%X %s - %u usecs, Interpolated while running\n", tmr, cur_tir, tmr_units, usecs_remaining);
    return cur_tir;
    }

sim_debug (SSC_DBG_REGR, ssc->dev, "tmr_tir_rd(tmr=%d) - 0x%X\n", tmr, ssc->tmr_tir[tmr]);

return ssc->tmr_tir[tmr];
}

static int32 ssc_tmr_csr_rd (SSC_CTX *ssc, int32 tmr)
{
sim_debug (SSC_DBG_REGR, ssc->dev, "tmr_csr_rd(tmr=%d) - 0x%X", tmr, ssc->tmr_csr[tmr]);
sim_debug_bits_hdr (SSC_DBG_REGR, ssc->dev, " ", tmr_csr_bits, ssc->tmr_csr[tmr], ssc->tmr_csr[tmr], 1);
return ssc->tmr_csr[tmr];
}

static void ssc_tmr_csr_wr (SSC_CTX *ssc, int32 tmr, int32 val)
{
int32 before_tmr_csr;

if ((tmr < 0) || (tmr >= SSC_NUM_TMR))
    return;

before_tmr_csr = ssc->tmr_csr[tmr];
sim_debug (SSC_DBG_REGW, ssc->dev, "tmr_csr_wr(tmr=%d) - Writing 0x%X", tmr, val);
sim_debug_bits_hdr (SSC_DBG_REGW, ssc->dev, " ", tmr_csr_bits, val, val, 1);

if ((val & TMR_CSR_RUN) == 0) {                         /* clearing run? */
    if (ssc->tmr_csr[tmr] & TMR_CSR_RUN)                /* run 1 -> 0? */
        ssc->tmr_tir[tmr] = ssc_tmr_tir_rd (ssc, tmr);  /* update itr */
    sim_cancel (&ssc->tmr_unit[tmr]);                   /* cancel timer */
    }
ssc->tmr_csr[tmr] = ssc->tmr_csr[tmr] & ~(val & TMR_CSR_W1C); /* W1C csr */
ssc->tmr_csr[tmr] = (ssc->tmr_csr[tmr] & ~TMR_CSR_RW) | /* new r/w */
    (val & TMR_CSR_RW);
sim_debug (SSC_DBG_REGW, ssc->dev, "tmr_csr_wr(tmr=%d) - ", tmr);
sim_debug_bits_hdr (SSC_DBG_REGW, ssc->dev, "Result", tmr_csr_bits, before_tmr_csr, ssc->tmr_csr[tmr], 1);
if (val & TMR_CSR_XFR) {                                /* xfr set? */
    ssc->tmr_tir[tmr] = ssc->tmr_tnir[tmr];
    sim_debug (SSC_DBG_REGW, ssc->dev, "tmr_csr_wr(tmr=%d) - XFR set TIR=0x%X\n", tmr, ssc->tmr_tir[tmr]);
    }
if (val & TMR_CSR_RUN)  {                               /* run? */
    if (val & TMR_CSR_XFR)                              /* new tir? */
        sim_cancel (&ssc->tmr_unit[tmr]);               /* stop prev */
    if (!sim_is_active (&ssc->tmr_unit[tmr]))           /* not running? */
        ssc_tmr_sched (ssc, tmr);                       /* activate */
    }
else
    if (val & TMR_CSR_SGL) {                            /* single step? */
        ssc_tmr_incr (ssc, tmr, 1);                     /* incr tmr */
        if (ssc->tmr_tir[tmr] == 0)                     /* if ovflo, */
            ssc->tmr_tir[tmr] = ssc->tmr_tnir[tmr];     /* reload tir */
        }
if ((before_tmr_csr & (TMR_CSR_DON | TMR_CSR_IE)) &&
    ((ssc->tmr_csr[tmr] & (TMR_CSR_DON | TMR_CSR_IE)) == 0)) {/* update int */
    sim_debug (SSC_DBG_INT, ssc->dev, "tmr_csr_wr(tmr=%d) - CLR_INT\n", tmr);
    ssc->tmr_int (ssc, tmr, FALSE);
    }
}

/* Unit service - the unit's up7 is its SSC, its position in the SSC's
   timer units the timer number */

t_stat ssc_tmr_svc (UNIT *uptr)
{
SSC_CTX *ssc = (SSC_CTX *) uptr->up7;
int32 tmr = (int32) (uptr - ssc->tmr_unit);             /* get timer # */
uint32 delta_usecs = ~ssc->tmr_tir[tmr] + 1;

ssc_tmr_incr (ssc, tmr, delta_usecs);                   /* incr timer */
return SCPE_OK;
}

/* Timer increment */

static void ssc_tmr_incr (SSC_CTX *ssc, int32 tmr, uint32 inc)
{
uint32 new_tir = ssc->tmr_tir[tmr] + inc;               /* add incr */

if (new_tir < ssc->tmr_tir[tmr]) {                      /* ovflo? */
    ssc->tmr_tir[tmr] = 0;                              /* now 0 */
    if (ssc->tmr_csr[tmr] & TMR_CSR_DON)                /* done aready set? */
        ssc->tmr_csr[tmr] = ssc->tmr_csr[tmr] | TMR_CSR_ERR; /*  set err */
    else
        ssc->tmr_csr[tmr] = ssc->tmr_csr[tmr] | TMR_CSR_DON; /*  set done */
    if (ssc->tmr_csr[tmr] & TMR_CSR_STP)                /* stop? */
        ssc->tmr_csr[tmr] = ssc->tmr_csr[tmr] & ~TMR_CSR_RUN; /*  clr run */
    if (ssc->tmr_csr[tmr] & TMR_CSR_RUN) {              /* run? */
        ssc->tmr_tir[tmr] = ssc->tmr_tnir[tmr];         /*  reload */
        ssc_tmr_sched (ssc, tmr);                       /*  reactivate */
        }
    if (ssc->tmr_csr[tmr] & TMR_CSR_IE) {               /* set int req */
        sim_debug (SSC_DBG_INT, ssc->dev, "tmr_incr(tmr=%d) - SET_INT\n", tmr);
        ssc->tmr_int (ssc, tmr, TRUE);
        }
    }
else {
    ssc->tmr_tir[tmr] = new_tir;                        /* no, upd tir */
    if (ssc->tmr_csr[tmr] & TMR_CSR_RUN)                /* still running? */
        ssc_tmr_sched (ssc, tmr);                       /* reactivate */
    }
}

/* Timer scheduling */

static void ssc_tmr_sched (SSC_CTX *ssc, int32 tmr)
{
UNIT *uptr = &ssc->tmr_unit[tmr];
uint32 usecs_sched = ssc->tmr_tir[tmr] ? (~ssc->tmr_tir[tmr] + 1) : 0xFFFFFFFF;
double usecs_sched_d = ssc->tmr_tir[tmr] ? (double)(~ssc->tmr_tir[tmr] + 1) : (1.0 + (double)0xFFFFFFFFu);

sim_cancel (uptr);                                      /* Make sure not active */
ssc->tmr_gstart[tmr] = sim_gtime ();                    /* start of this interval */
ssc->tmr_tstart[tmr] = ssc->tmr_tir[tmr];               /* (SSC_MAX_IPUS) */
if (ssc_in_rom (ssc) &&                                 /* running from ROM and */
    (usecs_sched < TMR_INC)) {                          /* short delay? */
    ssc->tmr_inst[tmr] = TRUE;                          /* wait for instructions */
    sim_activate (uptr, usecs_sched);
    sim_debug (SSC_DBG_SCHD, ssc->dev, "tmr_sched(tmr=%d) - after %u instructions - activate after: %.0f usecs\n", tmr, usecs_sched, sim_activate_time_usecs (uptr));
    }
else {
    ssc->tmr_inst[tmr] = FALSE;
    sim_activate_after_d (uptr, usecs_sched_d);
    sim_debug (SSC_DBG_SCHD, ssc->dev, "tmr_sched(tmr=%d) - after %.0f usecs - activate after: %.0f usecs\n", tmr, usecs_sched_d, sim_activate_time_usecs (uptr));
    }
}

/* Interrupt acknowledge: the timer's vector */

int32 ssc_tmr_inta (SSC_CTX *ssc, int32 tmr)
{
sim_debug (SSC_DBG_INT, ssc->dev, "tmr%d_inta() - Int Ack - Vector=0x%X\n", tmr, ssc->tmr_tivr[tmr]);
return ssc->tmr_tivr[tmr];
}

/* Reset: timers stopped (the KA655's sysd_reset did this for every reset) */

void ssc_ctx_reset (SSC_CTX *ssc)
{
int32 i;

for (i = 0; i < SSC_NUM_TMR; i++) {
    ssc->tmr_csr[i] = ssc->tmr_tnir[i] = ssc->tmr_tir[i] = 0;
    ssc->tmr_inst[i] = FALSE;
    sim_cancel (&ssc->tmr_unit[i]);
    }
}

/* Power-up: registers to their power-up values; the battery-low bit of
   the configuration register keeps its state (it follows the NVR) */

void ssc_ctx_powerup (SSC_CTX *ssc)
{
int32 i;

for (i = 0; i < SSC_NUM_TMR; i++) {
    ssc->tmr_tivr[i] = 0;
    ssc->adsm[i] = ssc->adsk[i] = 0;
    }
ssc->base = ssc->reset_base;
ssc->cnf = ssc->cnf & SSCCNF_BLO;
ssc->bto = 0;
ssc->otp = 0;
}
