/* vax6000_defs.h: VAX 6000 (XMI) model-specific definitions file

   Copyright (c) 2026, Ulli (open-simh-extended); written by Claude
   This module incorporates code from SimH, Copyright (c) 1998-2019,
   Robert M Supnik (vaxmod_defs.h)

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

   21-Dec-2026  Ulli    First version: VAX 6210, one KA62A (docs/VAX6000_plan.md,
                        phase 2)

   This file covers the VAX 6000 family on the XMI bus, beginning with the
   VAX 6200 (KA62A CPU, MS62A memory; DEC: EK-620AA-TM-001, VAX 6200 System
   Technical User's Guide; page numbers below are that manual's).

   System memory map (2-12..2-15, figure 3-2, table 3-9)

        0000 0000 - 1FFF FFFF           main memory (MS62A nodes, 512 MB space)
        2000 0000                       CSR1 (KA62A, private)
        2004 0000 - 2007 FFFF           console ROM (SYSTYPE at 2004 0004)
        2008 0000 - 2008 7FFF           EEPROM
        200C 0000 - 2013 FFFF           ROM and EEPROM again, not halt protected
        2014 0000 - 2014 014F           SSC registers
        2014 0400 - 2014 07FF           SSC battery RAM
        2101 0000 - 2101 FFFF           interprocessor IVINTR generation
        2102 0000 - 2102 FFFF           write error IVINTR generation
        2180 0000 - 21FF FFFF           XMI node space (512 KB per node)
        2200 0000 - 3FFF FFFF           XMI I/O adapter space (DWMBA, phase 3)

   Private space (2000 0000 - 217F FFFF) belongs to each CPU and never goes
   onto the XMI; everything else is an XMI transaction.
*/

#ifdef FULL_VAX                                         /* the KA62A's CVAX: the */
#undef FULL_VAX                                         /* MicroVAX subset, as the */
#endif                                                  /* KA655 (vaxmod_defs.h) */

#ifdef CMPM_VAX                                         /* no compatibility mode */
#undef CMPM_VAX
#endif

#ifndef _VAX_6000_DEFS_H_
#define _VAX_6000_DEFS_H_       1

/* Microcode constructs: the CVAX, as on the KA655 (vaxmod_defs.h) */

#define CVAX_SID        (10 << 24)                      /* system ID: CVAX */
#define CVAX_UREV       6                               /* ucode revision */
#define CON_HLTPIN      0x0200                          /* external CPU halt */
#define CON_PWRUP       0x0300                          /* powerup code */
#define CON_HLTINS      0x0600                          /* HALT instruction */
#define CON_BADPSL      0x4000                          /* invalid PSL flag */
#define CON_MAPON       0x8000                          /* mapping on flag */
#define MCHK_TBM_P0     0x05                            /* PPTE in P0 */
#define MCHK_TBM_P1     0x06                            /* PPTE in P1 */
#define MCHK_M0_P0      0x07                            /* PPTE in P0 */
#define MCHK_M0_P1      0x08                            /* PPTE in P1 */
#define MCHK_INTIPL     0x09                            /* invalid ireq */
#define MCHK_READ       0x80                            /* read error (table 3-3); */
#define MCHK_WRITE      0x82                            /* + 1 for SCB/PCB/SPTE */

/* Machine specific IPRs (table 3-7): IPR 64-127 are reserved (reserved
   operand fault) */

#define MT_CADR         37
#define MT_MCESR        38
#define MT_MSER         39
#define MT_CONPC        42                              /* SAVPC */
#define MT_CONPSL       43                              /* SAVPSL */
#define MT_IORESET      55
#define MT_MAX          63                              /* last valid IPR */

/* Memory system error register, cache disable register (CVAX) */

#define MSER_HM         0x80                            /* hit/miss */
#define CADR_RW         0xF3
#define CADR_MBO        0x0C

/* System models (SET CPU MODEL=): the last digit is the number of CPUs
   (decision D-5).  Phase 2 builds one KA62A: the VAX 6210 */

#define MOD_6210        0                               /* one KA62A */
extern int32 sys_model;

/* CPUs: up to 4 KA62As on a VAX 6200 (decision D-10, figure 1-6); this
   phase runs one, context 0 */

#define KA_NUM          4

/* Memory: MS62A modules of 32 MB, up to 8 (256 MB, figure 1-6) */

