/* vax8800_sysdev.c: VAX 8800 family system: CPU registers, NMI, boot

   Copyright (c) 2026, Ulli (open-simh-extended); written by Claude
   This module incorporates code from SimH, Copyright (c) 2004-2008,
   Robert M Supnik, and from the VAX 8200/8600 simulators, Copyright (c)
   2011-2019, Matt Burke (vax820_bi.c, vax860_abus.c)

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
   THE AUTHOR(S) BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
   IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
   CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

   Except as contained in this notice, the name(s) of the author(s) shall not be
   used in advertising or otherwise to promote the sale, use or other dealings
   in this Software without prior written authorization from the author(s).

   nmi          NMI bus (the CPU's view of the system: IPRs, NMI errors)

   24-Dec-2026  Ulli    SAVE/RESTORE: MCSTS, NICTRL, COR and the halt code of
                        every CPU (hidden C_ registers)
   23-Dec-2026  Ulli    MP=PROCESSES (vax_mp.c): INOP requests through
                        inop_rp (shared between the CPU processes); a CPU
                        process routes its console IPRs and the NMI fault
                        registers to the primary and takes no NBI, DWBUA,
                        memory or NMI fault interrupts (only the primary
                        does, NICTRL); MCSTS, NICTRL and COR of a secondary
                        stay with its process; the NMI timeout state goes
                        with a machine check to it
   19-Dec-2026  Ulli    SET CPU PRIMARY: another CPU than CPU 0 (8810-8840)
                        or the right CPU (8800) as the primary; CPU
                        numbers vs simulator contexts (cpu_phys)
   18-Dec-2026  Ulli    Polarstar VAX 8810 (1 CPU); MODEL=8820N/8810N, the
                        later names of the Nautilus 8800/8700
   18-Dec-2026  Ulli    VAX 8820-8840 (phase 8, docs/VAX8840_design.md):
                        MODEL=8820/8830/8840, SID type 17 with the CPU
                        number in <23:22>, up to 4 CPUs (cpu_boot_cpu),
                        the NMI Bus Window registers and the inter-
                        processor interrupt register 3808 0000
   17-Dec-2026  Ulli    First version (docs/VAX8800_plan.md phases 2 and 3)

   The VAX 8800 family's CPUs (KA88) reach memory and the I/O adapters over
   the NMI.  This module supplies what the generic VAX code needs from a
   model:

   - the model-specific IPRs: MCSTS, SID, NICTRL, INOP, NMIFSR, NMISILO,
     NMIEAR, COR, REVR1, REVR2 (Vol. 2 VII-1-12, Vol. 1 I-4-19..22) and
     IPR 88 (clears the NMI fault status; see vax8800_defs.h), the
     console registers and the interval timer (vax8800_stddev.c);
   - interrupt evaluation: NMI fault (IPL 1C), interval timer (16), memory
     (15), console (14);
   - the physical I/O space: the memory controller (vax8800_mem.c) and, from
     phase 4, the NBIs; an address no NMI device answers gives an NMI
     timeout: a read a machine check, a write an NMI fault interrupt;
   - the machine check frame (Vol. 1 I-4-17): byte count 20 (hex), MCSTS,
     micro-PC, VA/VIBA, IBER, CBER, EBER, NMIFSR, NMIEAR, PC, PSL;
   - the BOOT command: R0-R5 as the console's ddBOO.COM sets them, VMB at
     200 (an own VMB.EXE with SET CPU VMB=file, else SIMH's built-in one).
*/

#include "vax_defs.h"
#include "vax_bi.h"

#ifndef BOOT_CODE_FILENAME
#define BOOT_CODE_FILENAME "vmb.exe"
#endif
#include "vax_vmb_exe.h"        /* Defines BOOT_CODE_FILENAME and BOOT_CODE_ARRAY, etc */

/* Machine check codes put into the frame's micro-PC longword: this
   simulator's own values (the KA88 microcode addresses are not
   documented) */

#define MCHK_UPC_NMIRD  0x0100                          /* NMI read timeout */

struct boot_dev {
    const char          *name;
    int32               code;
    int32               unit_add;                       /* added to unit number */
    };

static struct boot_dev boot_tab[] = {
    { "CS", BOOT_CS, 1 },                               /* CSA1-3: unit 1-3 */
    { "KDB", BOOT_BDA, 0 },                             /* KDB50: R1 its node */
    { NULL }
    };

int32 sys_model = MOD_8700;                             /* system model */
int32 sys_pri_sel = 0;                                  /* SET CPU PRIMARY: 0 = the */
                                                        /* model's default primary */
int32 cpu_def_primary (void);                           /* (cpu_primary) */
int32 sys_serial = SID_DEF_SN;                          /* SID<15:0> */
int32 sys_rev = SID_DEF_REV;                            /* SID<22:16> */
int32 cpu_mcsts[KA_NUM] = { 0 };                        /* per CPU: MCSTS */
int32 cpu_nictrl[KA_NUM] = { 0 };                       /* NICTRL */
int32 cpu_cor[KA_NUM] = { 0 };                          /* COR */
int32 inop_req[KA_NUM] = { 0 };                         /* INOP interrupt request */
int32 *inop_rp = inop_req;                              /* (shared by the CPU processes, */
                                                        /* MP=PROCESSES: mp_share) */
int32 cpu_halt_code[KA_NUM] = { 0 };                    /* last halt (secondary) */
#define mcsts           cpu_mcsts[cur_cpu]              /* the running CPU's */
#define nicr_ctl        cpu_nictrl[cur_cpu]
#define cor             cpu_cor[cur_cpu]
int32 nmi_fault_int = 0;                                /* NMI fault request */
uint32 nmifsr = 0;                                      /* NMI fault summary */
uint32 nmiear = 0;                                      /* NMI error address */
int32 revr1 = 0;                                        /* revision registers */
int32 revr2 = 0;
static int32 mchk_upc = 0;                              /* this mchk's code */
char cpu_boot_cmd[CBUFSIZE]  = { 0 };                   /* boot command */
static char vmb_file[CBUFSIZE] = { 0 };                 /* SET CPU VMB= */

#define NMIDEB_ERR      0x01                            /* debug: NMI errors */
#define NMIDEB_IPR      0x02                            /* debug: model IPRs */

DEBTAB nmi_deb[] = {
    { "ERR",   NMIDEB_ERR,  "NMI timeouts (no response) and machine checks" },
    { "IPR",   NMIDEB_IPR,  "accesses to the model-specific IPRs" },
    { NULL, 0 }
    };

extern int32 tmr_int, tti_int, tto_int;                 /* CPU 0's */
extern int32 tmr1_int[KA_NUM];                          /* the secondaries' timers, */
extern int32 *tto1_ip, *tti1_ip;                        /* console interrupts */
extern int32 rxcs1_rd (void);
extern int32 rxdb1_rd (void);
extern void rxcs1_wr (int32 dat);
extern int32 iccs1_rd (void);
extern int32 icr1_rd (void);
extern int32 txcs1_rd (void);
extern void iccs1_wr (int32 dat);
extern void nicr1_wr (int32 dat);
extern void txcs1_wr (int32 dat);
extern void txdb1_wr (int32 dat);
extern t_bool cpu_mp_run[];
extern void cpu_setreg (int32 cpu, int32 rg, int32 val);
extern void cpu_start (int32 cpu, uint32 addr);
extern int32 iccs_rd (void);
extern int32 icr_rd (void);
extern int32 rxcs_rd (void);
extern int32 rxdb_rd (void);
extern int32 txcs_rd (void);
extern void iccs_wr (int32 dat);
extern void nicr_wr (int32 dat);
extern void rxcs_wr (int32 dat);
extern void txcs_wr (int32 dat);
extern void txdb_wr (int32 dat);
extern int32 mctl_int;
extern void uba_eval_int (void);
extern t_stat mctl_reset_csrs (void);

