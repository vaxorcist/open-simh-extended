/* vax8800_defs.h: VAX 8800 family model-specific definitions file

   Copyright (c) 2026, Ulli (open-simh-extended); written by Claude
   This module incorporates code from SimH, Copyright (c) 2004-2008,
   Robert M Supnik, and from the VAX 8200 and 8600 simulators,
   Copyright (c) 2011-2019, Matt Burke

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

   19-Dec-2026  Ulli    SET CPU PRIMARY (cpu_primary, cpu_phys, cpu_ctx_of)
   18-Dec-2026  Ulli    MOD_8810 (Polarstar, 1 CPU); Nautilus/Polarstar
                        names in the comments
   18-Dec-2026  Ulli    VAX 8820-8840: models, SID type 17, KA_NUM 4,
                        six VAXBIs, NICTRL<2>
   17-Dec-2026  Ulli    First version (phases 2 and 3 of docs/VAX8800_plan.md):
                        the CPU's IPRs, SID, console interface, interval
                        timer, memory controller and NMI errors

   This file covers the VAX 8800 family ("Nautilus"): VAX 8500, 8550, 8700
   and 8800 (DEC: EK-KA881/882/883-TD-PRE, VAX 8800 System Technical
   Description, Jul 86).

   System memory map (Vol. 1 I-3-9, II-1-19..22)

        0000 0000 - 1FFF FFFF           main memory (512 MB address space)
        2000 0000 - 21FF FFFF           NBI 0, VAXBI 0 (node space, windows)
        2200 0000 - 23FF FFFF           NBI 0, VAXBI 1
        2400 0000 - 25FF FFFF           NBI 1, VAXBI 0
        2600 0000 - 27FF FFFF           NBI 1, VAXBI 1
        2x08 0000 - 2x08 001F           NBIA registers (x = 0: NBI 0, 4: NBI 1)
        2800 0000 - 3DFF FFFF           reserved
        3E00 0000 - 3E00 001B           memory controller CSR0-CSR6
        3E00 001C - 3FFF FFFF           reserved

   An address that no NMI device answers gives an NMI "no access - no
   response" timeout: a read ends in a machine check, a write in an NMI
   fault interrupt (IPL 1C, SCB 5C), both with NMIFSR and NMIEAR loaded.
*/

#ifndef FULL_VAX
#define FULL_VAX        1
#endif

#ifndef _VAX_8800_DEFS_H_
#define _VAX_8800_DEFS_H_       1

/* SID (Vol. 2 VII-1-14): <31:24> CPU type 6, <23> 1 = left CPU, 0 = right,
   <22:16> hardware revision, <15:0> system serial number */

#define VAX8800_SID     (6 << 24)                       /* system ID: 8NN */
#define VAX8840_SID     (0x11 << 24)                    /* VAX 8810-8840: type 17 */
#define SID_V_CPUN      22                              /* 8810-8840: CPU number */
                                                        /* <23:22> (VMS V5.5
                                                           SYSLOA8PS) */
#define SID_V_REV8840   16                              /* 8810-8840 revision: */
#define SID_M_REV8840   0x3F                            /* <21:16> (decided by
                                                           Claude, for review: VMS
                                                           compares <21:15> of the
                                                           CPUs) */
#define SID_LEFT        (1u << 23)                      /* left CPU */
#define SID_V_REV       16                              /* hardware revision */
#define SID_M_REV       0x7F
#define SID_DEF_REV     3                               /* default revision */
#define SID_DEF_SN      1234                            /* default serial number */
#define CON_HLTPIN      0x0200                          /* external CPU halt */
#define CON_HLTINS      0x0600                          /* HALT instruction */

/* System models (SET CPU MODEL=): the first generation, code name
   Nautilus (SID type 6, PRO console): 8500, 8550, 8700, 8800 (renamed
   8810N and 8820N when the second generation came out); the second
   generation, Polarstar (SID type 17, MicroVAX II console): 8810, 8820,
   8830, 8840 with 1 to 4 CPUs */

