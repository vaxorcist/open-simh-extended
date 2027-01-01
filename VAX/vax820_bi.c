/* vax820_bi.c: VAX 8200 BI

   Copyright (c) 2019, Matt Burke
   This module incorporates code from SimH, Copyright (c) 2004-2008, Robert M Supnik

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

   This module contains the VAX 8200 system-specific registers and devices.

   bi                   bus controller
*/

#include "vax_defs.h"
#include "sim_sound.h"

#ifdef DONT_USE_INTERNAL_ROM
#define BOOT_CODE_FILENAME "vmb.exe"
#else /* !DONT_USE_INTERNAL_ROM */
#include "vax_vmb_exe.h" /* Defines BOOT_CODE_FILENAME and BOOT_CODE_ARRAY, etc */
#endif /* DONT_USE_INTERNAL_ROM */

/* KA820 specific IPRs */

/* Writeable control store */

#define MBRK_RW         0x1FFF                          /* microbreak */

/* Accelerator control/status register */

#define ACCS_ON         0x1                             /* enable F-chip */ 
#define ACCS_RW         (ACCS_ON)

/* KA820 boot device definitions */

struct boot_dev {
    const char          *name;
    int32               code;
    int32               let;
    };

uint32 nexus_req[NEXUS_HLVL];                           /* nexus int req */
int32 ipr_int = 0;
int32 rxcd_int = 0;
int32 ipir_h = 0;                                       /* (ipir: vax820_defs.h) */
int32 *ipir_p = &ipir_h;
int32 accs = 0;
int32 sys_model = 0;
int32 mchk_flag[KA_NUM] = { 0 };

/* Machine check logout data of the failing VAXBI transaction (KA820
   Technical Manual 5.2.1): the Memory Address Register (MTEMP9) and the
   status word (MTEMPC), set by bi_mchk () before the machine check */

static uint32 mchk_mar = 0;                             /* memory address reg */
static int32 mchk_stat = 0;                             /* status word */
static int32 mchk_pc = 0;                               /* PC at failure */
uint32 bi_last_mar = 0;                                 /* MAR of the last bus read */

#define MCST_MARLCK     0x00000001                      /* MAR locked */
#define MCST_PCERR      0x00000002                      /* port controller error */
#define MCST_V_EVENT    16                              /* VAXBI event code */
#define MCST_WMEM       0x00200000                      /* write memory */
#define MCST_BIERR      0x00400000                      /* VAXBI error */
#define MCST_INVALID    0x00400000                      /* (SIMH's former value) */
#define BIEV_RDSR       0x18                            /* read data substitute */
#define BIEV_NCRMC      0x1A                            /* NO ACK to master command */

extern uint32 ka_pcsr[KA_NUM];
char cpu_boot_cmd[CBUFSIZE]  = { 0 };                   /* boot command */


static struct boot_dev boot_tab[] = {
    { "HK", BOOT_HK, 0 },
    { "RL", BOOT_RL, 0 },
    { "RQ", BOOT_UDA, 1 << 24 },
    { "RQB", BOOT_UDA, 1 << 24 },
    { "RQC", BOOT_UDA, 1 << 24 },
    { "RQD", BOOT_UDA, 1 << 24 },
    { "CS", BOOT_CS, 0 },
    { "KDB", BOOT_BDA, 0 },                             /* KDB50: its BI node in R1 */
    { NULL }
    };

extern int32 tti_int, fl_int;
extern int32 cur_cpu;

t_stat bi_reset (DEVICE *dptr);
extern DEVICE mctl_dev;
extern void mctl_board_text (int32 i, char *buf, size_t lnt);
static void bi820_node_text (int32 node, int32 dtype, char *buf, size_t lnt);

/* The VAX 8200's part of the shared VAXBI code (vax_bi.c): the MS820
   memory boards are the units of MCTL; SHOW BI NODES notes which KA820 is
   the primary and where the DWBUA's Unibus window is */

const BI_HOST bi_host = {
    &mctl_dev, MCTL_NUM, &mctl_board_node, &mctl_board_text, &bi820_node_text,
    NULL,                                               /* the KA820 has no DIB */
    NULL,                                               /* one VAXBI */
    NULL                                                /* (no BI heading) */
    };