t_stat nmi_reset (DEVICE *dptr);
const char *nmi_description (DEVICE *dptr);
t_stat nmi_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr);
t_stat vax8800_boot (int32 flag, CONST char *ptr);
t_stat vax8800_boot_parse (int32 flag, CONST char *ptr);
t_stat cpu_set_vmb (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
t_stat cpu_show_vmb (FILE *st, UNIT *uptr, int32 val, CONST void *desc);

/* NMI data structures

   nmi_dev      NMI device descriptor
   nmi_unit     NMI unit
   nmi_reg      NMI register list
*/

UNIT nmi_unit = { UDATA (NULL, 0, 0) };

REG nmi_reg[] = {
    { HRDATAD (MCSTS,  cpu_mcsts[0],  3, "machine check status, CPU 0") },
    { HRDATAD (NICTRL, cpu_nictrl[0], 8, "NMI interrupt control, CPU 0") },
    { HRDATAD (MCSTS1,  cpu_mcsts[1], 3, "machine check status, CPU 1") },
    { HRDATAD (NICTRL1, cpu_nictrl[1], 8, "NMI interrupt control, CPU 1") },
    { BRDATAD (INOP, inop_req, 16, 1, KA_NUM, "interrupt from the other CPU, per CPU") },
    { HRDATAD (NMIFSR,     nmifsr, 32, "NMI fault summary") },
    { HRDATAD (NMIEAR,     nmiear, 30, "NMI error address") },
    { FLDATAD (NMIFLT, nmi_fault_int, 0, "NMI fault interrupt request") },
    { FLDATAD (COR,    cpu_cor[0],  0, "cache on, CPU 0 (stored only, no cache model)") },
    { FLDATAD (COR1,   cpu_cor[1],  0, "cache on, CPU 1") },
    { BRDATA (C_MCSTS, cpu_mcsts, 16, 32, KA_NUM), REG_HRO }, /* SAVE/RESTORE: every */
    { BRDATA (C_NICTRL, cpu_nictrl, 16, 32, KA_NUM), REG_HRO }, /* CPU (2026-12-24) */
    { BRDATA (C_COR, cpu_cor, 16, 32, KA_NUM), REG_HRO },
    { BRDATA (C_HALT, cpu_halt_code, 16, 32, KA_NUM), REG_HRO },
    { HRDATAD (REVR1,       revr1, 32, "revision register 1") },
    { HRDATAD (REVR2,       revr2, 32, "revision register 2") },
    { DRDATAD (PRIMARY, sys_pri_sel, 2, "SET CPU PRIMARY, relative to the model's default (Polarstar: the primary's number; 8800: 0 left, 1 right)"), REG_HRO },
    { NULL }
    };

DEVICE nmi_dev = {
    "NMI", &nmi_unit, nmi_reg, NULL,
    1, 16, 30, 1, 16, 8,
    NULL, NULL, &nmi_reset,
    NULL, NULL, NULL,
    NULL, DEV_DEBUG, 0, nmi_deb, NULL, NULL, &nmi_help, NULL, NULL,
    &nmi_description
    };

/* Special boot command, overrides regular boot */

CTAB vax8800_cmd[] = {
    { "BOOT", &vax8800_boot, RU_BOOT,
      "bo{ot} <device>{/R5:flg} boot device\n"
      "                         type HELP CPU to see bootable devices\n", NULL, &run_cmd_message },
    { NULL }
    };

/* The VAX 8800 has these interrupt sources (Vol. 1 table 3-4)

   IPL 1C       NMI fault (SCB 5C), enabled by NICTRL<5>
   IPL 17-14    NBI BR7-BR4 (phase 4)
   IPL 16       interval timer (SCB C0)
   IPL 15       memory (SCB 148), enabled by NICTRL<5>
   IPL 14       console receive/transmit (SCB F8/FC), other processor (80)
*/

int32 eval_int (void)
{
int32 ipl = PSL_GETIPL (PSL);
int32 i, t;
int32 tmrint = cur_cpu ? tmr1_int[cur_cpu]: tmr_int;    /* this CPU's timer, */
int32 conint = cur_cpu ? (tti1_ip[cur_cpu] | tto1_ip[cur_cpu]): (tti_int | tto_int); /* console */

static const int32 sw_int_mask[IPL_SMAX] = {
    0xFFFE, 0xFFFC, 0xFFF8, 0xFFF0,                     /* 0 - 3 */
    0xFFE0, 0xFFC0, 0xFF80, 0xFF00,                     /* 4 - 7 */
    0xFE00, 0xFC00, 0xF800, 0xF000,                     /* 8 - B */
    0xE000, 0xC000, 0x8000                              /* C - E */
    };

if (hlt_pin)                                            /* hlt pin int */
    return IPL_HLTPIN;
if (mp_self != 0)                                       /* a CPU process (MP=PROCESSES): */
    t = 0;                                              /* no system interrupts, */
else {                                                  /* only the primary takes */
    if ((ipl < IPL_NMIFLT) && nmi_fault_int && (nicr_ctl & NICTRL_MEM))
        return IPL_NMIFLT;                              /* NMI fault */
    uba_eval_int ();                                    /* DWBUA requests */
    t = nbi_int_levels ();                              /* NBI BR4-BR7 */
    }
if ((ipl < 0x17) && (t & 8))
    return 0x17;
if ((ipl < IPL_CLKINT) && (tmrint || (t & 4)))          /* clock, NBI BR6 */
    return IPL_CLKINT;
if ((ipl < IPL_MCTLINT) && ((mctl_int && (nicr_ctl & NICTRL_MEM) && (mp_self == 0)) || (t & 2)))
    return IPL_MCTLINT;                                 /* memory, NBI BR5 */
if ((ipl < IPL_TTINT) && (conint || inop_rp[cur_cpu] || (t & 1)))
    return IPL_TTINT;                                   /* console, other CPU, */
                                                        /* NBI BR4 */
if (ipl >= IPL_SMAX)                                    /* ipl >= sw max? */
    return 0;
if ((t = SISR & sw_int_mask[ipl]) == 0)
    return 0;                                           /* eligible req */
for (i = IPL_SMAX; i > ipl; i--) {                      /* check swre int */
    if ((t >> i) & 1)                                   /* req != 0? int */
        return i;
    }
return 0;
}

/* Return vector for highest priority hardware interrupt at IPL lvl */

int32 get_vector (int32 lvl)
{
if (lvl == IPL_NMIFLT) {                                /* NMI fault: stays until */
    return SCB_NMIFLT;                                  /* CSR5 is read */
    }
if ((lvl == IPL_CLKINT) && (cur_cpu? tmr1_int[cur_cpu]: tmr_int)) { /* clock? */
    if (cur_cpu)                                        /* clear req */
        tmr1_int[cur_cpu] = 0;
    else tmr_int = 0;
    return SCB_INTTIM;                                  /* return vector */
    }
if ((lvl == IPL_MCTLINT) && mctl_int && (nicr_ctl & NICTRL_MEM))
    return SCB_MCTL;                                    /* memory: until CSR4 read */
if ((lvl >= IPL_HMIN) && (lvl <= IPL_HMAX) &&           /* NBI request? */
    (nbi_int_levels () & (1 << (lvl - IPL_HMIN))) &&
    !((lvl == IPL_TTINT) &&                             /* (console and other */
      (inop_rp[cur_cpu] || (cur_cpu? (tti1_ip[cur_cpu] || tto1_ip[cur_cpu]): (tti_int || tto_int))))) /* CPU first) */
    return nbi_vector (lvl - IPL_HMIN);
if ((lvl == IPL_TTINT) && inop_rp[cur_cpu]) {           /* other CPU? the CPU */
    inop_rp[cur_cpu] = 0;                               /* clears it (CIOP) */
    return SCB_INOP;
    }
if ((lvl == IPL_TTINT) && cur_cpu && tti1_ip[cur_cpu]) { /* a secondary's console */
    tti1_ip[cur_cpu] = 0;
    return SCB_TTI;
    }
if ((lvl == IPL_TTINT) && cur_cpu && tto1_ip[cur_cpu]) {
    tto1_ip[cur_cpu] = 0;
    return SCB_TTO;
    }
if (lvl == IPL_TTINT) {                                 /* console? */
    if (tti_int) {                                      /* input? */
        tti_int = 0;                                    /* clear req */
        return SCB_TTI;                                 /* return vector */
        }
    if (tto_int) {                                      /* output? */
        tto_int = 0;                                    /* clear req */
        return SCB_TTO;                                 /* return vector */
        }
    }
if (lvl > IPL_HMAX)                                     /* error req lvl? */
    ABORT (STOP_UIPL);                                  /* unknown intr */
return 0;
}

/* SID: 8800 family: type 6, left CPU bit, revision, serial number;
   8810-8840: type 17, the CPU's number in <23:22>, revision, serial
   number */

int32 cpu_sid (void)
{
int32 sid;

if (MOD_IS_8840 (sys_model))                            /* the CPU's number */
    return VAX8840_SID | (cpu_phys (cur_cpu) << SID_V_CPUN) |
           ((sys_rev & SID_M_REV8840) << SID_V_REV8840) | (sys_serial & 0xFFFF);
sid = VAX8800_SID | ((sys_rev & SID_M_REV) << SID_V_REV) | (sys_serial & 0xFFFF);
if (cpu_phys (cur_cpu) == 1)                            /* CPU number 1 = SID<23>: */
    sid = sid | SID_LEFT;                               /* the left CPU (the 8700's */
return sid;                                             /* one CPU; 8550/8500: right) */
}

/* CPU numbers of the simulator's CPU contexts (vax8800_defs.h): context 0
   is the primary, with the number cpu_primary (); the others take the
   remaining numbers in increasing order */

int32 cpu_phys (int32 c)
{
int32 pri = cpu_primary ();

if (c == 0)
    return pri;
return (c <= pri)? c - 1: c;
}

int32 cpu_ctx_of (int32 p)
{
int32 pri = cpu_primary ();

if (p == pri)
    return 0;
return (p < pri)? p + 1: p;
}

/* Read 8800-specific IPR's */

/* MP=PROCESSES: the IPRs a CPU process leaves to the primary (the
   secondaries' consoles, the NMI fault registers) */

#define IPR_REMOTE(rg)  (((rg) == MT_RXCS) || ((rg) == MT_RXDB) || ((rg) == MT_TXCS) || \
                         ((rg) == MT_TXDB) || ((rg) == MT_NMIFSR) || ((rg) == MT_NMISILO) || \
                         ((rg) == MT_NMIEAR) || ((rg) == MT_NMICLR))