#define MOD_8800        0                               /* 2 CPUs, big cabinet */
#define MOD_8700        1                               /* 1 CPU, big cabinet */
#define MOD_8550        2                               /* 1 CPU, small cabinet */
#define MOD_8500        3                               /* 8550, slow version */
#define MOD_8820        4                               /* VAX 8820: 2 CPUs */
#define MOD_8830        5                               /* VAX 8830: 3 CPUs */
#define MOD_8840        6                               /* VAX 8840: 4 CPUs */
#define MOD_8810        7                               /* VAX 8810: 1 CPU */
#define MOD_IS_8840(m)  ((m) >= MOD_8820)               /* Polarstar: 8810-8840; the */
                                                        /* Nautilus models (8500-8800)
                                                           are below MOD_8820 */
extern int32 sys_model;
int32 cpu_primary (void);                               /* the primary's CPU number */

/* Machine check (Vol. 1 I-4-17): codes are this simulator's micro-PC
   values (the real micro-PC is not documented) */

#define MCHK_NMI_RD     0x01                            /* NMI read timeout */
#define MCHK_NMI_IFT    0x02                            /* NMI timeout, istream */

/* Interrupts (Vol. 1 table 3-4) */

#define IPL_HMAX        0x17                            /* highest hwre level */
#define IPL_HMIN        0x14                            /* lowest hwre level */
#define IPL_HLVL        (IPL_HMAX - IPL_HMIN + 1)       /* # hardware levels */
#define IPL_SMAX        0xF                             /* highest swre level */

#define IPL_NMIFLT      0x1C                            /* NMI fault */
#define IPL_CLKINT      0x16                            /* interval timer */
#define IPL_MCTLINT     0x15                            /* memory (NMI BR5) */
#define IPL_TTINT       0x14                            /* console terminal */
#define IPL_INOPINT     0x14                            /* other processor */

#define SCB_NMIFLT      0x5C                            /* NMI fault */
#define SCB_INOP        0x80                            /* interrupt other processor */
#define SCB_MCTL        0x148                           /* memory (NMI) */
#define SCB_NBI0        0x120                           /* NBI 0 local */
#define SCB_NBI1        0x130                           /* NBI 1 local */

/* Nexus constants: a VAXBI node is nexus BI * 16 + node (vax_bi.h), for
   up to two NBIs with two VAXBIs each on the 8800 family, three on the
   8810-8840 (HW User's Guide table 3-8): VAXBI 0 = NBI 0 BI 0 (2000 0000),
   1 = NBI 0 BI 1 (2200 0000), 2 = NBI 1 BI 0 (2400 0000), 3 = NBI 1 BI 1
   (2600 0000) (Vol. 1 I-3-9), 4 = NBI 2 BI 0 (2800 0000), 5 = NBI 2 BI 1
   (2A00 0000).  nexus_req: one 32-bit word per NBI and level */

#define BI_NUM          6                               /* VAXBIs */
#define NEXUS_NUM       (16 * BI_NUM)                   /* number of nexus */
#define KA_NUM          4                               /* CPUs: 0 the primary (8800: */
                                                        /* left), 1 the 8800's right
                                                           CPU or CPU 1 of an
                                                           8810-8840, 2-3 CPUs of an
                                                           8830/8840 */
                                                        /* 1 the secondary (right, 8800) */
#define MCTL_NUM        1                               /* memory controllers */
#define MBA_NUM         2                               /* number of MBA's */
#define NEXUS_HLVL      (IPL_HMAX - IPL_HMIN + 1)
#define SCB_NEXUS       0x100                           /* nexus intr base */

/* Machine specific IPRs (Vol. 2 VI-1-13, VII-1-12; Vol. 1 I-4-19..22) */

#define MT_MCSTS        0x26                            /* machine check status */
#define MT_NICTRL       0x80                            /* NMI interrupt control */
#define MT_INOP         0x81                            /* interrupt other processor */
#define MT_NMIFSR       0x82                            /* NMI fault summary */
#define MT_NMISILO      0x83                            /* NMI silo */
#define MT_NMIEAR       0x84                            /* NMI error address */
#define MT_COR          0x85                            /* cache on */
#define MT_REVR1        0x86                            /* revision register 1 */
#define MT_REVR2        0x87                            /* revision register 2 */
#define MT_NMICLR       0x88                            /* clear NMI fault status (not
                                                           in the TDs: written by the
                                                           console's VMB after a
                                                           memory-test machine check
                                                           and by NetBSD's ka88.c
                                                           after an NMI fault, which
                                                           cites the 8800 System
                                                           Maintenance Guide 7.9) */