#define MS62A_SIZE      (1u << 25)                      /* 32 MB per module */
#define MEM_NUM         8                               /* MS62A modules */
#define MAXMEMWIDTH     28                              /* 256 MB */
#define MAXMEMSIZE      (1 << MAXMEMWIDTH)
#define MAXMEMWIDTH_X   28                              /* no extended memory */
#define MAXMEMSIZE_X    (1 << MAXMEMWIDTH_X)
#define INITMEMSIZE     (1 << 26)                       /* 64 MB: two modules */
#define MEMSIZE         (cpu_unit.capac)
#define ADDR_IS_MEM(x)  (((uint32) (x)) < MEMSIZE)
#define MEM_MODIFIERS   { UNIT_MSIZE, (1u << 25), NULL,  "32M", &cpu_set_size, NULL, NULL, "Set Memory to 32M bytes (one MS62A)" },       \
                        { UNIT_MSIZE, (2u << 25), NULL,  "64M", &cpu_set_size, NULL, NULL, "Set Memory to 64M bytes (two MS62A)" },       \
                        { UNIT_MSIZE, (3u << 25), NULL,  "96M", &cpu_set_size, NULL, NULL, "Set Memory to 96M bytes (three MS62A)" },     \
                        { UNIT_MSIZE, (4u << 25), NULL, "128M", &cpu_set_size, NULL, NULL, "Set Memory to 128M bytes (four MS62A)" },     \
                        { UNIT_MSIZE, (5u << 25), NULL, "160M", &cpu_set_size, NULL, NULL, "Set Memory to 160M bytes (five MS62A)" },     \
                        { UNIT_MSIZE, (6u << 25), NULL, "192M", &cpu_set_size, NULL, NULL, "Set Memory to 192M bytes (six MS62A)" },      \
                        { UNIT_MSIZE, (7u << 25), NULL, "224M", &cpu_set_size, NULL, NULL, "Set Memory to 224M bytes (seven MS62A)" },    \
                        { UNIT_MSIZE, (8u << 25), NULL, "256M", &cpu_set_size, NULL, NULL, "Set Memory to 256M bytes (eight MS62A)" },    \
                        { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "MEMORY", NULL, NULL, &cpu_show_memory, NULL, "Display memory configuration" }
extern t_stat cpu_show_memory (FILE* st, UNIT* uptr, int32 val, CONST void* desc);
#define CPU_MODEL_MODIFIERS { MTAB_XTD|MTAB_VDV, 0, "MODEL", "MODEL=6210",                              \
                              &cpu_set_model, &cpu_show_model, NULL, "Set/Display processor model" },

/* KA62A private space (figure 3-2, table 3-9) */

#define CSR1BASE        0x20000000                      /* CSR1 */
#define ROMBASE         0x20040000                      /* console ROM */
#define ROMAWIDTH       18                              /* 256 KB */
#define ROMSIZE         (1u << ROMAWIDTH)
#define ROMBASE2        0x200C0000                      /* the ROM, not halt protected */
#define SYSTYPE_OFS     4                               /* SYSTYPE: ROM + 4 */
#define EEPBASE         0x20080000                      /* EEPROM */
#define EEPAWIDTH       15                              /* 32 KB */
#define EEPSIZE         (1u << EEPAWIDTH)
#define EEPBASE2        0x20100000                      /* the EEPROM, not halt protected */
#define SSCBASE         0x20140000                      /* SSC registers */
#define SSCSIZE         0x150
#define NVRBASE         0x20140400                      /* SSC battery RAM */
#define NVRAWIDTH       10                              /* 1 KB */
#define NVRSIZE         (1u << NVRAWIDTH)
#define IPIVBASE        0x21010000                      /* IP IVINTR generation */
#define WEIVBASE        0x21020000                      /* WE IVINTR generation */
#define IVSIZE          0x10000
#define PRIVEND         0x21800000                      /* end of private space */

/* Address tests the common code uses: everything that is not memory goes
   to ReadReg/WriteReg (vax6000_ka.c) */

#define ADDR_IS_IO(x)   (0)
#define ADDR_IS_ROM(x)  (0)
#define ADDR_IS_CDG(x)  (0)
#define ADDR_IS_NVR(x)  (0)

/* Machine specific reserved operand tests (mostly NOPs), as on the KA655 */

#define ML_PA_TEST(r)
#define ML_LR_TEST(r)
#define ML_SBR_TEST(r)
#define ML_PXBR_TEST(r)
#define LP_AST_TEST(r)
#define LP_MBZ84_TEST(r)
#define LP_MBZ92_TEST(r)

#define MT_AST_TEST(r)  if ((r) > AST_MAX) RSVD_OPND_FAULT(MT_AST_TEST)

/* I/O modes (PDP-11 compatibility) */

#define READ            0
#define WRITE           (L_WORD)
#define WRITEB          (L_BYTE)

/* Common CSI flags */

#define CSR_V_GO        0                               /* go */
#define CSR_V_IE        6                               /* interrupt enable */
#define CSR_V_DONE      7                               /* done */
#define CSR_V_BUSY      11                              /* busy */
#define CSR_V_ERR       15                              /* error */
#define CSR_GO          (1u << CSR_V_GO)
#define CSR_IE          (1u << CSR_V_IE)
#define CSR_DONE        (1u << CSR_V_DONE)
#define CSR_BUSY        (1u << CSR_V_BUSY)
#define CSR_ERR         (1u << CSR_V_ERR)

/* Timers */

#define TMR_CLK         0                               /* 100Hz clock */

/* I/O system definitions */

#define MT_MAXFR        (1 << 16)                       /* magtape max rec */

#define DEV_V_XMI       (DEV_V_UF + 0)                  /* XMI node */
#define DEV_V_FFUF      (DEV_V_UF + 1)                  /* first free flag */
#define DEV_XMI         (1u << DEV_V_XMI)
#define DEV_UBUS        (0)
#define DEV_QBUS        (0)
#define DEV_Q18         (0)