t_stat vax820_boot (int32 flag, CONST char *ptr);
t_stat vax820_boot_parse (int32 flag, CONST char *ptr);
t_stat cpu_boot (int32 unitno, DEVICE *dptr);

extern void uba_eval_int (void);
extern int32 uba_get_ubvector (int32 lvl);
extern int32 iccs_rd (void);
extern int32 nicr_rd (void);
extern int32 icr_rd (void);
extern int32 todr_rd (void);
extern int32 rxcs_rd (void);
extern int32 rxdb_rd (void);
extern int32 txcs_rd (void);
extern int32 rxcd_rd (void);
extern int32 pcsr_rd (int32 pa);
extern int32 fl_rd (int32 pa);
extern void iccs_wr (int32 dat);
extern void nicr_wr (int32 dat);
extern void todr_wr (int32 dat);
extern void rxcs_wr (int32 dat);
extern void txcs_wr (int32 dat);
extern void txdb_wr (int32 dat);
extern void rxcd_wr (int32 val);
extern void pcsr_wr (int32 pa, int32 val, int32 lnt);
extern void fl_wr (int32 pa, int32 val, int32 lnt);
extern void init_ubus_tab (void);
extern t_stat build_ubus_tab (DEVICE *dptr, DIB *dibp);

/* BI data structures

   bi_dev       BI device descriptor
   bi_unit      BI unit
   bi_reg       BI register list
*/

UNIT bi_unit = { UDATA (NULL, 0, 0) };

REG bi_reg[] = {
    { HRDATA (NREQ14, nexus_req[0], 16) },
    { HRDATA (NREQ15, nexus_req[1], 16) },
    { HRDATA (NREQ16, nexus_req[2], 16) },
    { HRDATA (NREQ17, nexus_req[3], 16) },
    { NULL }
    };

MTAB bi_mod[] = {
    { MTAB_XTD|MTAB_VDV, 0, "NODES", NULL,
      NULL, &bi_show_nodes, NULL, "Display the VAXBI nodes" },
    { 0 }
    };

static const char *bi_description (DEVICE *dptr)
{
return "VAXBI bus";
}

DEVICE bi_dev = {
    "BI", &bi_unit, bi_reg, bi_mod,
    1, 16, 16, 1, 16, 8,
    NULL, NULL, &bi_reset,
    NULL, NULL, NULL,
    NULL, 0, 0, NULL, NULL, NULL, NULL, NULL, NULL,
    &bi_description
    };

/* Special boot command, overrides regular boot */

CTAB vax820_cmd[] = {
    { "BOOT", &vax820_boot, RU_BOOT,
      "bo{ot} <device>{/R5:flg} boot device\n"
      "                         type HELP CPU to see bootable devices\n", NULL, &run_cmd_message },
    { NULL }
    };

/* The VAX 8200 has three sources of interrupts

   - internal device interrupts (CPU, console, clock)
   - nexus interupts (e.g., memory controller, MBA, UBA)
   - external device interrupts (Unibus)

   Internal devices vector to fixed SCB locations.

   Nexus interrupts vector to an SCB location based on this
   formula: SCB_NEXUS + ((IPL - 0x14) * 0x40) + (TR# * 0x4)

   External device interrupts do not vector directly.
   Instead, the interrupt handler for a given UBA IPL
   reads a vector register that contains the Unibus vector
   for that IPL.
*/
/* Find highest priority vectorable interrupt */