#define MT_MAX          0x88                            /* last valid IPR */

/* NICTRL (write only): interrupts the CPU takes from the NMI */

#define NICTRL_NBI0     0x80                            /* NMI device 0 (NBI 0) */
#define NICTRL_NBI1     0x40                            /* NMI device 1 (NBI 1) */
#define NICTRL_MEM      0x20                            /* memory, NMI fault */
#define NICTRL_NBI2     0x04                            /* 8810-8840: NBI 2 (VMS */
                                                        /* V5.5 writes E4 on an
                                                           8840, E0 on an 8800;
                                                           decided by Claude, for
                                                           review) */
#define NICTRL_WR       (NICTRL_NBI0 | NICTRL_NBI1 | NICTRL_MEM | NICTRL_NBI2)

/* MCSTS (R/W, Vol. 2 table 1-3) */

#define MCSTS_ABT       0x1                             /* instruction aborted */
#define MCSTS_EMC       0x2                             /* mchk microcode entered */
#define MCSTS_EVMS      0x4                             /* VMS handler entered */
#define MCSTS_RW        0x7

/* NMIFSR (Vol. 1 figure 4-10) */

#define NMIFSR_FAULT    0x10000000                      /* NMI fault */
#define NMIFSR_V_BUF    26                              /* buffer ID */
#define  NMIFSR_BUF_WR  1                               /* write timeout */
#define  NMIFSR_BUF_RD  2                               /* read timeout */
#define  NMIFSR_BUF_IB  3                               /* PIBA timeout */
#define NMIFSR_ADPE     0x02000000                      /* address/data parity */
#define NMIFSR_CPE      0x01000000                      /* control parity */
#define NMIFSR_RSE      0x00100000                      /* read sequence error */
#define NMIFSR_XMT      0x00080000                      /* transmit */
#define NMIFSR_V_TMO    16                              /* timeout code */
#define  NMIFSR_TMO_NRSP 4                              /* no access - no response */

/* NMI devices answering on behalf of the simulator (vax8800_sysdev.c) */

void nmi_timeout (uint32 pa, int32 buf);                /* no response at pa */
extern int32 nmi_fault_int;                             /* NMI fault request */
extern int32 cpu_nictrl[];                              /* NICTRL, per CPU */

/* Memory controller (vax8800_mem.c) */

#define MCTLBASE        0x3E000000                      /* CSR0-6 */
#define MCTLSIZE        0x20
#define ADDR_IS_MCTL(x) ((((uint32) (x)) - MCTLBASE) < MCTLSIZE)
int32 mctl_rd (uint32 pa);
void mctl_wr (uint32 pa, int32 val, int32 lnt);
extern int32 mctl_int;                                  /* memory interrupt */

/* Console (vax8800_stddev.c) */

int32 con_config_word (void);                           /* F0D answer */

/* Configuration word bits (docs/VAX8800_console_design.md section 7) */

#define CONF_CPU0       0x01                            /* CPU with SID<23> = 0 */
#define CONF_CPU1       0x02                            /* CPU with SID<23> = 1 */
#define CONF_2ND_ENA    0x04                            /* secondary enabled */
#define CONF_SINGLE     0x08                            /* single CPU */
#define CONF_LEFTPRIM   0x40                            /* left CPU is primary */
#define CONF_B7         0x80                            /* see con_config_word */
#define CONF_V_PRIM8840 6                               /* 8810-8840: <3:0> CPUs */
                                                        /* available, <7:6> the
                                                           primary's CPU number
                                                           (VMS V5.5 SYSLOA8PS) */
int32 cpu_count (void);                                 /* the model's CPUs */
void cpu_boot_cpu (int32 n);                            /* console starts the CPU */
                                                        /* of simulator context n */
int32 cpu_phys (int32 c);                               /* CPU number of context c */
int32 cpu_ctx_of (int32 p);                             /* context of CPU number p */

