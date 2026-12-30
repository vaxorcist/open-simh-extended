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

   23-Dec-2026  Ulli    cpu_int_rp: the CPUs' own interrupt requests through
                        a pointer (shared by the CPU processes, MP=PROCESSES)
   23-Dec-2026  Ulli    ex_int_levels, ex_vector, ex_build_tab (DEMNA)
   22-Dec-2026  Ulli    BOOT_KDM70, kdm_int_levels, kdm_vector, kdm_build_tab
   22-Dec-2026  Ulli    VAX 6500/6600: sys_ka65a, sys_ka66a, SYS_XMI2, MS65A
                        memory up to 512 MB, MT_MAX for the NVAX, their ROM
                        and EEPROM addresses
   22-Dec-2026  Ulli    FV64A vector processors (VAX 6400): VAX_VEC, VEC_NUM,
                        VEC_PRESENT, ACCS_VECTOR, sys_nvec, SET CPU VECTOR,
                        mem_slots (ncpu, nvec), ka_proc_node
                        (docs/VAX6000_vector_design.md)
   22-Dec-2026  Ulli    VAX 6350/6360 and 6450/6460: KA_NUM 6, KA_NUM_62A 4,
                        SET CPU nnM through ka_set_size (memory slots)
                        (EK-624EA-MG-001: up to six KA62Bs or KA64As)
   22-Dec-2026  Ulli    VAX 6410-6440 (phase 8): sys_ka64a, MT_MAX and SSCSIZE
                        for the KA64A
   22-Dec-2026  Ulli    VAX 6310-6340 (phase 8): sys_ka62b, MODEL string
   22-Dec-2026  Ulli    VAXBI and Unibus options (phase 6): DMF32 interrupts
   22-Dec-2026  Ulli    VAX 6220-6240 (phase 5): MOD_6220-6240, KA_NCPU,
                        CPU_CTX, cpu_int_req per CPU, STD_CLK_TICK
   22-Dec-2026  Ulli    VAXBI through the DWMBA (phase 3): nexus, node and
                        window addresses, the BI and Unibus devices'
                        definitions; the CPU's own interrupt requests apart
                        from the Unibus ones (cpu_int_req)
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
#define MT_MAX          (sys_ka66a? 0x01FFFFFF: (sys_ka64a? 0x9F: 63)) /* last */
                                                        /* valid IPR (KA64A: to the */
                                                        /* vector IPRs, 9F; KA66A: the */
                                                        /* NVAX's cache tag IPRs, */
                                                        /* 0100 0000-01FF FFFF, */
                                                        /* EK-660EA-TM-001 2.7.1) */

/* Memory system error register, cache disable register (CVAX) */

#define MSER_HM         0x80                            /* hit/miss */
#define CADR_RW         0xF3
#define CADR_MBO        0x0C

/* System models (SET CPU MODEL=): the last digit is the number of CPUs
   (decision D-5); 62n0 has KA62As (n 1-4), 63n0 KA62Bs (sys_ka62b) and
   64n0 KA64As (sys_ka64a), n 1-6 */

#define MOD_6210        0                               /* one KA62A */
#define MOD_6220        1                               /* two */
#define MOD_6230        2                               /* three */
#define MOD_6240        3                               /* four */
#define MOD_6x50        4                               /* five (KA62B, KA64A) */
#define MOD_6x60        5                               /* six (KA62B, KA64A) */
#define KA_NCPU         (sys_model + 1)                 /* CPUs of the model */
extern int32 sys_model;
extern int32 sys_ka62b;                                 /* 1: VAX 6300, KA62B CPUs */
extern int32 sys_ka64a;
extern int32 sys_ka65a;                                 /* 1: VAX 6500, KA65A CPUs */
extern int32 sys_ka66a;                                 /* 1: VAX 6600, KA66A CPUs */                                 /* 1: VAX 6400, KA64A CPUs */
extern int32 sys_nvec;                                  /* FV64A vector processors */
extern void ka64_eep_init (void);
extern t_bool ka_proc_node (int32 node, int32 ncpu, int32 nvec); /* CPU or FV64A */

/* CPUs: up to 4 KA62As on a VAX 6200 (decision D-10, EK-620AA-TM-001
   figure 1-6); up to 6 KA62Bs (VAX 6350, 6360) or KA64As (VAX 6450, 6460):
   EK-624EA-MG-001 1.2, 3.2 and table 6-2.  CPU c is XMI node c + 1. */