int32 eval_int (void)
{
int32 ipl = PSL_GETIPL (PSL);
int32 cpu_msk = (1u << cur_cpu);
int32 i, t;

static const int32 sw_int_mask[IPL_SMAX] = {
    0xFFFE, 0xFFFC, 0xFFF8, 0xFFF0,                     /* 0 - 3 */
    0xFFE0, 0xFFC0, 0xFF80, 0xFF00,                     /* 4 - 7 */
    0xFE00, 0xFC00, 0xF800, 0xF000,                     /* 8 - B */
    0xE000, 0xC000, 0x8000                              /* C - E */
    };

if (hlt_pin)                                            /* hlt pin int */
    return IPL_HLTPIN;
if ((ipl < IPL_CRDERR) && crd_err)                      /* crd err int */
    return IPL_CRDERR;
if (cur_cpu != 0) {                                     /* attached processor: */
    if ((ipl < IPL_CLKINT) && (tmr_int & cpu_msk))      /* its clock, */
        return IPL_CLKINT;
    if ((ipl < IPL_IPRINT) && (ipir & cpu_msk))         /* only its IPI, its */
        return IPL_IPRINT;                              /* console output and */
    if ((ipl < IPL_TTINT) && (tto_int & cpu_msk))       /* software interrupts; */
        return IPL_TTINT;                               /* device, RXCD, floppy */
    if ((ipl < IPL_TTINT) && slu_int[cur_cpu])         /* (its serial-line */
        return IPL_TTINT;                               /* units 1-3 are its own) */
    goto swint;                                         /* and terminal interrupts */
    }                                                   /* go to the primary */
uba_eval_int ();                                        /* update UBA */
for (i = IPL_HMAX; i >= IPL_HMIN; i--) {                /* chk hwre int */
    if (i <= ipl)                                       /* at ipl? no int */
        return 0;
    if ((i == IPL_CLKINT) && (tmr_int & cpu_msk))       /* its clock (IPL 16, */
        return i;                                       /* first in its level) */
    if (nexus_req[i - IPL_HMIN])                        /* req != 0? int */
        return i;
    }
if ((ipl < IPL_RXCDINT) && rxcd_int)                    /* rxcd int */
    return IPL_RXCDINT;
if ((ipl < IPL_IPRINT) && (ipir & cpu_msk))             /* ipr int */
    return IPL_IPRINT;
if ((ipl < IPL_FLINT) && fl_int && (cur_cpu == 0) &&   /* console floppy int: */
    (ka_pcsr[0] & KA_PCSR_RXIE))                        /* KA0 with RXIE */
    return IPL_FLINT;
if ((ipl < IPL_TTINT) && (tti_int && (cur_cpu == 0)))   /* console int */
    return IPL_TTINT;
if ((ipl < IPL_TTINT) && (tto_int & cpu_msk))           /* console int */
    return IPL_TTINT;
if ((ipl < IPL_TTINT) && slu_int[cur_cpu])              /* serial-line units 1-3 */
    return IPL_TTINT;
swint:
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
int32 i, l;
int32 vec;
int32 cpu_msk = (1u << cur_cpu);

if (lvl == IPL_CRDERR) {                                /* CRD error? */
    crd_err = 0;
    return SCB_CRDERR;
    }
if ((lvl == IPL_CLKINT) && (tmr_int & cpu_msk)) {      /* its clock? (IPL 16 is */
    MP_BCLR (tmr_int, 1u << cur_cpu);                   /* also a BI level) */
    return SCB_INTTIM;                                  /* return vector */
    }
if (lvl > IPL_HMAX) {                                   /* error req lvl? */
    ABORT (STOP_UIPL);                                  /* unknown intr */
    }
if ((lvl <= IPL_HMAX) && (lvl >= IPL_HMIN)) {           /* nexus? */
    l = lvl - IPL_HMIN;
    if (nexus_req[l] & (1u << uba_node ())) {           /* unibus int? */
        nexus_req[l] = nexus_req[l] & ~(1u << uba_node ());
        vec = uba_get_ubvector(l);
        return vec;                                     /* return vector */
        }
    for (i = 0; nexus_req[l] && (i < NEXUS_NUM); i++) {
        if ((nexus_req[l] >> i) & 1) {
            nexus_req[l] = nexus_req[l] & ~(1u << i);
            if (bi_nexus_has_ack (i))                   /* BI node (DMB32): */
                return bi_nexus_ack (i, l + 4);         /* its own vector (0 = */
                                                        /* passive release) */
            vec = SCB_NEXUS + (l << 6) + (i << 2);
            return vec;                                 /* return vector */
            }
        }
    }
if (lvl == IPL_RXCDINT) {
    if (rxcd_int) {
        rxcd_int = 0;                                   /* clear req */
        return SCB_RXCD;                                /* return vector */
        }
    }
if (lvl == IPL_IPRINT) {                                /* inter-processor? */
    if (ipir & (1u << cur_cpu)) {
        MP_BCLR (ipir, 1u << cur_cpu);                  /* clear req */
        return SCB_IPRINT;                              /* return vector */
        }
    }
if (lvl == IPL_FLINT) {                                 /* console floppy? */
    if (fl_int && (cur_cpu == 0) && (ka_pcsr[0] & KA_PCSR_RXIE)) {
        fl_int = 0;                                     /* clear req */
        return SCB_FLINT;                               /* return vector */
        }
    }
if (lvl == IPL_TTINT) {                                 /* console? */
    if (tti_int && (cur_cpu == 0)) {                    /* input? */
        tti_int = 0;                                    /* clear req */
        return SCB_TTI;                                 /* return vector */
        }
    if (tto_int & cpu_msk) {                            /* output? */
        MP_BCLR (tto_int, cpu_msk);                     /* clear its req */
        return SCB_TTO;                                 /* return vector */
        }
    if (mp_self != 0)                                   /* MP=PROCESSES: its serial */
        vec = mp_io (MP_CALL, 0, 0, L_LONG);            /* lines are the primary's */
    else vec = slu_vector ();                           /* serial-line units 1-3 */
    if (vec != 0)
        return vec;
    }
return 0;
}