/* CPU numbers and simulator contexts (SET CPU PRIMARY, vax8800_sysdev.c):
   the simulator's CPU context 0 (cur_cpu 0: the context that runs SCP's
   clock, the console terminal and the boot) is always the primary.  The
   CPU number a context has for the software (Polarstar: SID<23:22>, the
   configuration word's CPU bits and primary field, START/CPU n, the
   interprocessor interrupt mask; Nautilus: SID<23>, 1 = left CPU) is
   cpu_phys (c): context 0 has the primary's number cpu_primary (), contexts
   1, 2, ... the other numbers in increasing order.  cpu_ctx_of () is the
   inverse.  With the default primary (Polarstar CPU 0, 8800 the left CPU,
   SID<23> = 1) context and CPU number are the same on Polarstar, and the
   8800's context 1 is its right CPU, as before */

/* Machine specific reserved operand tests (all NOPs, as on the 8200) */

#define ML_PA_TEST(r)
#define ML_LR_TEST(r)
#define ML_SBR_TEST(r)
#define ML_PXBR_TEST(r)
#define LP_AST_TEST(r)
#define LP_MBZ84_TEST(r)
#define LP_MBZ92_TEST(r)
#define MT_AST_TEST(r)  r = (r) & 07; \
                        if ((r) > AST_MAX) RSVD_OPND_FAULT(MT_AST_TEST)

/* CPU */

#define CPU_MODEL_MODIFIERS                                                                     \
                        { MTAB_XTD|MTAB_VDV, 0, "MODEL", "MODEL={8800|8820N|8700|8810N|8550|8500|8810|8820|8830|8840}",         \
                              &cpu_set_model, &cpu_show_model, NULL, "Set/Display processor model" }, \
                        { MTAB_XTD|MTAB_VDV, 0, "PRIMARY", "PRIMARY={n|LEFT|RIGHT}",            \
                              &cpu_set_primary, &cpu_show_primary, NULL, "Set/Display the primary CPU (8810-8840: 0-3; 8800: LEFT or RIGHT)" }, \
                        { MTAB_XTD|MTAB_VDV, 0, "SERIAL", "SERIAL=n",                           \
                              &cpu_set_serial, &cpu_show_serial, NULL, "Set/Display the system serial number (SID<15:0>)" }, \
                        { MTAB_XTD|MTAB_VDV|MTAB_NC, 0, "VMB", "VMB={file|BUILTIN}",            \
                              &cpu_set_vmb, &cpu_show_vmb, NULL, "Set/Display the VMB used by BOOT" },