#define KA_NUM          6                               /* CPU contexts */
#define KA_NUM_62A      4                               /* most KA62As */

/* Vector processors: an FV64A beside a KA64A (EK-640EB-TM-002 chapter 4;
   vax_vector.c).  Vector instructions are reserved instructions unless the
   running CPU has one and its ACCS<0> is set (VMS clears it to stop vector
   use, and its vector instruction emulator works on the reserved
   instruction faults). */

#define VAX_VEC         1                               /* vector instructions */
#define VEC_NUM         KA_NUM                          /* one per CPU at most */
#define ACCS_VECTOR     0x00000001                      /* ACCS<0>: vector present */
extern t_bool vec_ok (void);
#define VEC_PRESENT     vec_ok ()

/* Memory: MS62A modules of 32 MB, up to 8 (256 MB, figure 1-6); on the
   XMI-2 models (VAX 6500, 6600) MS65A modules of 64 MB (MS65A-CA; a last
   32 MB one is an MS65A-BA), up to 8 (512 MB, all that 30-bit physical
   addresses reach) */

#define MS62A_SIZE      (1u << 25)                      /* 32 MB per module */
#define MS65A_SIZE      (1u << 26)                      /* 64 MB per module */
#define SYS_XMI2        (sys_ka65a || sys_ka66a)        /* XMI-2 model: MS65A */
#define MEM_MOD_SIZE    (SYS_XMI2? MS65A_SIZE: MS62A_SIZE) /* module size */
#define MEM_NUM         8                               /* memory modules */
#define MAXMEMWIDTH     29                              /* 512 MB (XMI-2) */
#define MAXMEMSIZE      (1 << MAXMEMWIDTH)
#define MAXMEMWIDTH_X   29                              /* no extended memory */
#define MAXMEMSIZE_X    (1 << MAXMEMWIDTH_X)
#define INITMEMSIZE     (1 << 26)                       /* 64 MB: two modules */
#define MEMSIZE         (cpu_unit.capac)
#define ADDR_IS_MEM(x)  (((uint32) (x)) < MEMSIZE)
#define MEM_MODIFIERS   { UNIT_MSIZE, (1u << 25), NULL,  "32M", &ka_set_size, NULL, NULL, "Set Memory to 32M bytes (one MS62A)" },       \
                        { UNIT_MSIZE, (2u << 25), NULL,  "64M", &ka_set_size, NULL, NULL, "Set Memory to 64M bytes (two MS62A)" },       \
                        { UNIT_MSIZE, (3u << 25), NULL,  "96M", &ka_set_size, NULL, NULL, "Set Memory to 96M bytes (three MS62A)" },     \
                        { UNIT_MSIZE, (4u << 25), NULL, "128M", &ka_set_size, NULL, NULL, "Set Memory to 128M bytes (four MS62A)" },     \
                        { UNIT_MSIZE, (5u << 25), NULL, "160M", &ka_set_size, NULL, NULL, "Set Memory to 160M bytes (five MS62A)" },     \
                        { UNIT_MSIZE, (6u << 25), NULL, "192M", &ka_set_size, NULL, NULL, "Set Memory to 192M bytes (six MS62A)" },      \
                        { UNIT_MSIZE, (7u << 25), NULL, "224M", &ka_set_size, NULL, NULL, "Set Memory to 224M bytes (seven MS62A)" },    \
                        { UNIT_MSIZE, (8u << 25), NULL, "256M", &ka_set_size, NULL, NULL, "Set Memory to 256M bytes (eight MS62A)" },    \
                        { UNIT_MSIZE, (5u << 26), NULL, "320M", &ka_set_size, NULL, NULL, "Set Memory to 320M bytes (five MS65A, 6500/6600)" },  \
                        { UNIT_MSIZE, (6u << 26), NULL, "384M", &ka_set_size, NULL, NULL, "Set Memory to 384M bytes (six MS65A, 6500/6600)" },   \
                        { UNIT_MSIZE, (7u << 26), NULL, "448M", &ka_set_size, NULL, NULL, "Set Memory to 448M bytes (seven MS65A, 6500/6600)" }, \
                        { UNIT_MSIZE, (8u << 26), NULL, "512M", &ka_set_size, NULL, NULL, "Set Memory to 512M bytes (eight MS65A, 6500/6600)" }, \
                        { MTAB_XTD|MTAB_VDV|MTAB_NMO, 0, "MEMORY", NULL, NULL, &cpu_show_memory, NULL, "Display memory configuration" }