/* Read 8200-specific IPR's */

int32 ReadIPR (int32 rg)
{
int32 val;

if ((mp_self != 0) &&                                   /* MP=PROCESSES, the KA1 */
    ((rg == MT_ICR) || (rg == MT_TODR) || (rg == MT_RXCD) || /* process: the */
     ((rg >= MT_RXCS1) && (rg <= MT_TXDB3))))           /* primary's timer, TODR, */
    return mp_io (MP_RIPR, rg, 0, L_LONG);              /* RXCD and serial lines */
switch (rg) {

    case MT_ICCS:                                       /* ICCS */
        val = iccs_rd ();
        break;

    case MT_NICR:                                       /* NICR: write only */
        RSVD_OPND_FAULT(ReadIPR);                       /* (TM appendix F; EBKAX
                                                           test 3) */

    case MT_ICR:                                        /* ICR */
        val = icr_rd ();
        break;

    case MT_TODR:                                       /* TODR */
        val = todr_rd ();
        break;

    case MT_RXCS:                                       /* RXCS */
        if (cur_cpu == 0)
            val = rxcs_rd ();
        else
            val = 0;
        break;

    case MT_RXDB:                                       /* RXDB */
        if (cur_cpu == 0)
            val = rxdb_rd ();
        else
            val = 0;
        break;

    case MT_TXCS:                                       /* TXCS */
        val = txcs_rd ();
        break;

    case MT_TBDR:                                       /* TBDR (not impl) */
        val = 0;
        break;

    case MT_CADR:                                       /* CADR: cache disable */
        val = cadr_rd ();
        break;

    case MT_ACCS:                                       /* ACCS */
        val = accs & ACCS_RW;
        break;

    case MT_WCSA:                                       /* WCSA */
        val = wcsa_rd ();
        break;

    case MT_WCSD:                                       /* WCSD */
        val = wcsd_rd ();
        break;

    case MT_SID:                                        /* SID */
        if (sys_model)
            val = VAX820_SID | VAX820_REV | VAX820_PATCH | VAX825_TYP | VAX820_UCODE;
        else
            val = VAX820_SID | VAX820_REV | VAX820_PATCH | VAX820_TYP | VAX820_UCODE;
        break;

    case MT_RXCS1: case MT_RXDB1: case MT_TXCS1:        /* serial-line units */
    case MT_RXCS2: case MT_RXDB2: case MT_TXCS2:        /* 1-3 (TXDBn: write */
    case MT_RXCS3: case MT_RXDB3: case MT_TXCS3:        /* only) */
        val = slu_rd (rg);
        break;

    case MT_BINID:                                      /* BINID */
        val = ka_node (cur_cpu);
        break;

    case MT_RXCD:                                       /* RXCD */
        val = rxcd_rd ();
        break;

    default:
        RSVD_OPND_FAULT(ReadIPR);
        }

return val;
}