extern t_stat cpu_set_primary (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
extern t_stat cpu_show_primary (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
extern t_stat cpu_set_serial (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
extern t_stat cpu_show_serial (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
extern t_stat cpu_set_vmb (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
extern t_stat cpu_show_vmb (FILE *st, UNIT *uptr, int32 val, CONST void *desc);

/* Memory: MS88 arrays of 4 MB (MAR4) on one memory controller; the
   address space allows 512 MB */

#define MAXMEMWIDTH     25                              /* 32 MB: 8 arrays */
#define MAXMEMSIZE      (1 << MAXMEMWIDTH)
#define MAXMEMWIDTH_X   29                              /* max mem, extended */
#define MAXMEMSIZE_X    (1 << MAXMEMWIDTH_X)
#define INITMEMSIZE     (1 << 25)                       /* initial memory size */
#define MEMSIZE         (cpu_unit.capac)
#define ADDR_IS_MEM(x)  (((uint32) (x)) < MEMSIZE)
#define MEM_MODIFIERS   { UNIT_MSIZE, (1u << 23), NULL,  "8M", &cpu_set_size, NULL, NULL, "Set Memory to 8M bytes" },                   \
                        { UNIT_MSIZE, (1u << 24), NULL, "16M", &cpu_set_size, NULL, NULL, "Set Memory to 16M bytes" },                  \
                        { UNIT_MSIZE, (1u << 25), NULL, "32M", &cpu_set_size, NULL, NULL, "Set Memory to 32M bytes" },                  \
                        { UNIT_MSIZE, (1u << 26), NULL, "64M", &cpu_set_size, NULL, NULL, "Set Memory to 64M bytes" },                  \
                        { UNIT_MSIZE, (1u << 27), NULL, "128M", &cpu_set_size, NULL, NULL, "Set Memory to 128M bytes" },                \
                        { UNIT_MSIZE, (1u << 28), NULL, "256M", &cpu_set_size, NULL, NULL, "Set Memory to 256M bytes" },                \
                        { UNIT_MSIZE, (1u << 29), NULL, "512M", &cpu_set_size, NULL, NULL, "Set Memory to 512M bytes" },                \
                        { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "MEMORY", NULL, NULL, &cpu_show_memory, NULL, "Display memory configuration" }
extern t_stat cpu_show_memory (FILE* st, UNIT* uptr, int32 val, CONST void* desc);

/* Node window space of VAXBI 0: as on the VAX 8200, 40000 (hex) bytes per
   node from 2040 0000 (Vol. 1 I-3, the NBI's address map) */

#define WINAWIDTH       18                              /* VAXBI node window width */
#define WINSIZE         (1u << WINAWIDTH)               /* VAXBI node window length */
#define WINBASE         0x20400000                      /* VAXBI node window base */
#define WINADDR(n)      (WINBASE + (((uint32) (n) >> 4) << 25) + \
                        (((uint32) (n) & 0xF) << WINAWIDTH)) /* nexus -> window addr */

/* Unibus I/O registers: the DWBUA (vax820_uba.c) and the KLESI-B
   (vax820_klesib.c), as on the VAX 8200 (vax820_defs.h) */

#define UBADDRWIDTH     18                              /* Unibus addr width */
#define UBADDRSIZE      (1u << UBADDRWIDTH)             /* Unibus addr length */
#define UBADDRMASK      (UBADDRSIZE - 1)                /* Unibus addr mask */
#define IOPAGEAWIDTH    13                              /* IO addr width */
#define IOPAGESIZE      (1u << IOPAGEAWIDTH)            /* IO page length */
#define IOPAGEMASK      (IOPAGESIZE - 1)                /* IO addr mask */
#define UBADDRBASE      WINADDR(0)                      /* Unibus addr base (canonical) */
#define IOPAGEBASE      (UBADDRBASE + 0x3E000)          /* IO page base */
extern uint32 uba_win_ena;                              /* DWBUA window enabled */
extern uint32 uba_winbase;                              /* DWBUA window (its node's) */
extern uint32 kb_winbase;                               /* KLESI-B window, 0 = none */
#define ADDR_IS_KB(x)   ((kb_winbase != 0) && \
                        ((((uint32) (x)) - kb_winbase) < UBADDRSIZE))
#define ADDR_IS_IO(x)   (((uba_win_ena != 0) && \
                        ((((uint32) (x)) - uba_winbase) < UBADDRSIZE)) || \
                        ADDR_IS_KB (x))
#define ADDR_IS_IOP(x)  (((uint32) (x)) >= IOPAGEBASE)

/* VAXBI configuration helpers the BI devices use (vax_bi.c, vax820_uba.c,
   vax8800_nbi.c) */

extern int32 uba_node (void);                           /* the DWBUA's node */
#define TR_UBA_DEF      1                               /* DWBUA's default node: 0 is */
                                                        /* the NBIB's; the DWBUA wants
                                                           a high arbitration priority
                                                           (low node number), as on
                                                           the VAX 8200 (decided by
                                                           Claude, for review) */
extern int32 ka_node (int32 cpu);                       /* the node that takes the */
                                                        /* BI interrupts: the NBIB */

/* Nexus register space: everything that is not memory goes to ReadReg;
   the node space of VAXBI 0 (NBI 0) starts at REGBASE, 2000 (hex) bytes
   per node, as on the VAX 8200 (vax_bi.c) */

#define REGBASE         0x20000000
#define ADDR_IS_REG(x)  (((uint32) (x)) >= REGBASE)
#define REG_V_NEXUS     13                              /* node number */
#define REG_M_NEXUS     0xF
#define BI_NODESPACE    (16 << REG_V_NEXUS)             /* node space of one BI */
#define BI_V_BI         25                              /* VAXBI number <27:25> */
#define NEXUS_GETNEX(x) (((((uint32) (x) >> BI_V_BI) & 7) << 4) | \
                        (((uint32) (x) >> REG_V_NEXUS) & REG_M_NEXUS))
#define ADDR_IS_BINODE(x) ((((uint32) (x) - REGBASE) < 0x0C000000) && \
                        ((((uint32) (x)) & 0x01FFFFFF) < BI_NODESPACE))
                                                        /* in a VAXBI's node space */