int32 ReadIPR (int32 rg)
{
int32 val;

if (mp_self && IPR_REMOTE (rg))                         /* a CPU process */
    return mp_io (MP_RIPR, rg, 0, L_LONG);

switch (rg) {

    case MT_ICCS:                                       /* ICCS */
        val = cur_cpu? iccs1_rd (): iccs_rd ();
        break;

    case MT_ICR:                                        /* ICR */
        val = cur_cpu? icr1_rd (): icr_rd ();
        break;

    case MT_RXCS:                                       /* RXCS */
        val = cur_cpu? rxcs1_rd (): rxcs_rd ();
        break;

    case MT_RXDB:                                       /* RXDB */
        val = cur_cpu? rxdb1_rd (): rxdb_rd ();
        break;

    case MT_TXCS:                                       /* TXCS */
        val = cur_cpu? txcs1_rd (): txcs_rd ();
        break;

    case MT_MCSTS:                                      /* MCSTS */
        val = mcsts & MCSTS_RW;
        break;

    case MT_SID:                                        /* SID */
        val = cpu_sid ();
        break;

    case MT_NMIFSR:                                     /* NMIFSR */
        val = (int32) nmifsr;
        break;

    case MT_NMISILO:                                    /* NMISILO: no bus */
        val = 0;                                        /* history kept */
        break;

    case MT_NMIEAR:                                     /* NMIEAR */
        val = (int32) (nmiear & 0x3FFFFFFF);
        break;

    case MT_COR:                                        /* COR */
        val = cor & 1;
        break;

    case MT_REVR1:                                      /* revision registers */
        val = revr1;
        break;

    case MT_REVR2:
        val = revr2;
        break;

    default:                                            /* NICR, TODR, NICTRL, */
        sim_debug (NMIDEB_IPR, &nmi_dev, "MFPR %02X: reserved operand\n", rg);
        RSVD_OPND_FAULT(ReadIPR);                       /* INOP: no read */
        }

sim_debug (NMIDEB_IPR, &nmi_dev, "MFPR %02X -> %08X\n", rg, val);
return val;
}

/* Write 8800-specific IPR's */

void WriteIPR (int32 rg, int32 val)
{
if (mp_self && IPR_REMOTE (rg)) {                       /* a CPU process */
    mp_io (MP_WIPR, rg, val, L_LONG);
    return;
    }
sim_debug (NMIDEB_IPR, &nmi_dev, "MTPR %02X <- %08X\n", rg, val);
switch (rg) {

    case MT_ICCS:                                       /* ICCS */
        if (cur_cpu)
            iccs1_wr (val);
        else iccs_wr (val);
        break;

    case MT_NICR:                                       /* NICR */
        if (cur_cpu)
            nicr1_wr (val);
        else nicr_wr (val);
        break;

    case MT_RXCS:                                       /* RXCS */
        if (cur_cpu)
            rxcs1_wr (val);
        else rxcs_wr (val);
        break;

    case MT_TXCS:                                       /* TXCS */
        if (cur_cpu)
            txcs1_wr (val);
        else txcs_wr (val);
        break;

    case MT_TXDB:                                       /* TXDB */
        if (cur_cpu)
            txdb1_wr (val);
        else txdb_wr (val);
        break;

    case MT_MCSTS:                                      /* MCSTS */
        mcsts = val & MCSTS_RW;
        break;

    case MT_NICTRL:                                     /* NICTRL */
        nicr_ctl = val & NICTRL_WR;
        break;

    case MT_INOP:                                       /* INOP: interrupt the */
        if ((val & 1) && (sys_model == MOD_8800))       /* other CPU (IPL 14, */
            {
            inop_rp[cur_cpu ^ 1] = 1;                   /* SCB 80); the 8820- */
            cpu_mp_ipi (cur_cpu ^ 1);                   /* (delivered at once, */
            }                                           /* known issue 243) */
        break;                                          /* 8840 use the NBW's */
                                                        /* register (nbw_wr) */

    case MT_COR:                                        /* COR */
        cor = val & 1;
        break;

    case MT_NMICLR:                                     /* clear NMI fault status: */
        nmifsr = 0;                                     /* NMIFSR cleared (decided */
        break;                                          /* by Claude, for review) */

    default:
        sim_debug (NMIDEB_IPR, &nmi_dev, "MTPR %02X: reserved operand\n", rg);
        RSVD_OPND_FAULT(WriteIPR);
        }

return;
}