/* Write 8200-specific IPR's */

void WriteIPR (int32 rg, int32 val)
{
if ((mp_self != 0) &&                                   /* MP=PROCESSES, the KA1 */
    ((rg == MT_IPIR) || (rg == MT_TODR) || (rg == MT_RXCD) || /* process: IPINTR */
     ((rg >= MT_RXCS1) && (rg <= MT_TXDB3)))) {         /* (BIIC), TODR, RXCD and */
    mp_io (MP_WIPR, rg, val, L_LONG);                   /* serial lines: the */
    return;                                             /* primary */
    }
switch (rg) {

    case MT_IPIR:                                       /* IPIR: a node mask; an */
        ka_send_ipintr (ka_node (cur_cpu), val);        /* IPINTR to each node in */
        break;                                          /* it, as its mask allows */

    case MT_ICCS:                                       /* ICCS */
        iccs_wr (val);
        break;

    case MT_NICR:                                       /* NICR */
        nicr_wr (val);
        break;

    case MT_TODR:                                       /* TODR */
        todr_wr (val);
        break;

    case MT_RXCS:                                       /* RXCS */
        if (cur_cpu == 0)
            rxcs_wr (val);
        break;

    case MT_TXCS:                                       /* TXCS */
        txcs_wr (val);
        break;

    case MT_TXDB:                                       /* TXDB */
        txdb_wr (val);
        break;

    case MT_TBDR:                                       /* TBDR (not impl) */
        break;

    case MT_CADR:                                       /* CADR: cache disable */
        cadr_wr (val);
        break;

    case MT_MCESR:                                      /* MCESR */
        mchk_flag[cur_cpu] = 0;
        break;

    case MT_ACCS:                                       /* ACCS */
        accs = val & ACCS_RW;
        break;

    case MT_WCSA:                                       /* WCSA */
        wcsa_wr (val);
        break;

    case MT_WCSL:                                       /* WCSL: load patches */
        wcs_load (val);
        break;

    case MT_RXCS1: case MT_TXCS1: case MT_TXDB1:        /* serial-line units */
    case MT_RXCS2: case MT_TXCS2: case MT_TXDB2:        /* 1-3 (RXDBn: read */
    case MT_RXCS3: case MT_TXCS3: case MT_TXDB3:        /* only) */
        slu_wr (rg, val);
        break;

    case MT_CACHEX:                                     /* CACHEX: invalidate */
        cachex_wr (val);
        break;

    case MT_BISTOP:                                     /* BISTOP */
        break;

    case MT_RXCD:                                       /* RXCD */
        rxcd_wr (val);
        break;

    default:
        RSVD_OPND_FAULT(WriteIPR);
        }

return;
}

struct reglink {                                        /* register linkage */
    uint32      low;                                    /* low addr */
    uint32      high;                                   /* high addr */
    int32       (*read)(int32 pa);                      /* read routine */
    void        (*write)(int32 pa, int32 val, int32 lnt); /* write routine */
    };

extern int32 ka_priv_rd (int32 pa);
extern void ka_priv_wr (int32 pa, int32 val, int32 lnt);
extern int32 ka_bram_rd (int32 pa);
extern void ka_bram_wr (int32 pa, int32 val, int32 lnt);
extern int32 ka_eep_rd (int32 pa);
extern void ka_eep_wr (int32 pa, int32 val, int32 lnt);

struct reglink regtable[] = {
    { WATCHBASE, WATCHBASE+WATCHSIZE, &wtc_rd_pa, &wtc_wr_pa },
    { 0x20080000, 0x20080100, &ka_priv_rd, &ka_priv_wr },  /* local BIIC */
    { 0x20088000, 0x20088004, &pcsr_rd, &pcsr_wr },
    { 0x20090000, 0x20098000, &ka_bram_rd, &ka_bram_wr },  /* boot RAM */
    { 0x20098000, 0x200A0000, &ka_eep_rd, &ka_eep_wr },    /* EEPROM */
    { 0x200B0000, 0x200B0020, &fl_rd, &fl_wr },
    { 0, 0, NULL, NULL }
    };