extern t_stat cpu_show_memory (FILE* st, UNIT* uptr, int32 val, CONST void* desc);
extern t_stat ka_set_size (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
extern t_stat cpu_set_size (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
extern int32 mem_slots (int32 ncpu, int32 nvec);        /* MS62A slots beside the */
                                                        /* processors */
#define CPU_VMB_OPTION                                  /* SET CPU VMB= (vax_defs.h) */
#define CPU_MODEL_MODIFIERS { MTAB_XTD|MTAB_VDV, 0, "MODEL", "MODEL={62n0|63n0|64n0|65n0|66n0}",               \
                              &cpu_set_model, &cpu_show_model, NULL, "Set/Display processor model" }, \
                            CPU_VMB_MODIFIER                                                        \
                            { MTAB_XTD|MTAB_VDV, 0, "SERIAL", "SERIAL=n",                           \
                              &cpu_set_serial, &cpu_show_serial, NULL, "Set/Display the system serial number (CCA)" }, \
                            { MTAB_XTD|MTAB_VDV, 0, "VECTOR", "VECTOR={0|1|2}",                     \
                              &cpu_set_vector, &cpu_show_vector, NULL, "Set/Display the FV64A vector processors (VAX 6400)" },
extern t_stat cpu_set_vector (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
extern t_stat cpu_show_vector (FILE *st, UNIT *uptr, int32 val, CONST void *desc);
extern t_stat cpu_set_serial (UNIT *uptr, int32 val, CONST char *cptr, void *desc);
extern t_stat cpu_show_serial (FILE *st, UNIT *uptr, int32 val, CONST void *desc);

/* KA62A private space (figure 3-2, table 3-9) */

#define CSR1BASE        0x20000000                      /* CSR1 */
#define ROMBASE         0x20040000                      /* console ROM */
#define ROMAWIDTH       18                              /* 256 KB */
#define ROMSIZE         (sys_ka65a? 0x60000u: (1u << ROMAWIDTH)) /* KA65A: */
                                                        /* 384 KB (EK-650EA-HR-001 */
                                                        /* table 4-3) */
#define ROMBASE2        0x200C0000                      /* the ROM, not halt protected */
#define SYSTYPE_OFS     4                               /* SYSTYPE: ROM + 4 */
#define EEPBASE_62A     0x20080000                      /* EEPROM */
#define EEPBASE         (sys_ka65a? 0x200A0000: (sys_ka66a? 0x200C0000: EEPBASE_62A))
                                                        /* (KA65A: E00A 0000, KA66A: */
                                                        /* E00C 0000) */
#define EEPAWIDTH       15                              /* 32 KB */
#define EEPSIZE         (1u << EEPAWIDTH)
#define EEPBASE2        (sys_ka65a? 0x20120000: (sys_ka66a? 0x20160000: 0x20100000))
                                                        /* the EEPROM, not */
                                                        /* halt protected */
#define SSCBASE         0x20140000                      /* SSC registers */
#define SSCSIZE         (sys_ka64a? 0x200: 0x150)       /* KA64A RSSC: timers at */
                                                        /* + 160, ICR at + 1F8 */
#define NVRBASE         0x20140400                      /* SSC battery RAM */
#define NVRAWIDTH       10                              /* 1 KB */
#define NVRSIZE         (1u << NVRAWIDTH)
#define IPIVBASE        0x21010000                      /* IP IVINTR generation */
#define WEIVBASE        0x21020000                      /* WE IVINTR generation */
#define IVSIZE          0x10000
#define PRIVEND         0x21800000                      /* end of private space */

/* XMI I/O adapter space (2-14, 5-6): 32 MB per adapter at 2000 0000 +
   XMI node * 0200 0000, for XMI nodes 1-4 and B-E.  A DWMBA passes an
   address with <28:25> cleared to its VAXBI: VAXBI node space (8 KB per
   node, 2000 0000 + node * 2000) and node windows (2040 0000 + node * 4
   0000, as on the VAX 8200; the DWBUA's Unibus).  VMB computes the same
   (docs/VAX6000_console_design.md section 6).

   VAXBIs: a BI device's "nexus" is VAXBI number * 16 + node (vax_bi.h).
   VAXBI b belongs to the DWMBA at XMI node D, E, C, B, 1, 2 for b = 0-5,
   DEC's order of the DWMBAs in the card cage (EK-620AA-MG-001 table
   5-4); VAXBI 0 is always there, another one when a BI device is on it
   (vax_bi.c) */

#define BI_NUM          6                               /* VAXBIs (DWMBAs) */
#define NEXUS_NUM       (16 * BI_NUM)                   /* number of nexus */
#define NEXUS_HLVL      (IPL_HMAX - IPL_HMIN + 1)
#define XBI_XMI_NODE(b) (((b) == 0)? 0xD: ((b) == 1)? 0xE: ((b) == 2)? 0xC: \
                        ((b) == 3)? 0xB: ((b) == 4)? 0x1: 0x2) /* VAXBI -> XMI node */
#define XBI_BI_NODE     1                               /* the DWMBA/B's VAXBI node */
#define ka_node(c)      XBI_BI_NODE                     /* VAXBI interrupts go to the */
                                                        /* DWMBA/B, which passes them */
                                                        /* to the CPUs on the XMI */
#define ADP_V_NODE      25                              /* adapter space: XMI node */
#define ADP_BASE(n)     (0x20000000u + ((uint32) (n) << ADP_V_NODE))
#define ADP_OFS         0x01FFFFFF                      /* offset in it (VAXBI <24:0>) */
#define ADDR_IS_ADP(x)  ((((uint32) (x)) >= 0x22000000) && \
                        (((((uint32) (x)) >> ADP_V_NODE) & 0xF) <= 0xE)) /* 2200 0000- */