/* NMI timeout: no NMI device answered at pa (Vol. 1 figure 4-10):
   NMIFSR gets the buffer (read/write/I-stream) and the timeout code "no
   access - no response", NMIEAR the address.  A write is posted: the CPU
   learns of it by the NMI fault interrupt (IPL 1C, SCB 5C) */

void nmi_timeout (uint32 pa, int32 buf)
{
nmifsr = (((uint32) buf) << NMIFSR_V_BUF) | (NMIFSR_TMO_NRSP << NMIFSR_V_TMO);
if (buf == NMIFSR_BUF_WR)
    nmifsr = nmifsr | NMIFSR_FAULT;
nmiear = pa & 0x3FFFFFFF;
sim_debug (NMIDEB_ERR, &nmi_dev, "NMI timeout (%s) at %08X, PC %08X\n",
           (buf == NMIFSR_BUF_WR)? "write": ((buf == NMIFSR_BUF_IB)? "I-stream": "read"), pa, fault_PC);
if (buf == NMIFSR_BUF_WR)                               /* write: fault int */
    nmi_fault_int = 1;
else {                                                  /* read: mchk */
    mchk_upc = MCHK_UPC_NMIRD;
    MACH_CHECK (MCHK_NMI_RD);
    }
}

/* VAX 8810-8840: the NMI Bus Windows (NBW 0 at 3800 0000, NBW 1 at
   3A00 0000), as far as VMS V5.5 (SYSLOA8PS) and the console's boot
   command files (HW User's Guide, examples 2-2, 2-4, 2-5) use them:

        +000     FSR     fault status: writing 2000 (hex) clears
                         "interlock busy" (W1C here); VMS tests <15>
        +008     control: VMS sets <10> and clears <8> at start-up
        +800     read by VMS's error logging (kept)
        +808     CLR: reading it clears the NBW's interrupts (reads 0)
   3808 0000     interprocessor interrupt: VMS writes one byte per CPU,
                 <7> of byte n = interrupt CPU n (SYSLOA8PS's routines that
                 replace the 8800's MTPR to INOP); here an INOP request
                 of that CPU (IPL 14, SCB 80: VMS's handler is at SCB 80;
                 decided by Claude, for review)
   3A08 0800     mapped by VMS with the others (use not known): kept

   No register bit layouts are documented in the sources at hand; the
   NBWs' own interrupts and errors are not modelled.  On the 8800 family
   these addresses are not answered (NMI timeout) */

#define NBW_BASE(n)     (0x38000000u + ((uint32) (n) << 25)) /* 3800 0000, 3A00 0000 */
#define NBW_IPI         0x38080000u                     /* interprocessor interrupt */
#define NBW_X3A         0x3A080800u
#define NBW_FSR_ILB     0x00002000                      /* interlock busy (W1C) */

uint32 nbw_fsr[2] = { 0 }, nbw_ctl[2] = { 0 }, nbw_800[2] = { 0 };
uint32 nbw_ipi = 0, nbw_x3a = 0;

t_bool nbw_rd (uint32 pa, int32 *val)
{
int32 n;

if (!MOD_IS_8840 (sys_model))
    return FALSE;
for (n = 0; n < 2; n++) {
    switch (pa - NBW_BASE (n)) {
        case 0x000: *val = (int32) nbw_fsr[n]; break;
        case 0x008: *val = (int32) nbw_ctl[n]; break;
        case 0x800: *val = (int32) nbw_800[n]; break;
        case 0x808: *val = 0; break;                    /* CLR: clears interrupts */
        default: continue;
        }
    sim_debug (NMIDEB_IPR, &nmi_dev, "NBW %d %03X -> %08X\n", n, pa - NBW_BASE (n), *val);
    return TRUE;
    }
if (pa == NBW_IPI) {
    *val = (int32) nbw_ipi;
    return TRUE;
    }
if (pa == NBW_X3A) {
    *val = (int32) nbw_x3a;
    return TRUE;
    }
return FALSE;
}

t_bool nbw_wr (uint32 pa, int32 val, int32 lnt)
{
int32 n;

if (!MOD_IS_8840 (sys_model))
    return FALSE;
for (n = 0; n < 2; n++) {
    switch (pa - NBW_BASE (n)) {
        case 0x000: nbw_fsr[n] = nbw_fsr[n] & ~((uint32) val & NBW_FSR_ILB); break;
        case 0x008: nbw_ctl[n] = (uint32) val; break;
        case 0x800: nbw_800[n] = (uint32) val; break;
        case 0x808: break;
        default: continue;
        }
    sim_debug (NMIDEB_IPR, &nmi_dev, "NBW %d %03X <- %08X\n", n, pa - NBW_BASE (n), val);
    return TRUE;
    }
if (pa == NBW_IPI) {                                    /* interrupt CPUs */
    nbw_ipi = (uint32) val;
    for (n = 0; n < cpu_count (); n++) {                /* byte n: CPU number n */
        if ((val >> (8 * n + 7)) & 1)
            {
            inop_rp[cpu_ctx_of (n)] = 1;
            cpu_mp_ipi (cpu_ctx_of (n));                /* delivered at once */
            }                                           /* (known issue 243) */
        }
    sim_debug (NMIDEB_IPR, &nmi_dev, "CPU %d: interprocessor interrupt %08X\n", cpu_phys (cur_cpu), val);
    return TRUE;
    }
if (pa == NBW_X3A) {
    nbw_x3a = (uint32) val;
    return TRUE;
    }
return FALSE;
}

/* ReadReg - read register space (the NMI I/O space, 2000 0000 and up)

   Inputs:
        pa      =       physical address
        lnt     =       length (BWLQ)
   Output:
        longword of data
*/

int32 ReadReg (uint32 pa, int32 lnt)
{
int32 val;

if (ADDR_IS_MCTL (pa))                                  /* memory controller? */
    return mctl_rd (pa);
if (nbw_rd (pa, &val))                                  /* 8810-8840 NBW? */
    return val;
if (nbi_is_nbia (pa))                                   /* NBIA registers? */
    return nbia_rd (pa);
if (ADDR_IS_BINODE (pa) && nbi_bi_there (pa)) {        /* a VAXBI's node space: */
    if (bi_nexus_rd (NEXUS_GETNEX (pa), &val, (int32) pa, lnt) == SCPE_OK) {
        SET_IRQL;                                       /* a node answered */
        return val;
        }
    nbi_bi_noack (pa, FALSE);                           /* no acknowledge */
    return 0;
    }
nmi_timeout (pa, NMIFSR_BUF_RD);                        /* no response */
return 0;
}