/* ReadReg - read register space

   Inputs:
        pa      =       physical address
        lnt     =       length (BWLQ)
   Output:
        longword of data
*/

int32 ReadReg (uint32 pa, int32 lnt)
{
int32 nexus, val;
struct reglink *p;

bi_last_mar = 0x40000000 | (pa & 0x3FFFFFFC);           /* MAR: a longword read */

if (ADDR_IS_REG (pa)) {                                 /* reg space? */
    nexus = NEXUS_GETNEX (pa);                          /* get nexus */
    if (bi_nexus_rd (nexus, &val, pa, lnt) == SCPE_OK) { /* valid? */
        SET_IRQL;
        return val;
        }
    bi_mchk (pa, BIEV_NCRMC);                           /* NO ACK: machine check */
    return 0;
    }
for (p = &regtable[0]; p->low != 0; p++) {
    if ((pa >= p->low) && (pa < p->high) && p->read)
        return p->read (pa);
    }
bi_mchk (pa, BIEV_NCRMC);                               /* NO ACK: machine check */
return 0;
}

/* A VAXBI read failed (NO ACK, or read data substitute from a memory):
   the port controller locks the VAXBI error and event code in its CSR
   (bits <22:16>) and the KA820 takes a machine check with code 10 (BI
   error).  The Memory Address Register holds the physical address with the
   VAXBI data length in <31:30> (memory reads are octaword cache fills,
   code 3; other reads longwords, code 1; EBKAX tests 30 and 32 expect
   C000 0000 + address for memory). */

void bi_mchk (uint32 pa, int32 event)
{
if (pa < REGBASE)                                       /* memory space: */
    mchk_mar = 0xC0000000 | (pa & 0x3FFFFFF0);          /* octaword read */
else mchk_mar = 0x40000000 | (pa & 0x3FFFFFFC);         /* longword read */
mchk_stat = MCST_BIERR | (event << MCST_V_EVENT) | MCST_PCERR | MCST_MARLCK;
mchk_pc = PC;                                           /* PC at detection (the
                                                           abort resets PC to the
                                                           instruction start) */
bi_last_mar = mchk_mar;
if (!(ka_pcsr[cur_cpu] & MCST_BIERR))                   /* PCntl CSR: lock the */
    ka_pcsr[cur_cpu] = (ka_pcsr[cur_cpu] & ~0x003F0000) | /* VAXBI error and */
        MCST_BIERR | (event << MCST_V_EVENT);           /* event code */
MACH_CHECK (MCHK_BIERR);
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
int32 nexus;
struct reglink *p;

if (ADDR_IS_REG (pa)) {                                 /* reg space? */
    nexus = NEXUS_GETNEX (pa);                          /* get nexus */
    if (bi_nexus_wr (nexus, val, pa, lnt) == SCPE_OK) { /* valid? */
        SET_IRQL;
        return;
        }
    }
for (p = &regtable[0]; p->low != 0; p++) {
    if ((pa >= p->low) && (pa < p->high) && p->write) {
        p->write (pa, val, lnt);  
        return;
        }
    }
return;
}

/* Machine check

   Error status word format
   <2:0> =      ASTLVL
   <3> =        PME
   <6:4> =      arith trap code
   Rest will be zero
*/