#define ADP_GETNODE(x)  ((int32) ((((uint32) (x)) >> ADP_V_NODE) & 0xF)) /* 3DFF FFFF */
#define REG_V_NEXUS     13                              /* VAXBI node number */
#define REG_M_NEXUS     0xF
#define BI_NODESPACE    (16 << REG_V_NEXUS)             /* node space of one BI */
#define REG_V_OFS       2                               /* register number */
#define REG_M_OFS       0x7FF
#define NEXUS_GETOFS(x) (((x) >> REG_V_OFS) & REG_M_OFS)
#define NEXUS_NODEADDR(x) (ADP_BASE (XBI_XMI_NODE ((int32) (x) >> 4)) + \
                        (((uint32) (x) & 0xF) << REG_V_NEXUS))
#define SCB_NEXUS       0x100                           /* nexus intr base */

/* VAXBI node windows: 4 0000 (hex) bytes per node from 2040 0000 of the
   adapter's space; WINADDR is a constant expression (vax820_uba.c uses it
   in an initializer) */

#define WINAWIDTH       18                              /* VAXBI node window width */
#define WINSIZE         (1u << WINAWIDTH)               /* VAXBI node window length */
#define WINOFS          0x00400000                      /* window space in the adapter */
#define WINADDR(n)      (ADP_BASE (XBI_XMI_NODE ((int32) (n) >> 4)) + WINOFS + \
                        (((uint32) (n) & 0xF) << WINAWIDTH)) /* nexus -> window addr */
#define BI_WINADDR(n)   (0x20000000u + WINOFS +          /* its VAXBI address (the */ \
                        (((uint32) (n) & 0xF) << WINAWIDTH)) /* BIIC's SADR; VMS adds */
                                                        /* the adapter space) */

/* Unibus I/O registers: the DWBUA (vax820_uba.c) and the KLESI-B
   (vax820_klesib.c), as on the VAX 8200 and 8800 */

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

/* VAXBI configuration helpers the BI devices use (vax_bi.c, vax820_uba.c) */

extern int32 uba_node (void);                           /* the DWBUA's node */
#define TR_UBA_DEF      2                               /* DWBUA's default node: 1 is */
                                                        /* the DWMBA/B's (decided by
                                                           Claude, for review) */

/* Other address tests the common code uses: everything else goes to
   ReadReg/WriteReg (vax6000_ka.c) */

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

#define DZ_MUXES        4                               /* max # of DZV muxes */
#define VH_MUXES        4                               /* max # of DHU muxes */
#define DLX_LINES       16                              /* max # of KL11/DL11's */
#define DCX_LINES       16                              /* max # of DC11's */
#define DUP_LINES       8                               /* max # of DUP11's */