/* WriteReg - write register space

   Inputs:
        pa      =       physical address
        val     =       data to write, right justified in 32b longword
        lnt     =       length (BWLQ)
   Outputs:
        none
*/

void WriteReg (uint32 pa, int32 val, int32 lnt)
{
if (ADDR_IS_MCTL (pa)) {                                /* memory controller? */
    mctl_wr (pa, val, lnt);
    return;
    }
if (nbw_wr (pa, val, lnt))                              /* 8810-8840 NBW? */
    return;
if (nbi_is_nbia (pa)) {                                 /* NBIA registers? */
    nbia_wr (pa, val, lnt);
    SET_IRQL;
    return;
    }
if (ADDR_IS_BINODE (pa) && nbi_bi_there (pa)) {        /* a VAXBI's node space: */
    if (bi_nexus_wr (NEXUS_GETNEX (pa), val, (int32) pa, lnt) == SCPE_OK)
        SET_IRQL;                                       /* a node answered */
    else nbi_bi_noack (pa, TRUE);                       /* no acknowledge */
    return;
    }
nmi_timeout (pa, NMIFSR_BUF_WR);                        /* no response */
}

/* ReadIO/WriteIO: the Unibus windows of the DWBUA and the KLESI-B
   (vax820_uba.c) */

/* Machine check (Vol. 1 I-4-17)

   The frame: byte count 20 (hex), MCSTS, micro-PC (here this
   simulator's code), VA/VIBA, IBER, CBER, EBER, NMIFSR, NMIEAR; the
   exception adds PC and PSL.  MCSTS gets "instruction aborted",
   "machine check microcode entered" and "VMS entered" (Vol. 2 table 1-3);
   a machine check while the last one's microcode bit is still set and
   VMS has not entered its handler is a double error: the CPU halts. */

int32 machine_check (int32 p1, int32 opc, int32 cc, int32 delta)
{
int32 upc = mchk_upc? mchk_upc: p1;
int32 acc = ACC_MASK (KERN);                            /* in kernel mode */
int32 va = mchk_va;                                     /* failing reference (the */
                                                        /* stack writes change it) */

mchk_upc = 0;
if (in_ie)                                              /* in exc? panic */
    ABORT (STOP_INIE);
sim_debug (NMIDEB_ERR, &nmi_dev, "machine check %02X at PC %08X, VA %08X\n", p1, fault_PC, va);
mcsts = MCSTS_ABT | MCSTS_EMC;                          /* aborted, mchk entered */
cc = intexc (SCB_MCHK, cc, 0, IE_SVE);                  /* take exception */
in_ie = 1;
SP = SP - 36;                                           /* push 9 words */
Write (SP, 0x20, L_LONG, WA);                           /* # bytes */
Write (SP + 4, mcsts, L_LONG, WA);                      /* MCSTS */
Write (SP + 8, upc, L_LONG, WA);                        /* micro-PC */
Write (SP + 12, va, L_LONG, WA);                        /* VA/VIBA */
Write (SP + 16, 0, L_LONG, WA);                         /* IBER */
Write (SP + 20, 0, L_LONG, WA);                         /* CBER */
Write (SP + 24, 0, L_LONG, WA);                         /* EBER */
Write (SP + 28, nmifsr, L_LONG, WA);                    /* NMIFSR */
Write (SP + 32, nmiear, L_LONG, WA);                    /* NMIEAR */
in_ie = 0;
mcsts = mcsts | MCSTS_EVMS;                             /* VMS entered */
return cc;
}

/* Console entry - only reached if CONHALT is set: the console runs the
   last boot command again (VMS asks for it with F02 before it halts;
   an operator halt reboots too, as on the VAX 8200) */

extern int32 con_reboot;

int32 con_halt (int32 code, int32 cc)
{
con_reboot = 0;
if ((cpu_boot_cmd[0] == 0) ||                           /* saved boot cmd? */
    (vax8800_boot_parse (0, cpu_boot_cmd) != SCPE_OK) || /* reparse the boot cmd */
    (reset_all (0) != SCPE_OK) ||                       /* reset the world */
    (cpu_boot (0, NULL) != SCPE_OK))                    /* set up boot code */
    ABORT (STOP_BOOT);                                  /* any error? */
sim_printf ("Rebooting...\n");
return cc;
}

/* Special boot command - linked into SCP by initial reset

   Syntax: BOOT <device>{/R5:val}

   Sets up R0-R5, calls SCP boot processor with effective BOOT CPU
*/

t_stat vax8800_boot (int32 flag, CONST char *ptr)
{
t_stat r;

r = vax8800_boot_parse (flag, ptr);                     /* parse the boot cmd */
if (r != SCPE_OK) {                                     /* error? */
    if (r >= SCPE_BASE) {                               /* message available? */
        sim_printf ("%s\n", sim_error_text (r));
        r |= SCPE_NOMESSAGE;
        }
    return r;
    }
strncpy (cpu_boot_cmd, ptr, CBUFSIZE-1);                /* save for reboot */
return run_cmd (flag, "CPU");
}

/* R0-R5 as the console's ddBOO.COM sets them (docs/VAX8800_plan.md 3.7):
   R0 device type, R1 <3:0> BI node <5:4> BI number, R2 the HSC's CI
   port(s), R3 unit, R4 0, R5 boot flags */

t_stat vax8800_boot_parse (int32 flag, CONST char *ptr)
{
char gbuf[CBUFSIZE];
char *slptr;
const char *regptr;
int32 i, r5v, unitno;
DEVICE *dptr;
UNIT *uptr;
t_stat r;

if (!ptr || !*ptr)
    return SCPE_2FARG;
if ((ptr = get_sim_sw (ptr)) == NULL)                   /* get switches */
    return SCPE_INVSW;
regptr = get_glyph (ptr, gbuf, 0);                      /* get glyph */
if ((slptr = strchr (gbuf, '/'))) {                     /* found slash? */
    regptr = strchr (ptr, '/');                         /* locate orig */
    *slptr = 0;                                         /* zero in string */
    }
dptr = find_unit (gbuf, &uptr);                         /* find device */
if ((dptr == NULL) || (uptr == NULL))
    return SCPE_ARG;
unitno = (int32) (uptr - dptr->units);
r5v = 0;
/* coverity[NULL_RETURNS] */
if ((strncmp (regptr, "/R5:", 4) == 0) ||
    (strncmp (regptr, "/R5=", 4) == 0) ||
    (strncmp (regptr, "/r5:", 4) == 0) ||
    (strncmp (regptr, "/r5=", 4) == 0)) {
    r5v = (int32) get_uint (regptr + 4, 16, LMASK, &r);
    if (r != SCPE_OK)
        return r;
    }
else if (*regptr != 0)
    return SCPE_ARG;
for (i = 0; boot_tab[i].name != NULL; i++) {
    if (strcmp (dptr->name, boot_tab[i].name) == 0) {
        DIB *dibp = (DIB *) dptr->ctxt;

        R[0] = boot_tab[i].code;
        R[1] = 0;
        if ((boot_tab[i].code == BOOT_BDA) && (dibp != NULL))
            R[1] = (int32) (dibp->ba & BI_NEXUS_MASK);  /* <5:4> BI, <3:0> node */
        R[2] = 0;
        R[3] = unitno + boot_tab[i].unit_add;
        R[4] = 0;
        R[5] = r5v;
        return SCPE_OK;
        }
    }
return SCPE_NOFNC;
}