int32 machine_check (int32 p1, int32 opc, int32 cc, int32 delta)
{
int32 acc;
int32 va = mchk_va;                                     /* failing reference */
int32 fpc = mchk_stat? mchk_pc: PC;                     /* PC at failure */
uint32 mar = mchk_mar;
int32 stat = mchk_stat;

mchk_mar = 0;                                           /* used up */
mchk_stat = 0;
if (mchk_flag[cur_cpu])                                 /* double error? */
    ABORT (STOP_INIE);                                  /* halt */
mchk_flag[cur_cpu] = 1;
if (in_ie)                                              /* in exc? panic */
    ABORT (STOP_INIE);
cc = intexc (SCB_MCHK, cc, 0, IE_SVE);                  /* take exception */
acc = ACC_MASK (KERN);                                  /* in kernel mode */
in_ie = 1;
SP = SP - 36;                                           /* push 8 words */
Write (SP, 32, L_LONG, WA);                             /* # bytes */
Write (SP + 4, p1, L_LONG, WA);                         /* mcheck type */
Write (SP + 8, 0, L_LONG, WA);                          /* parameter 1 */
Write (SP + 12, va, L_LONG, WA);                        /* VA */
Write (SP + 16, va + 4, L_LONG, WA);                    /* VA prime */
Write (SP + 20, mar, L_LONG, WA);                       /* memory address */
Write (SP + 24, stat? stat: MCST_INVALID, L_LONG, WA);  /* status word */
Write (SP + 28, fpc, L_LONG, WA);                       /* PC at failure */
Write (SP + 32, 0, L_LONG, WA);                         /* uPC at failure */
in_ie = 0;
return cc;
}

/* Console entry - only reached if CONHALT is set (AUTORESTART is set */

int32 con_halt (int32 code, int32 cc)
{
#if defined (VAX_MP)
if (cur_cpu != 0) {                                     /* attached processor: */
    extern t_bool cpu_mp_stop (int32 cpu, int32 code);  /* only it halts (console */
    cpu_mp_stop (cur_cpu, code);                        /* mode); never a reboot */
    return cc;
    }
#endif
if ((cpu_boot_cmd[0] == 0) ||                           /* saved boot cmd? */
    (vax820_boot_parse (0, cpu_boot_cmd) != SCPE_OK) || /* reparse the boot cmd */ 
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

t_stat vax820_boot (int32 flag, CONST char *ptr)
{
t_stat r;

r = vax820_boot_parse (flag, ptr);                      /* parse the boot cmd */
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

t_stat vax820_boot_parse (int32 flag, CONST char *ptr)
{
char gbuf[CBUFSIZE];
char *slptr;
const char *regptr;
int32 i, r5v, unitno;
uint32 ba;
DEVICE *dptr;
UNIT *uptr;
DIB *dibp;
t_stat r;

if (!ptr || !*ptr)
    return SCPE_2FARG;
if ((r = bi_count_rules ("BOOT: ")) != SCPE_OK)        /* VAXBI configuration */
    return r;
if (sim_sound_enabled () &&
    ((r = bi_realism_rules (NULL, 0, "BOOT: ")) != SCPE_OK))
    return r;
mctl_warn_count ("BOOT: ");                             /* more than 8 boards */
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
if (flag == RU_BOOT)                                    /* BOOT command: */
    sim_boot_unit_check (dptr, uptr);                   /* warn if the drive is not ready */
dibp = (DIB *) dptr->ctxt;                              /* get DIB */
if (dibp == NULL)                                       /* none (console */
    ba = 0;                                             /* floppy CS): as on */
else                                                    /* the 780 and 8600 */
    ba = dibp->ba;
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
        R[0] = boot_tab[i].code;
        if (boot_tab[i].code == BOOT_BDA) {             /* BI disk adapter: */
            R[1] = (int32) (ba & 0xF);                  /* its node; no */
            R[2] = 0;                                   /* Unibus address */
            }
        else {
            R[1] = uba_node ();
            R[2] = boot_tab[i].let | (ba & UBADDRMASK);
            }
        R[3] = unitno;
        R[4] = 0;
        R[5] = r5v;
        return SCPE_OK;
        }
    }
return SCPE_NOFNC;
}

/* Bootstrap - finish up bootstrap process */

t_stat cpu_boot (int32 unitno, DEVICE *dptr)
{
t_stat r;

r = cpu_load_vmb (BOOT_CODE_FILENAME, BOOT_CODE_ARRAY, BOOT_CODE_SIZE);
if (r != SCPE_OK)
    return r;
SP = PC = 512;
return SCPE_OK;
}

/* BI reset */

t_stat bi_reset (DEVICE *dptr)
{
accs = ACCS_ON;                                         /* enabled by default */
ipr_int = 0;
rxcd_int = 0;
ipir = 0;
sim_vm_cmd = vax820_cmd;
sim_sound_register_enable_check (&bi_rlz_enable_check); /* realism: BI rules */
return SCPE_OK;
}

/* SHOW BI NODES: the KA820's role, the DWBUA's Unibus window */

static void bi820_node_text (int32 node, int32 dtype, char *buf, size_t lnt)
{
if (dtype == DTYPE_KA820)
    snprintf (buf, lnt, "%s", (ka_cpu_of_node (node) == 0) ? "primary" : "attached");
if (dtype == DTYPE_DWBUA)
    snprintf (buf, lnt, "Unibus window %08X", uba_winbase);
}

/* Build dib_tab from device list */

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
        if (dptr->flags & DEV_NEXUS) {                  /* Nexus? */
            if ((r = build_nexus_tab (dptr, dibp)))     /* add to dispatch table */
                return r;
            }
        else {                                          /* no, Unibus device */
            if ((r = build_ubus_tab (dptr, dibp)))      /* add to dispatch tab */
                return r;
            }                                           /* end else */
        }                                               /* end if enabled */
    }                                                   /* end for */
