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
int32 sys_serial = SID_DEF_SN;                          /* SID<15:0> */
int32 sys_rev = SID_DEF_REV;                            /* SID<22:16> */
int32 cpu_mcsts[KA_NUM] = { 0 };                        /* per CPU: MCSTS */
int32 cpu_nictrl[KA_NUM] = { 0 };                       /* NICTRL */
int32 cpu_cor[KA_NUM] = { 0 };                          /* COR */
int32 inop_req[KA_NUM] = { 0 };                         /* INOP interrupt request */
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
extern int32 tmr1_int, tto1_int, tti1_int;              /* CPU 1's */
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
    { HRDATAD (REVR1,       revr1, 32, "revision register 1") },
    { HRDATAD (REVR2,       revr2, 32, "revision register 2") },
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
int32 tmrint = cur_cpu ? tmr1_int: tmr_int;             /* this CPU's timer, */
int32 conint = cur_cpu ? (tti1_int | tto1_int): (tti_int | tto_int); /* console */

static const int32 sw_int_mask[IPL_SMAX] = {
    0xFFFE, 0xFFFC, 0xFFF8, 0xFFF0,                     /* 0 - 3 */
    0xFFE0, 0xFFC0, 0xFF80, 0xFF00,                     /* 4 - 7 */
    0xFE00, 0xFC00, 0xF800, 0xF000,                     /* 8 - B */
    0xE000, 0xC000, 0x8000                              /* C - E */
    };

if (hlt_pin)                                            /* hlt pin int */
    return IPL_HLTPIN;
if ((ipl < IPL_NMIFLT) && nmi_fault_int && (nicr_ctl & NICTRL_MEM))
    return IPL_NMIFLT;                                  /* NMI fault */
t = nbi_int_levels ();                                  /* NBI BR4-BR7 */
if ((ipl < 0x17) && (t & 8))
    return 0x17;
if ((ipl < IPL_CLKINT) && (tmrint || (t & 4)))          /* clock, NBI BR6 */
    return IPL_CLKINT;
if ((ipl < IPL_MCTLINT) && ((mctl_int && (nicr_ctl & NICTRL_MEM)) || (t & 2)))
    return IPL_MCTLINT;                                 /* memory, NBI BR5 */
if ((ipl < IPL_TTINT) && (conint || inop_req[cur_cpu] || (t & 1)))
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
if ((lvl == IPL_CLKINT) && (cur_cpu? tmr1_int: tmr_int)) { /* clock? */
    if (cur_cpu)                                        /* clear req */
        tmr1_int = 0;
    else tmr_int = 0;
    return SCB_INTTIM;                                  /* return vector */
    }
if ((lvl == IPL_MCTLINT) && mctl_int && (nicr_ctl & NICTRL_MEM))
    return SCB_MCTL;                                    /* memory: until CSR4 read */
if ((lvl >= IPL_HMIN) && (lvl <= IPL_HMAX) &&           /* NBI request? */
    (nbi_int_levels () & (1 << (lvl - IPL_HMIN))) &&
    !((lvl == IPL_TTINT) &&                             /* (console and other */
      (inop_req[cur_cpu] || (cur_cpu? (tti1_int || tto1_int): (tti_int || tto_int))))) /* CPU first) */
    return nbi_vector (lvl - IPL_HMIN);
if ((lvl == IPL_TTINT) && inop_req[cur_cpu]) {          /* other CPU? the CPU */
    inop_req[cur_cpu] = 0;                              /* clears it (CIOP) */
    return SCB_INOP;
    }
if ((lvl == IPL_TTINT) && cur_cpu && tti1_int) {        /* CPU 1's console */
    tti1_int = 0;
    return SCB_TTI;
    }