#define NEXUS_NODEADDR(x) (REGBASE + (((uint32) (x) >> 4) << BI_V_BI) + \
                        (((uint32) (x) & 0xF) << REG_V_NEXUS))
#define REG_V_OFS       2                               /* register number */
#define REG_M_OFS       0x7FF
#define NEXUS_GETOFS(x) (((x) >> REG_V_OFS) & REG_M_OFS)

/* NBI (vax8800_nbi.c) */

t_bool nbi_is_nbia (uint32 pa);
int32 nbia_rd (uint32 pa);
void nbia_wr (uint32 pa, int32 val, int32 lnt);
int32 nbi_int_levels (void);                            /* BR levels requesting */
int32 nbi_vector (int32 l);                             /* IDENT at BR(l + 4) */
void nbi_bi_noack (uint32 pa, t_bool wr);               /* no BI node answered */
t_bool nbi_bi_there (uint32 pa);                        /* the address's VAXBI is there */
t_stat nbi_build_tab (void);                            /* NBIBs of VAXBI 1-3 */

/* Other address spaces */

#define ADDR_IS_ROM(x)  (0)
#define ADDR_IS_CDG(x)  (0)
#define ADDR_IS_NVR(x)  (0)

/* Unibus I/O modes */

#define READ            0                               /* PDP-11 compatibility */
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

#define DZ_MUXES        4                               /* max # of DZV muxes */
#define VH_MUXES        4                               /* max # of DHU muxes */
#define DLX_LINES       16                              /* max # of KL11/DL11's */
#define DCX_LINES       16                              /* max # of DC11's */
#define DUP_LINES       8                               /* max # of DUP11's */
#define MT_MAXFR        (1 << 16)                       /* magtape max rec */

#define DEV_V_UBUS      (DEV_V_UF + 0)                  /* Unibus */
#define DEV_V_MBUS      (DEV_V_UF + 1)                  /* Massbus */
#define DEV_V_NEXUS     (DEV_V_UF + 2)                  /* Nexus */
#define DEV_V_FFUF      (DEV_V_UF + 3)                  /* first free flag */
#define DEV_UBUS        (1u << DEV_V_UBUS)
#define DEV_MBUS        (1u << DEV_V_MBUS)
#define DEV_NEXUS       (1u << DEV_V_NEXUS)
#define DEV_QBUS        (0)
#define DEV_Q18         (0)

#define UNIBUS          TRUE                            /* Unibus only */

#define DEV_RDX         16                              /* default device radix */

/* Device information block 

   For Massbus devices,
        ba      =       Massbus number
        lnt     =       Massbus ctrl type
        ack[0]  =       abort routine

   For Nexus devices,
        ba      =       Nexus number
        lnt     =       number of consecutive nexi */

#define VEC_DEVMAX      8                               /* max device vec (DMF32 has 8) */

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
                                                        /* Only need to be populated */
                                                        /* when numunits != num devices */
    int32               numc;                           /* Number of controllers */
                                                        /* this field handles devices */
                                                        /* where multiple instances are */
                                                        /* simulated through a single */
                                                        /* DEVICE structure (e.g., DZ, VH, DL, DC). */
                                                        /* Populated by auto-configure */
    DEVICE              *dptr;                          /* back pointer to related device */
                                                        /* Populated by auto-configure */
    } DIB;

/* Unibus I/O page layout - XUB,RQB,RQC,RQD float based on number of DZ's
   Massbus devices (RP, TU) do not appear in the Unibus IO page */

#define IOBA_AUTO       (0)                             /* Assigned by Auto Configure */

/* Interrupt assignments; within each level, priority is right to left */

#define INT_V_DTA       0                               /* BR6 */
#define INT_V_CR        1

#define INT_V_DZRX      0                               /* BR5 */
#define INT_V_DZTX      1
#define INT_V_HK        2
#define INT_V_RL        3
#define INT_V_RQ        4
#define INT_V_TQ        5
#define INT_V_TS        6
#define INT_V_RY        7
#define INT_V_XU        8
#define INT_V_DMCRX     9
#define INT_V_DMCTX     10
#define INT_V_DUPRX     11
#define INT_V_DUPTX     12
#define INT_V_RK        13
#define INT_V_CH        14
#define INT_V_UW        15