return mctl_build_nexus ();                             /* the memory boards */
}

t_stat cpu_set_model (UNIT *uptr, int32 val, CONST char *cptr, void *desc)
{
if (cptr == NULL)
    return SCPE_ARG;
if (strcmp(cptr, "8200") == 0) {
   sys_model = 0;
   strcpy (sim_name, "VAX 8200 (KA820)");
   }
else if (strcmp(cptr, "8250") == 0) {
   sys_model = 1;
   strcpy (sim_name, "VAX 8250 (KA825)");
   }
else
   return SCPE_ARG;
return SCPE_OK;
}

t_stat cpu_print_model (FILE *st)
{
extern DEVICE ka_dev[];
t_bool dual = ((ka_dev[1].flags & DEV_DIS) == 0);       /* KA1 enabled: 8300/8350 */

fprintf (st, "VAX %s", (sys_model ? (dual ? "8350" : "8250") : (dual ? "8300" : "8200")));
return SCPE_OK;
}

t_stat cpu_model_help (FILE *st, DEVICE *dptr, UNIT *uptr, int32 flag, const char *cptr)
{
fprintf (st, "Initial memory size is 4MB (two MS820-AA boards).  SET CPU nM sets the\n");
fprintf (st, "memory boards from a table (HELP MCTL); SET MCTLn TYPE=... configures each\n");
fprintf (st, "of the twelve boards by hand.  SHOW BI shows the VAXBI nodes; every BI\n");
fprintf (st, "device has SET dev NODE=n (KA0 2, KA1 1, UBA 0, KDB 4, DMB 5, TB 6, ET 7,\n");
fprintf (st, "MCTL0-MCTL7 15-8 by default).\n\n");
fprintf (st, "The simulator is booted with the BOOT command:\n\n");
fprintf (st, "   sim> BO{OT} <device>{/R5:flags}\n\n");
fprintf (st, "where <device> is one of:\n\n");
fprintf (st, "   HKn        to boot from hkn\n");
fprintf (st, "   RLn        to boot from rln\n");
fprintf (st, "   RQn        to boot from rqn\n");
fprintf (st, "   RQBn       to boot from rqbn\n");
fprintf (st, "   RQCn       to boot from rqcn\n");
fprintf (st, "   RQDn       to boot from rqdn\n");
fprintf (st, "   TQn        to boot from tqn\n");
fprintf (st, "   CS         to boot from console RL\n\n");
return SCPE_OK;
}

/* A cache data parity error on a read (KA820 cache with wrong parity
   forced by the PCntl CSR, EBKAX test 47): machine check code 08, status
   bit <14> (cache or BTB data parity, from the PCntl CSR), port
   controller error, MAR locked; the MAR still holds the last bus address,
   as the data came from the cache */

#define MCST_CPAR       0x00004000                      /* cache data parity */

void bi_mchk_cache (void)
{
mchk_mar = bi_last_mar;
mchk_stat = MCST_CPAR | MCST_PCERR | MCST_MARLCK;
mchk_pc = PC;
ka_pcsr[cur_cpu] |= MCST_CPAR;                          /* PCntl CSR PER */
MACH_CHECK (MCHK_CPAR);
}