#define DEV_V_UBUS      (DEV_V_UF + 0)                  /* Unibus */
#define DEV_V_MBUS      (DEV_V_UF + 1)                  /* Massbus (none) */
#define DEV_V_NEXUS     (DEV_V_UF + 2)                  /* VAXBI node */
#define DEV_V_FFUF      (DEV_V_UF + 3)                  /* first free flag */
#define DEV_UBUS        (1u << DEV_V_UBUS)
#define DEV_MBUS        (1u << DEV_V_MBUS)
#define DEV_NEXUS       (1u << DEV_V_NEXUS)
#define DEV_QBUS        (0)
#define DEV_Q18         (0)

#define UNIBUS          TRUE                            /* Unibus only */

#define DEV_RDX         16                              /* default device radix */

/* Device information block

   For VAXBI devices,
        ba      =       nexus (VAXBI * 16 + node) */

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
    int32               numc;                           /* Number of controllers */
    DEVICE              *dptr;                          /* back pointer to related device */
    } DIB;

#define IOBA_AUTO       (0)                             /* Assigned by Auto Configure */

/* Interrupts (table 3-1)

   The CPU's own hardware requests at IPL 14-17 are kept in cpu_int_req,
   one bit per source (vax_stddev.c uses them through STD_SET_INT and
   STD_CLR_INT); int_req is the DWBUA's Unibus requests (vax820_uba.c),
   nexus_req the VAXBI nodes' (vax6000_xbi.c), which reach the CPU through
   their DWMBA as XMI interrupts.  Hard errors (MEMERR, IPL 1D) are a flag
   of the CPU.  Within each level, priority is right to left.

   IPL 1D       hard errors (MEMERR, SCB 60)
   IPL 17       XMI level 7 INTR (VAXBI level 7, the DWMBAs' errors)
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

extern int32 cpu_int_req[KA_NUM][IPL_HLVL];             /* each CPU's own requests */
extern int32 (*cpu_int_rp)[IPL_HLVL];                   /* (used through this pointer: */
                                                        /* shared, MP=PROCESSES) */
#define STD_INT_REQ     cpu_int_req[0]                  /* vax_stddev.c: CPU 0's (the */
                                                        /* registers: the home array) */
#define STD_HALT_CHAR   0x10                            /* CTRL/P halts (3.3.8) */
#define SSC_MAX_IPUS    25                              /* vax_ssc.c: TIR reads imply at */
                                                        /* most 25 instructions per usec */
                                                        /* (VMS spin wait counts) */
#define STD_NO_DIB_VEC                                  /* the KA62A returns the console */
                                                        /* and clock vectors itself */
/* A CPU's request word of a level is changed by several processes with
   MP=PROCESSES (an IP IVINTR from another CPU, CPU 0's clock tick for a
   secondary, the CPU itself taking a request): atomically then (known
   issue 245) */

#if defined (__GCC_HAVE_SYNC_COMPARE_AND_SWAP_4)
#define KA_ISET(c,l,b)  do { if (mp_atomic) __sync_fetch_and_or (&cpu_int_rp[c][l], (b)); \
                             else cpu_int_rp[c][l] = cpu_int_rp[c][l] | (b); } while (0)
#define KA_ICLR(c,l,b)  do { if (mp_atomic) __sync_fetch_and_and (&cpu_int_rp[c][l], ~(b)); \
                             else cpu_int_rp[c][l] = cpu_int_rp[c][l] & ~(b); } while (0)
#else
#define KA_ISET(c,l,b)  cpu_int_rp[c][l] = cpu_int_rp[c][l] | (b)
#define KA_ICLR(c,l,b)  cpu_int_rp[c][l] = cpu_int_rp[c][l] & ~(b)
#endif
#define STD_SET_INT(dv) KA_ISET (0, IPL_##dv, INT_##dv)
#define STD_CLR_INT(dv) KA_ICLR (0, IPL_##dv, INT_##dv)
#define STD_CLK_TICK()  ka_clk_tick ()                  /* the other CPUs' interval */
void ka_clk_tick (void);                                /* timers, the consoles' poll */

/* Unibus interrupt assignments (the DWBUA's devices, as on the VAX 8800);
   within each level, priority is right to left */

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
#define INT_V_PCL       16
#define INT_V_KMS       17

#define INT_V_LPT       0                               /* BR4 */
#define INT_V_PTR       1
#define INT_V_PTP       2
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
#define INT_PCL         (1u << INT_V_PCL)
#define INT_KMS         (1u << INT_V_KMS)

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
#define IPL_PCL         (0x15 - IPL_HMIN)
#define IPL_KMS         (0x15 - IPL_HMIN)

/* Device vectors */