#define INT_V_LPT       0                               /* BR4 */
#define INT_V_PTR       1
#define INT_V_PTP       2
//#define XXXXXXXX        3                             /* Former CR */
#define INT_V_VHRX      4
#define INT_V_VHTX      5
#define INT_V_TDRX      6
#define INT_V_TDTX      7

#define INT_DTA         (1u << INT_V_DTA)
#define INT_CR          (1u << INT_V_CR)
#define INT_DZRX        (1u << INT_V_DZRX)
#define INT_DZTX        (1u << INT_V_DZTX)
#define INT_HK          (1u << INT_V_HK)
#define INT_RL          (1u << INT_V_RL)
#define INT_RQ          (1u << INT_V_RQ)
#define INT_TQ          (1u << INT_V_TQ)
#define INT_TS          (1u << INT_V_TS)
#define INT_RY          (1u << INT_V_RY)
#define INT_XU          (1u << INT_V_XU)
#define INT_LPT         (1u << INT_V_LPT)
#define INT_VHRX        (1u << INT_V_VHRX)
#define INT_VHTX        (1u << INT_V_VHTX)
#define INT_PTR         (1u << INT_V_PTR)
#define INT_PTP         (1u << INT_V_PTP)
#define INT_DMCRX       (1u << INT_V_DMCRX)
#define INT_DMCTX       (1u << INT_V_DMCTX)
#define INT_DUPRX       (1u << INT_V_DUPRX)
#define INT_DUPTX       (1u << INT_V_DUPTX)
#define INT_RK          (1u << INT_V_RK)
#define INT_TDRX        (1u << INT_V_TDRX)
#define INT_TDTX        (1u << INT_V_TDTX)
#define INT_CH          (1u << INT_V_CH)
#define INT_UW          (1u << INT_V_UW)

#define IPL_DTA         (0x16 - IPL_HMIN)
#define IPL_CR          (0x16 - IPL_HMIN)
#define IPL_DZRX        (0x15 - IPL_HMIN)
#define IPL_DZTX        (0x15 - IPL_HMIN)
/* DMF32: eight vectors at BR5, bits 24-31 (sync rx/tx, parallel A/B,
   async rx/tx, line printer, unused) */
#define INT_V_DMFSRX    24
#define INT_V_DMFSTX    25
#define INT_V_DMFDRA    26
#define INT_V_DMFDRB    27
#define INT_V_DMFARX    28
#define INT_V_DMFATX    29
#define INT_V_DMFLP     30
#define INT_V_DMFUN     31
#define INT_DMFSRX      (1u << INT_V_DMFSRX)
#define INT_DMFSTX      (1u << INT_V_DMFSTX)
#define INT_DMFDRA      (1u << INT_V_DMFDRA)
#define INT_DMFDRB      (1u << INT_V_DMFDRB)
#define INT_DMFARX      (1u << INT_V_DMFARX)
#define INT_DMFATX      (1u << INT_V_DMFATX)
#define INT_DMFLP       (1u << INT_V_DMFLP)
#define INT_DMFUN       (1u << INT_V_DMFUN)
#define IPL_DMFSRX      (0x15 - IPL_HMIN)
#define IPL_DMFSTX      (0x15 - IPL_HMIN)
#define IPL_DMFDRA      (0x15 - IPL_HMIN)
#define IPL_DMFDRB      (0x15 - IPL_HMIN)
#define IPL_DMFARX      (0x15 - IPL_HMIN)
#define IPL_DMFATX      (0x15 - IPL_HMIN)
#define IPL_DMFLP       (0x15 - IPL_HMIN)
#define IPL_DMFUN       (0x15 - IPL_HMIN)
#define IPL_HK          (0x15 - IPL_HMIN)
#define IPL_RL          (0x15 - IPL_HMIN)
#define IPL_RQ          (0x15 - IPL_HMIN)
#define IPL_TQ          (0x15 - IPL_HMIN)
#define IPL_TS          (0x15 - IPL_HMIN)
#define IPL_RY          (0x15 - IPL_HMIN)
#define IPL_XU          (0x15 - IPL_HMIN)
#define IPL_CH          (0x15 - IPL_HMIN)
#define IPL_LPT         (0x14 - IPL_HMIN)
#define IPL_PTR         (0x14 - IPL_HMIN)
#define IPL_PTP         (0x14 - IPL_HMIN)
#define IPL_VHRX        (0x14 - IPL_HMIN)
#define IPL_VHTX        (0x14 - IPL_HMIN)
#define IPL_DMCRX       (0x15 - IPL_HMIN)
#define IPL_DMCTX       (0x15 - IPL_HMIN)
#define IPL_DUPRX       (0x15 - IPL_HMIN)
#define IPL_DUPTX       (0x15 - IPL_HMIN)
#define IPL_RK          (0x15 - IPL_HMIN)
#define IPL_TDRX        (0x14 - IPL_HMIN)
#define IPL_TDTX        (0x14 - IPL_HMIN)
#define IPL_UW          (0x15 - IPL_HMIN)