/* Bootstrap - finish up bootstrap process: as the console's command
   files do it, clear the memory controller's error state, then VMB at
   200 (64 KB of good memory start at 0), SP = PC = 200 */

t_stat cpu_boot (int32 unitno, DEVICE *dptr)
{
t_stat r;

mctl_reset_csrs ();                                     /* CSR0/2/4/5 cleanup */
nmi_fault_int = 0;
if (vmb_file[0])                                        /* SET CPU VMB=file */
    r = cpu_load_bootcode (vmb_file, NULL, 0, FALSE, 0x200);
else
    r = cpu_load_bootcode (BOOT_CODE_FILENAME, BOOT_CODE_ARRAY, BOOT_CODE_SIZE, FALSE, 0x200);
if (r != SCPE_OK)
    return r;
SP = PC = 512;
return SCPE_OK;
}

/* SET CPU VMB=file / VMB=BUILTIN */

t_stat cpu_set_vmb (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
if ((cptr == NULL) || (*cptr == 0))
    return SCPE_ARG;
if (strcasecmp (cptr, "BUILTIN") == 0)
    vmb_file[0] = 0;
else {
    FILE *f = sim_fopen (cptr, "rb");

    if (f == NULL)
        return sim_messagef (SCPE_OPENERR, "VMB file %s not found\n", cptr);
    fclose (f);
    strlcpy (vmb_file, cptr, sizeof (vmb_file));
    }
return SCPE_OK;
}

t_stat cpu_show_vmb (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "VMB=%s", vmb_file[0]? vmb_file: "built-in");
return SCPE_OK;
}

/* NMI reset */

t_stat nmi_reset (DEVICE *dptr)
{
int32 i;

for (i = 0; i < KA_NUM; i++) {
    cpu_mcsts[i] = cpu_nictrl[i] = cpu_cor[i] = 0;
    inop_rp[i] = 0;
    cpu_halt_code[i] = 0;
    }
nmi_fault_int = 0;
mchk_upc = 0;
sim_vm_cmd = vax8800_cmd;
mp_model_ok = 1;                                        /* MP=PROCESSES: ready */
mp_cpu_num = &cpu_phys;                                 /* CPU numbers as the guest's */
mp_cpu_count = &cpu_count;                              /* the model's CPUs */
mp_share ((void **) &inop_rp, inop_req, sizeof (inop_req));
mp_register_state (cpu_mcsts, sizeof (cpu_mcsts[0]));
mp_register_state (cpu_nictrl, sizeof (cpu_nictrl[0]));
mp_register_state (cpu_cor, sizeof (cpu_cor[0]));
mp_register_abort_state (&mchk_upc, sizeof (mchk_upc));
mp_register_abort_state (&nmifsr, sizeof (nmifsr));
mp_register_abort_state (&nmiear, sizeof (nmiear));
return SCPE_OK;
}

const char *nmi_description (DEVICE *dptr)
{
return "NMI bus (model-specific registers)";
}

t_stat nmi_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "NMI bus (NMI)\n\n");
fprintf (st, "The NMI device holds the model-specific processor registers of the VAX\n");
fprintf (st, "8800 family (MCSTS, NICTRL, NMIFSR, NMIEAR, COR, REVR1, REVR2) and models\n");
fprintf (st, "the NMI's error reporting: an access to an address of the I/O space that\n");
fprintf (st, "no NMI device answers is an NMI timeout.  A read ends in a machine check,\n");
fprintf (st, "a write in an NMI fault interrupt (IPL 1C, SCB vector 5C, enabled by\n");
fprintf (st, "NICTRL<5>); both load NMIFSR and NMIEAR.  Reading the memory controller's\n");
fprintf (st, "CSR5 clears the NMI fault.  Writing IPR 88 (hex) clears NMIFSR (the\n");
fprintf (st, "console's VMB and NetBSD do it after an NMI error).\n\n");
fprintf (st, "SET NMI DEBUG=ERR traces NMI timeouts and machine checks, DEBUG=IPR the\n");
fprintf (st, "accesses to the model-specific IPRs.\n\n");
fprint_reg_help (st, dptr);
return SCPE_OK;
}

/* The node that takes the VAXBI interrupts (the DMB32 checks its IDEST
   against it): on the VAX 8800 family the NBIB, node 0 */

int32 ka_node (int32 cpu)
{
return 0;
}

/* Build dib_tab from device list: the VAXBI nodes (DEV_NEXUS devices,
   the NBIB included) and the DWBUA's Unibus devices */

t_stat build_dib_tab (void)
{
uint32 i;
DEVICE *dptr;
DIB *dibp;
t_stat r;

init_nexus_tab ();
init_ubus_tab ();
for (i = 0; (dptr = sim_devices[i]) != NULL; i++) {     /* loop thru dev */
    dibp = (DIB *) dptr->ctxt;                          /* get DIB */
    if (dibp && !(dptr->flags & DEV_DIS)) {             /* defined, enabled? */
        if (dptr->flags & DEV_NEXUS)                    /* VAXBI node */
            r = build_nexus_tab (dptr, dibp);
        else r = build_ubus_tab (dptr, dibp);           /* Unibus device */
        if (r != SCPE_OK)
            return r;
        }
    }
if ((r = nbi_build_tab ()) != SCPE_OK)                  /* NBIBs of VAXBI 1-3 */
    return r;
return bi_count_rules ("");
}

/* CPU model, serial number */

t_stat cpu_set_model (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
if (cptr == NULL)
    return SCPE_ARG;
if ((strcmp (cptr, "8800") == 0) || (strcmp (cptr, "8820N") == 0))
    sys_model = MOD_8800;                               /* 8820N: the 8800's later */
else if (strcmp (cptr, "8810") == 0)                    /* name */
    sys_model = MOD_8810;
else if (strcmp (cptr, "8820") == 0)
    sys_model = MOD_8820;
else if (strcmp (cptr, "8830") == 0)
    sys_model = MOD_8830;
else if (strcmp (cptr, "8840") == 0)
    sys_model = MOD_8840;
else if ((strcmp (cptr, "8700") == 0) || (strcmp (cptr, "8810N") == 0))
    sys_model = MOD_8700;                               /* 8810N: the 8700's later */
                                                        /* name */
else if (strcmp (cptr, "8550") == 0)
    sys_model = MOD_8550;
else if (strcmp (cptr, "8500") == 0)
    sys_model = MOD_8500;
else
    return SCPE_ARG;
sys_pri_sel = 0;                                        /* the model's default */
return SCPE_OK;                                         /* primary (HELP CPU) */
}