#define UNIBUS          FALSE

#define DEV_RDX         16                              /* default device radix */

/* Device information block (the console devices of vax_stddev.c use it) */

#define VEC_DEVMAX      4                               /* max device vec */

typedef struct {
    uint32              ba;                             /* base addr */
    uint32              lnt;                            /* length */
    t_stat              (*rd)(int32 *dat, int32 ad, int32 md);
    t_stat              (*wr)(int32 dat, int32 ad, int32 md);
    int32               vnum;                           /* vectors: number */
    int32               vloc;                           /* locator */
    int32               vec;                            /* value */
    int32               (*ack[VEC_DEVMAX])(void);       /* ack routine */
    uint32              ulnt;                           /* IO length per-device */
    int32               numc;                           /* Number of controllers */
    DEVICE              *dptr;                          /* back pointer to related device */
    } DIB;

#define IOBA_AUTO       (0)                             /* Assigned by Auto Configure */

/* Interrupts (table 3-1): the CPU's own hardware levels 14-17 keep their
   requests in int_req, one bit per source; the levels above (hard errors
   1D, soft errors 1A) are evaluated in vax6000_ka.c.  Within each level,
   priority is right to left.

   IPL 1D       hard errors (MEMERR, SCB 60)
   IPL 17       XMI level 7 INTR (phase 3)
   IPL 16       interval timer (SCB C0), interprocessor IVINTR (SCB 80),
                XMI level 6 INTR
   IPL 15       console terminal (SCB F8/FC), SSC timers (vector from the
                SSC's TIVR), XMI level 5 INTR
   IPL 14       XMI level 4 INTR */

#define IPL_HMAX        0x17                            /* highest hwre level */
#define IPL_HMIN        0x14                            /* lowest hwre level */
#define IPL_HLVL        (IPL_HMAX - IPL_HMIN + 1)       /* # hardware levels */
#define IPL_SMAX        0xF                             /* highest swre level */
#define IPL_MEMERR      0x1D                            /* hard errors */

#define INT_V_IPINT     0                               /* IPL 16: IP IVINTR */
#define INT_V_CLK       1                               /* interval timer (lowest) */

#define INT_V_TTI       0                               /* IPL 15: console */
#define INT_V_TTO       1
#define INT_V_TMR0      2                               /* SSC timers */
#define INT_V_TMR1      3

#define INT_IPINT       (1u << INT_V_IPINT)
#define INT_CLK         (1u << INT_V_CLK)
#define INT_TTI         (1u << INT_V_TTI)
#define INT_TTO         (1u << INT_V_TTO)
#define INT_TMR0        (1u << INT_V_TMR0)
#define INT_TMR1        (1u << INT_V_TMR1)

#define IPL_IPINT       (0x16 - IPL_HMIN)               /* relative IPL */
#define IPL_CLK         (0x16 - IPL_HMIN)
#define IPL_TTI         (0x15 - IPL_HMIN)
#define IPL_TTO         (0x15 - IPL_HMIN)
#define IPL_TMR0        (0x15 - IPL_HMIN)
#define IPL_TMR1        (0x15 - IPL_HMIN)

#define SCB_IPINT       0x80                            /* interprocessor IVINTR */

/* Device vectors */

#define VEC_AUTO        (0)                             /* Assigned by Auto Configure */
#define VEC_FLOAT       (0)                             /* Assigned by Auto Configure */
#define VEC_QBUS        0
#define VEC_Q           0000

/* Interrupt macros */

#define IVCL(dv)        ((IPL_##dv * 32) + INT_V_##dv)
#define IREQ(dv)        int_req[IPL_##dv]
#define SET_INT(dv)     int_req[IPL_##dv] = int_req[IPL_##dv] | (INT_##dv)
#define CLR_INT(dv)     int_req[IPL_##dv] = int_req[IPL_##dv] & ~(INT_##dv)
#define IORETURN(f,v)   ((f)? (v): SCPE_OK)             /* cond error return */

/* Boot definitions (phase 4) */

#define BOOT_UDA        17
#define BOOT_BDA        33                              /* KDB50 (BTD$K_BDA) */

/* Function prototypes for I/O */

int32 Map_ReadB (uint32 ba, int32 bc, uint8 *buf);
int32 Map_ReadW (uint32 ba, int32 bc, uint16 *buf);
int32 Map_WriteB (uint32 ba, int32 bc, const uint8 *buf);
int32 Map_WriteW (uint32 ba, int32 bc, const uint16 *buf);

#include "pdp11_io_lib.h"

/* Function prototypes for system-specific unaligned support */

int32 ReadIOU (uint32 pa, int32 lnt);
int32 ReadRegU (uint32 pa, int32 lnt);
void WriteIOU (uint32 pa, int32 val, int32 lnt);
void WriteRegU (uint32 pa, int32 val, int32 lnt);

/* MS62A memory (vax6000_mem.c) */

t_stat mem_build_tab (void);                            /* register the MS62A nodes */

/* Function prototypes for virtual and physical memory interface (inlined) */

#include "vax_mmu.h"

#endif