/* Device vectors */

#define VEC_AUTO        (0)                             /* Assigned by Auto Configure */
#define VEC_FLOAT       (0)                             /* Assigned by Auto Configure */

#define VEC_QBUS        0
#define VEC_Q           0000

/* Interrupt macros */

#define IVCL(dv)        ((IPL_##dv * 32) + INT_V_##dv)
#define NVCL(dv)        ((IPL_##dv * 32) + TR_##dv)
#define IREQ(dv)        int_req[IPL_##dv]
#define SET_INT(dv)     int_req[IPL_##dv] = int_req[IPL_##dv] | (INT_##dv)
#define CLR_INT(dv)     int_req[IPL_##dv] = int_req[IPL_##dv] & ~(INT_##dv)
#define IORETURN(f,v)   ((f)? (v): SCPE_OK)             /* cond error return */

/* Boot definitions */

#define BOOT_MB         0                               /* device codes */
#define BOOT_HK         1                               /* for VMB */
#define BOOT_RL         2
#define BOOT_UDA        17
#define BOOT_BDA        33                              /* KDB50 (BTD$K_BDA) */
#define BOOT_CS         64

/* Function prototypes for I/O */

int32 Map_ReadB (uint32 ba, int32 bc, uint8 *buf);
int32 Map_ReadW (uint32 ba, int32 bc, uint16 *buf);
int32 Map_WriteB (uint32 ba, int32 bc, const uint8 *buf);
int32 Map_WriteW (uint32 ba, int32 bc, const uint16 *buf);

int32 mba_rdbufW (uint32 mbus, int32 bc, uint16 *buf);
int32 mba_wrbufW (uint32 mbus, int32 bc, const uint16 *buf);
int32 mba_chbufW (uint32 mbus, int32 bc, uint16 *buf);
int32 mba_get_bc (uint32 mbus);
void mba_upd_ata (uint32 mbus, uint32 val);
void mba_set_exc (uint32 mbus);
void mba_set_don (uint32 mbus);
void mba_set_enbdis (DEVICE *dptr);
t_stat mba_show_num (FILE *st, UNIT *uptr, int32 val, CONST void *desc);

t_stat show_nexus (FILE *st, UNIT *uptr, int32 val, CONST void *desc);

/* Function prototypes for system-specific unaligned support
   the 8800 like the 8200: unaligned like aligned */

#define ReadIOU(p,l)        ReadIO (p,l)
#define ReadRegU(p,l)       ReadReg (p,l)
#define WriteIOU(p,v,l)     WriteIO (p, v, l)
#define WriteRegU(p,v,l)    WriteReg (p, v, l)

/* The state of a processor that is not running (vax_cpu.c, cpu_mp_switch) */

typedef struct {
    int32       R[16];                                  /* general registers */
    int32       STK[5];                                 /* stack pointers */
    int32       PSL;                                    /* PSL, with the cc's */
    int32       SCBB, PCBB;
    int32       P0BR, P0LR, P1BR, P1LR, SBR, SLR;
    int32       SISR, ASTLVL, mapen, pme;
    int32       trpirq, hlt_pin, mem_err, crd_err;
    int32       p1, p2, mxpr_cc_vc, badabo;
    int32       mchk_va, mchk_ref;
    } CPU_CTX;

extern int32 cur_cpu;                                   /* running processor */

#include "pdp11_io_lib.h"

/* Function prototypes for virtual and physical memory interface (inlined) */

#include "vax_bi.h"                                     /* VAXBI: BIIC, nexus */
#include "vax_mmu.h"

#endif