#define VEC_AUTO        (0)                             /* Assigned by Auto Configure */
#define VEC_FLOAT       (0)                             /* Assigned by Auto Configure */
#define VEC_QBUS        0
#define VEC_Q           0000

/* Interrupt macros (Unibus devices) */

#define IVCL(dv)        ((IPL_##dv * 32) + INT_V_##dv)
#define NVCL(dv)        ((IPL_##dv * 32) + TR_##dv)
#define IREQ(dv)        int_req[IPL_##dv]
#define SET_INT(dv)     int_req[IPL_##dv] = int_req[IPL_##dv] | (INT_##dv)
#define CLR_INT(dv)     int_req[IPL_##dv] = int_req[IPL_##dv] & ~(INT_##dv)
#define IORETURN(f,v)   ((f)? (v): SCPE_OK)             /* cond error return */

/* Boot definitions (phase 4) */

#define BOOT_MB         0                               /* device codes */
#define BOOT_HK         1                               /* for VMB */
#define BOOT_RL         2
#define BOOT_UDA        17
#define BOOT_BDA        33                              /* KDB50 (BTD$K_BDA) */
#define BOOT_KDM70      43                              /* KDM70 (BTD$K_KDM70) */
#define BOOT_CS         64

/* Function prototypes for I/O */

int32 Map_ReadB (uint32 ba, int32 bc, uint8 *buf);
int32 Map_ReadW (uint32 ba, int32 bc, uint16 *buf);
int32 Map_WriteB (uint32 ba, int32 bc, const uint8 *buf);
int32 Map_WriteW (uint32 ba, int32 bc, const uint16 *buf);

t_stat show_nexus (FILE *st, UNIT *uptr, int32 val, CONST void *desc);

#include "pdp11_io_lib.h"

/* Function prototypes for system-specific unaligned support: the
   registers as on the KA655 (vax6000_ka.c), the Unibus windows as on the
   VAX 8200 */

#define ReadIOU(p,l)        ReadIO (p,l)
#define WriteIOU(p,v,l)     WriteIO (p, v, l)
int32 ReadRegU (uint32 pa, int32 lnt);
void WriteRegU (uint32 pa, int32 val, int32 lnt);

/* MS62A memory (vax6000_mem.c) */

t_stat mem_build_tab (void);                            /* register the MS62A nodes */

/* DWMBA (vax6000_xbi.c) */

t_stat xbi_build_tab (void);                            /* DWMBAs into the XMI table */
#define XBI_NONE        0                               /* xbi_rd: no DWMBA there */
#define XBI_OK          1                               /* read done */
#define XBI_RER         2                               /* read error response */
int32 xbi_rd (uint32 pa, int32 lnt, int32 *val);        /* CPU access to adapter */
t_bool xbi_wr (uint32 pa, int32 val, int32 lnt);        /* space: FALSE = no DWMBA */
int32 xbi_int_levels (int32 xmi_node);                  /* XMI INTR levels to a CPU */
int32 xbi_vector (int32 xmi_node, int32 l);             /* IDENT at IPL 14 + l */
int32 kdm_int_levels (int32 cpu);                       /* KDM70s: XMI INTR levels */
int32 kdm_vector (int32 cpu, int32 l);                  /*   and IDENT (pdp11_rq.c) */
t_stat kdm_build_tab (void);                            /*   their XMI nodes */
int32 ex_int_levels (int32 cpu);                        /* DEMNA: XMI INTR levels */
int32 ex_vector (int32 cpu, int32 l);                   /*   and IDENT (vax_demna.c) */
t_stat ex_build_tab (void);                             /*   its XMI node */

/* KA62A (vax6000_ka.c) for the adapters */

void ka_we_ivintr (uint32 mask);                        /* WE IVINTR to XMI nodes */
struct xmi_node *ka_cur_xn (void);                      /* the running CPU's XMI node */

/* Function prototypes for virtual and physical memory interface (inlined) */

#if defined (VAX_MP)
/* The state of a processor that is not running (vax_cpu.c, cpu_mp_switch),
   as on the VAX 8300 and 8800 */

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
extern CPU_CTX cpu_ctx[];
#endif

#define BI_HELP_BI      "VAXBI number of the device (0-3: the DWMBA at XMI node D, E, C, B)"
#include "vax_bi.h"                                     /* VAXBI: BIIC, nexus */
#include "vax_mmu.h"
#include "vax_vector.h"                                 /* FV64A */

#endif