/* The primary CPU.  The default: Polarstar CPU 0; Nautilus the left CPU
   (SID<23> = 1: the 8800's primary as the console's configuration word
   C7 gives it, and the 8700's one CPU), the right CPU of an 8550/8500.
   SET CPU PRIMARY=n (8820-8840: 0 to the number of CPUs - 1) or
   PRIMARY=LEFT|RIGHT (8800) makes another CPU the primary: the console
   then names it in the configuration word, BOOT starts VMB on it, and
   VMS's START/CPU starts the others (decided by Claude, for review: how
   the real consoles chose the primary - the 8800 console's "toggle next
   primary", the Polarstar console's setting - is not modelled as a
   console command).  Only while no secondary runs: the SID of a running
   CPU must not change.  SET CPU MODEL sets the model's default again.

   The setting is kept as the register PRIMARY (NMI device) relative to
   the model's default - Polarstar: the primary's number; 8800: 0 left, 1
   right; one CPU: 0 - so that SAVE/RESTORE keeps it (the model itself is
   the CPU register MODEL) and a save file without the register gives the
   model's default */

int32 cpu_primary (void)                                /* the primary's number */
{
if (MOD_IS_8840 (sys_model))
    return (sys_pri_sel < cpu_count ())? sys_pri_sel: 0;
if (sys_model == MOD_8800)
    return (sys_pri_sel & 1) ^ 1;                       /* 0: left (1), 1: right (0) */
return cpu_def_primary ();
}

int32 cpu_def_primary (void)
{
if (MOD_IS_8840 (sys_model) || (sys_model == MOD_8550) || (sys_model == MOD_8500))
    return 0;
return 1;
}

t_stat cpu_set_primary (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
t_stat r;
int32 n, p;

if ((cptr == NULL) || (*cptr == 0))
    return SCPE_ARG;
for (n = 1; n < KA_NUM; n++) {
    if (cpu_mp_run[n])
        return sim_messagef (SCPE_ARG, "The primary cannot change while CPU %d runs\n", cpu_phys (n));
    }
if (MOD_IS_8840 (sys_model)) {
    p = (int32) get_uint (cptr, 10, cpu_count () - 1, &r);
    if ((r != SCPE_OK) && (cpu_count () == 1))
        return sim_messagef (SCPE_ARG, "The VAX 8810 has one CPU, CPU 0\n");
    if (r != SCPE_OK)
        return sim_messagef (SCPE_ARG, "The VAX %s has CPUs 0-%d\n",
                             (sys_model == MOD_8820)? "8820": (sys_model == MOD_8830)? "8830": "8840",
                             cpu_count () - 1);
    }
else if (sys_model == MOD_8800) {
    if (MATCH_CMD (cptr, "LEFT") == 0)
        p = 1;
    else if (MATCH_CMD (cptr, "RIGHT") == 0)
        p = 0;
    else return sim_messagef (SCPE_ARG, "The VAX 8800's primary is LEFT or RIGHT\n");
    }
else {                                                  /* one Nautilus CPU */
    if (MATCH_CMD (cptr, (cpu_def_primary () == 1)? "LEFT": "RIGHT") != 0)
        return sim_messagef (SCPE_ARG, "This model has one CPU, the %s CPU\n",
                             (cpu_def_primary () == 1)? "left": "right");
    p = cpu_def_primary ();
    }
sys_pri_sel = MOD_IS_8840 (sys_model)? p:              /* relative to the default */
              (sys_model == MOD_8800)? (p ^ 1): 0;
return SCPE_OK;
}

t_stat cpu_show_primary (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
if (MOD_IS_8840 (sys_model))
    fprintf (st, "primary=CPU %d", cpu_primary ());
else fprintf (st, "primary=%s", (cpu_primary () == 1)? "LEFT": "RIGHT");
return SCPE_OK;
}

t_stat cpu_print_model (FILE *st)
{
static const char *names[] = { "8800", "8700", "8550", "8500", "8820", "8830", "8840", "8810" };

fprintf (st, "VAX %s", names[sys_model]);
return SCPE_OK;
}

t_stat cpu_set_serial (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
t_stat r;
int32 sn;

if ((cptr == NULL) || (*cptr == 0))
    return SCPE_ARG;
sn = (int32) get_uint (cptr, 10, 0xFFFF, &r);
if (r != SCPE_OK)
    return r;
sys_serial = sn;
return SCPE_OK;
}

t_stat cpu_show_serial (FILE *st, UNIT *uptr, int32 val, CONST void *desc)
{
fprintf (st, "serial=%d", sys_serial);
return SCPE_OK;
}

/* The console's configuration word (answer to F0D, docs/VAX8800_
   console_design.md section 7): CPU availability mask (bit n = the CPU
   with SID<23> = n), secondary enabled, single CPU, left CPU primary (the
   8800 with SET CPU PRIMARY=RIGHT: clear), bit
   7.  The values follow what VMS V5.5 does with them (tested, F$GETSYI
   ("HW_NAME") and SHOW CPU):
   - VMS starts a secondary only if bit 7 is set (its start-up gives the
     secondary XSID type 0, N8800, only then; else %SMP-F-CPUTYP);
   - single CPU: bit 7 set, bit 0 clear: "VAX 8700"; bit 7 clear, bit 0
     set: "VAX 8550"; bits 7 and 0 set: "VAX 8530" (also the name VMS
     gives any other combination).
   So bit 7 is not "low speed" as NetBSD's ka88.h calls it; no
   combination of these bits gave "VAX 8500", whose word is that of the
   8530 (decided by Claude, for review).  The one CPU of an 8700 is a left
   CPU, that of an 8550/8500 a right CPU. */

int32 cpu_count (void)                                  /* CPUs of the model */
{
switch (sys_model) {
    case MOD_8800: case MOD_8820: return 2;
    case MOD_8830: return 3;
    case MOD_8810: return 1;
    case MOD_8840: return 4;
    default: return 1;
    }
}

int32 con_config_word (void)
{
if (MOD_IS_8840 (sys_model))                            /* 8810-8840: <3:0> CPUs */
    return ((1 << cpu_count ()) - 1) |                  /* there, <7:6> the */
           (cpu_primary () << CONF_V_PRIM8840);         /* primary's number */
switch (sys_model) {

    case MOD_8800:                                      /* C7; right primary 87 */
        return CONF_CPU0 | CONF_CPU1 | CONF_2ND_ENA | CONF_B7 |
               ((cpu_primary () == 1)? CONF_LEFTPRIM: 0);

    case MOD_8700:                                      /* 8A */
        return CONF_SINGLE | CONF_CPU1 | CONF_B7;

    case MOD_8550:                                      /* 09 */
        return CONF_SINGLE | CONF_CPU0;

    default:                                            /* 8500: 89 */
        return CONF_SINGLE | CONF_CPU0 | CONF_B7;
        }
}

/* FIND/RPB as the console does it (VAX SRM): the restart parameter block
   is on a page boundary; its first longword holds its own address, the
   second the restart routine's physical address, the third the sum of the
   restart routine's first 31 longwords.  Returns the RPB's address or -1 */

static int32 cpu_find_rpb (void)
{
uint32 pa, rst, sum;
int32 i;

for (pa = 0; (pa + 0x200) <= (uint32) MEMSIZE; pa = pa + 0x200) {
    if ((uint32) ReadLP (pa) != pa)
        continue;
    rst = (uint32) ReadLP (pa + 4);
    if ((rst + 31 * 4) > (uint32) MEMSIZE)
        continue;
    for (i = 0, sum = 0; i < 31; i++)
        sum = sum + (uint32) ReadLP (rst + 4 * i);
    if (sum == (uint32) ReadLP (pa + 8))
        return (int32) pa;
    }
return -1;
}