if ((lvl == IPL_TTINT) && cur_cpu && tto1_int) {
    tto1_int = 0;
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

/* SID: type 6, left CPU bit, revision, serial number */

int32 cpu_sid (void)
{
int32 sid = VAX8800_SID | ((sys_rev & SID_M_REV) << SID_V_REV) | (sys_serial & 0xFFFF);

if (((sys_model == MOD_8800) && (cur_cpu == 0)) ||      /* the one CPU of an 8700 */
    (sys_model == MOD_8700))                            /* and the primary of an */
    sid = sid | SID_LEFT;                               /* 8800 are left CPUs, */
return sid;                                             /* the secondary right */
}

/* Read 8800-specific IPR's */

int32 ReadIPR (int32 rg)
{
int32 val;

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
            inop_req[cur_cpu ^ 1] = 1;                  /* SCB 80) */
        break;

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
if (nbi_is_nbia (pa))                                   /* NBIA registers? */
    return nbia_rd (pa);
if ((pa - REGBASE) < BI_NODESPACE) {                    /* VAXBI 0 node space: */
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
if (nbi_is_nbia (pa)) {                                 /* NBIA registers? */
    nbia_wr (pa, val, lnt);
    SET_IRQL;
    return;
    }
if ((pa - REGBASE) < BI_NODESPACE) {                    /* VAXBI 0 node space: */
    if (bi_nexus_wr (NEXUS_GETNEX (pa), val, (int32) pa, lnt) == SCPE_OK)
        SET_IRQL;                                       /* a node answered */
    else nbi_bi_noack (pa, TRUE);                       /* no acknowledge */
    return;
    }
nmi_timeout (pa, NMIFSR_BUF_WR);                        /* no response */
}

/* ReadIO/WriteIO: no separate I/O space (ADDR_IS_IO is never true) */

int32 ReadIO (uint32 pa, int32 lnt)
{
return ReadReg (pa, lnt);
}

void WriteIO (uint32 pa, int32 val, int32 lnt)
{
WriteReg (pa, val, lnt);
}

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
            R[1] = (int32) (dibp->ba & 0xF);            /* BI 0, its node */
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
    inop_req[i] = 0;
    cpu_halt_code[i] = 0;
    }
nmi_fault_int = 0;
mchk_upc = 0;
sim_vm_cmd = vax8800_cmd;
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

/* Unibus: none until a DWBUA is configured (phase 7).  The Unibus
   controllers of the shared disk code (RQ-RQD in pdp11_rq.c, which also
   holds the KDB50) are not in the device list; their Unibus transfers
   would move nothing */

int32 Map_ReadB (uint32 ba, int32 bc, uint8 *buf) { return bc; }
int32 Map_ReadW (uint32 ba, int32 bc, uint16 *buf) { return bc; }
int32 Map_WriteB (uint32 ba, int32 bc, const uint8 *buf) { return bc; }
int32 Map_WriteW (uint32 ba, int32 bc, const uint16 *buf) { return bc; }

/* Unibus tables of the shared I/O library (pdp11_io_lib.c, auto_config):
   the system has no Unibus until a DWBUA is configured (phase 7, when
   vax820_uba.c supplies them); empty tables mean "no Unibus device" */

int32 autcon_enb = 1;                                   /* autoconfig enable */
int32 int_req[IPL_HLVL] = { 0 };                        /* Unibus int requests */
t_stat (*iodispR[IOPAGESIZE >> 1])(int32 *dat, int32 ad, int32 md);
t_stat (*iodispW[IOPAGESIZE >> 1])(int32 dat, int32 ad, int32 md);
DIB *iodibp[IOPAGESIZE >> 1];
int32 (*int_ack[IPL_HLVL][32])(void);                   /* int ack routines */
int32 int_vec[IPL_HLVL][32];                            /* int req to vector */

/* Build dib_tab from device list: the VAXBI nodes (DEV_NEXUS devices,
   the NBIB included) */

t_stat build_dib_tab (void)
{
uint32 i;
DEVICE *dptr;
DIB *dibp;
t_stat r;

init_nexus_tab ();
for (i = 0; (dptr = sim_devices[i]) != NULL; i++) {     /* loop thru dev */
    dibp = (DIB *) dptr->ctxt;                          /* get DIB */
    if (dibp && !(dptr->flags & DEV_DIS) && (dptr->flags & DEV_NEXUS)) {
        if ((r = build_nexus_tab (dptr, dibp)) != SCPE_OK)
            return r;
        }
    }
return bi_count_rules ("");
}

/* CPU model, serial number */

t_stat cpu_set_model (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
if (cptr == NULL)
    return SCPE_ARG;
if (strcmp (cptr, "8800") == 0)
    sys_model = MOD_8800;
else if (strcmp (cptr, "8700") == 0)
    sys_model = MOD_8700;
else if (strcmp (cptr, "8550") == 0)
    sys_model = MOD_8550;
else if (strcmp (cptr, "8500") == 0)
    sys_model = MOD_8500;
else
    return SCPE_ARG;
return SCPE_OK;
}

t_stat cpu_print_model (FILE *st)
{
static const char *names[] = { "8800", "8700", "8550", "8500" };

fprintf (st, "VAX %s", names[sys_model & 3]);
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
   with SID<23> = n), secondary enabled, single CPU, left CPU primary, bit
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

int32 con_config_word (void)
{
switch (sys_model) {

    case MOD_8800:                                      /* C7 */
        return CONF_CPU0 | CONF_CPU1 | CONF_2ND_ENA | CONF_LEFTPRIM | CONF_B7;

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
   "secondary boot"), PC the restart address from the RPB, SP the RPB's
   address + 200 (FIND/RPB loads SP so: VMS's restart routine finds the
   RPB at -200(SP)) */

void cpu_boot_other (void)
{
int32 rpb;

if (sys_model != MOD_8800) {
    sim_debug (NMIDEB_IPR, &nmi_dev, "boot of the other CPU requested: no second CPU\n");
    return;
    }
if (cpu_mp_run[1]) {                                    /* already running (in */
    sim_debug (NMIDEB_IPR, &nmi_dev, "boot of the other CPU requested: it runs\n");
    return;                                             /* VMS's wait loop) */
    }
if ((rpb = cpu_find_rpb ()) < 0) {
    sim_debug (NMIDEB_IPR, &nmi_dev, "boot of the other CPU requested: no RPB found\n");
    return;
    }
sim_debug (NMIDEB_IPR, &nmi_dev, "starting the secondary CPU: RPB at %08X, restart at %08X\n",
           rpb, ReadLP (rpb + 4));
cpu_setreg (1, nAP, 6);                                 /* halt code: secondary boot */
cpu_setreg (1, nSP, rpb + 0x200);                       /* FIND/RPB: SP = RPB + 200 */
cpu_start (1, (uint32) ReadLP (rpb + 4));               /* mapen 0, PSL 041F0000 */
}

/* A secondary halted (vax_cpu.c, cpu_mp_stop): the console notes it; the
   next START/CPU boots it again */

void rxcd_halt (int32 cpu, int32 code, int32 pc)
{
cpu_halt_code[cpu] = code;
sim_debug (NMIDEB_IPR, &nmi_dev, "CPU %d halted, code %X, PC %08X\n", cpu, code, pc);
}

t_stat cpu_model_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "Initial memory size is 32MB.\n\n");
fprintf (st, "The CPU is one of the VAX 8800 family (KA88), set by SET CPU MODEL=\n");
fprintf (st, "8800, 8700 (the default), 8550 or 8500.  The model gives the SID's left\n");
fprintf (st, "CPU bit and the configuration the console reports to VMS.  An 8800 has two\n");
fprintf (st, "CPUs: the primary (left, CPU 0) and the secondary (right, CPU 1), which\n");
fprintf (st, "the console starts when VMS asks for it (START/CPU, multiprocessing);\n");
fprintf (st, "they take turns of QUANTUM instructions on the host.  The VAXBI: HELP NBI.\n\n");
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
fprintf (st, "SIMH's built-in VMB and the console's VMB.EXE both boot VMS on the VAX\n");
fprintf (st, "8800 family.  SHOW NBI NODES lists the VAXBI nodes.\n\n");
return SCPE_OK;
}