/* The console starts the secondary CPU (communication function F05 from
   the primary, as VMS's START/CPU does; the console's SECBOO.COM): only
   an 8800 has one, only a halted one is started: memory management off,
   PSL 041F0000 (kernel, interrupt stack, IPL 31), AP 6 (halt code
   "secondary boot"), SP the RPB's address + 200 (FIND/RPB loads SP so),
   PC the RPB's address + 100: SECBOO.COM's "VMS entry at RPB+100".  There
   VMS keeps the attached processor's code (RPB$L_WAIT), a JMP through the
   longword before it (RPB+FC, the SMP boot page's physical address): seen
   in V4.7 with the multiprocessing key (MP_8NN) and in V5.5.  The RPB's
   restart address (RPB+4) is not the entry: V5.5 survives it, but V4.7's
   restart routine takes AP 6 for a HALT instruction and bugchecks
   ("HALT, Halt instruction restart") */

void cpu_boot_cpu (int32 n)
{
int32 rpb;

if ((n <= 0) || (n >= cpu_count ())) {                  /* (debug messages give */
    sim_debug (NMIDEB_IPR, &nmi_dev, "boot of CPU context %d requested: no such CPU\n", n);
    return;                                             /* CPU numbers, cpu_phys) */
    }
if (cpu_mp_run[n]) {                                    /* already running (in */
    sim_debug (NMIDEB_IPR, &nmi_dev, "boot of CPU %d requested: it runs\n", cpu_phys (n));
    return;                                             /* VMS's wait loop) */
    }
if ((rpb = cpu_find_rpb ()) < 0) {
    sim_debug (NMIDEB_IPR, &nmi_dev, "boot of CPU %d requested: no RPB found\n", cpu_phys (n));
    return;
    }
sim_debug (NMIDEB_IPR, &nmi_dev, "starting CPU %d: RPB at %08X, entry %08X, SMP boot page %08X\n",
           cpu_phys (n), rpb, rpb + 0x100, ReadLP (rpb + 0xFC));
cpu_setreg (n, nAP, 6);                                 /* halt code: secondary boot */
cpu_setreg (n, nSP, rpb + 0x200);                       /* FIND/RPB: SP = RPB + 200 */
cpu_start (n, (uint32) (rpb + 0x100));                  /* mapen 0, PSL 041F0000 */
}

void cpu_boot_other (void)                              /* 8800: F05 from the primary */
{
if (sys_model == MOD_8800)
    cpu_boot_cpu (1);
else sim_debug (NMIDEB_IPR, &nmi_dev, "boot of the other CPU requested: no second CPU\n");
}

/* A secondary halted (vax_cpu.c, cpu_mp_stop): the console notes it; the
   next START/CPU boots it again */

void rxcd_halt (int32 cpu, int32 code, int32 pc)
{
cpu_halt_code[cpu] = code;
sim_debug (NMIDEB_IPR, &nmi_dev, "CPU %d halted, code %X, PC %08X\n", cpu_phys (cpu), code, pc);
}

t_stat cpu_model_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "Initial memory size is 32MB.\n\n");
fprintf (st, "The CPU is one of the VAX 8800 family (KA88), set by SET CPU MODEL=.  Its\n");
fprintf (st, "first generation, \"Nautilus\" (SID type 6, PRO console), and its second,\n");
fprintf (st, "\"Polarstar\" (SID type 17, MicroVAX II console):\n\n");
fprintf (st, "   Nautilus                             Polarstar\n");
fprintf (st, "   8800 or 8820N  2 CPUs                8810   1 CPU\n");
fprintf (st, "   8700 or 8810N  1 CPU (the default)   8820   2 CPUs\n");
fprintf (st, "   8550, 8500     1 CPU                 8830   3 CPUs\n");
fprintf (st, "                                        8840   4 CPUs\n\n");
fprintf (st, "8820N and 8810N are the names the 8800 and the 8700 got when Polarstar\n");
fprintf (st, "came out; they set the same models (SHOW CPU says 8800, 8700).\n\n");
fprintf (st, "The model gives the SID (Nautilus: the left CPU bit <23>; Polarstar:\n");
fprintf (st, "type 17 with the CPU number in <23:22>) and the configuration the console\n");
fprintf (st, "reports to VMS.  The primary is CPU 0 (Polarstar) or the left CPU (8800)\n");
fprintf (st, "unless SET CPU PRIMARY names another; BOOT starts VMS on the primary,\n");
fprintf (st, "the console starts the others when VMS asks for it (START/CPU,\n");
fprintf (st, "multiprocessing); the CPUs take turns of QUANTUM instructions on the\n");
fprintf (st, "host, or run in host processes of their own (SET CPU MP=PROCESSES, see\n");
fprintf (st, "below).  Polarstar needs VMS V5 (VMS V5.5: SYSLOA8PS); its CPUs interrupt\n");
fprintf (st, "each other through the NMI Bus Window (NBW), and it has up to three NBIs\n");
fprintf (st, "with six VAXBIs.  The VAXBI: HELP NBI.\n\n");
fprintf (st, "   sim> SET CPU PRIMARY=n               8810-8840: CPU n (0 to the number\n");
fprintf (st, "                                        of CPUs - 1) is the primary\n");
fprintf (st, "   sim> SET CPU PRIMARY=LEFT|RIGHT      8800: the left (default) or the\n");
fprintf (st, "                                        right CPU is the primary\n");
fprintf (st, "                                        (before BOOT, after SET CPU MODEL,\n");
fprintf (st, "                                        which sets the default again)\n");
fprintf (st, "   sim> SET CPU SERIAL=n                system serial number in the SID\n");
fprintf (st, "                                        (decimal 0-65535)\n");
fprintf (st, "   sim> SET CPU VMB=file                boot with this VMB.EXE (e.g. the\n");
fprintf (st, "                                        console's copy)\n");
fprintf (st, "   sim> SET CPU VMB=BUILTIN             boot with SIMH's built-in VMB\n\n");
fprintf (st, "The simulator supports a BOOT command that sets R0-R5 as the console's\n");
fprintf (st, "boot command files do and starts VMB at address 200:\n\n");
fprintf (st, "   sim> BOOT KDBn{/R5:flags}            boot from disk n of the KDB50\n");
fprintf (st, "   sim> BOOT CSn{/R5:flags}             boot from console disk n (0: CSA1,\n");
fprintf (st, "                                        1: CSA2, 2: CSA3)\n\n");
fprintf (st, "SIMH's built-in VMB, the 8800 console's VMB.EXE and VMS V5.5's VMB.EXE\n");
fprintf (st, "boot VMS on all models.  The KDB50 may be on any VAXBI (R1 = VAXBI * 16 +\n");
fprintf (st, "node).  SHOW NBI NODES lists the VAXBI nodes; HELP NBI lists the\n");
fprintf (st, "VAXBI devices (KDB50, DWBUA with its Unibus devices, DMB32, KLESI-B,\n");
fprintf (st, "DEBNA).\n\n");
return SCPE_OK;
}
